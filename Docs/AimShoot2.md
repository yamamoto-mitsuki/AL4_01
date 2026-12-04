参考：
- エンジン 1d45f28 の `TrailComponent.h`（After Owner・Fade Seconds）、`ParticleSystemComponent.h`（Stop Action）、`InputManager.h`（SetCursorConfined・GetMouseDeltaX の単位）
- エンジンの見本 `HTTEngine/project/Sandbox/Source/Scripts/CursorTrailSamples.cpp`（AimCursorSample）・`BurstEffectSamples.cpp`（BurstSpawner）
- エンジンの `UI/GlobalVariables.h`（Settings のウィンドウ）
- 前の md：`Docs/AimShoot.md`

# 射撃の仕上げ（弾の尾の消え方・当たった所の火花・照準の感度）

`Docs/AimShoot.md` の続きです。エンジン 1d45f28 で入った3つ（尾を薄くして消す・出し終わった Particle を消す・カーソルを閉じ込める）を使います。

---

## 0. 決まったこと

| 話 | 決まり |
|---|---|
| 弾の尾 | 弾が消えた後、尾の形はそのままで、全体を薄くして消す（Trail の After Owner を Fade） |
| 当たった所の火花 | ボスに当てきった所と、壁・床（弾を止める物）で止まった所に出す。どちらも同じ Prefab。何にも当たらずに照準の点に着いただけのとき・寿命のときは出さない |
| 火花の置き場所 | 弾の Prefab に新しい Component **ImpactEffect**（出す物の Prefab）を付ける。出すのは Projectile |
| ボスの Hurtbox | 火花が体の中に隠れていたので、Hurtbox をネコの体に合わせて置き直す |
| 感度の動かし方 | プレイ中は OS のカーソルをゲーム画面に閉じ込め、照準は「マウスの動いた量 × 感度」で動かす（前の「カーソルは閉じ込めない」から変えた） |
| 感度の段階 | 5段階。マウスとパッド（右スティック）で別々 |
| 段階の値 | Settings のウィンドウ（グループ AimSensitivity）で調整する。ゲーム全体で1つ（シーンに置かない） |
| 遊ぶ人が選んだ段階 | 新しいクラス **PlayerSettings** が持つ。まだ選んでいなければ「初めの段階」。オプション画面と保存は後で |
| カーソルを放している間 | エディタで Shift+F1 で放している間、マウスでは照準を動かさない（パッドでは動く） |

---

## 1. 全体の流れ

```
弾が動く（HomingArc → MoveProjectile）
  ├ 当てきった弾（Hitbox が Spent）…… 動かさない
  ├ 弾を止める物に当たった …………… 止まった所に ImpactEffect の Prefab を出して消える
  └ それ以外 ……………………………… 動く・当たる高さで Hitbox を開け閉め

HitSystem（フレームの終わり）がボスに当てる → Hitbox が Spent になる

次のフレームの ProjectileUpdate
  └ Spent …… 当たりの知らせ（HitInfo）の位置に ImpactEffect の Prefab を出して消える

弾が消える → Trail は After Owner が Fade なので、形はそのままで Fade Seconds かけて薄くなる
出した Prefab → 次のフレームの頭に Particle System が付き、Play On Start で出て、出し終わったら Stop Action の Destroy で消える
```

```
照準（PlayerAim）
  OnEnable  …… InputManager::SetCursorConfined(true)
  OnDisable …… InputManager::SetCursorConfined(false)
  Update
    マウス：閉じ込めている間だけ  動いた量（数えた数）× PlayerSettings::GetSensitivity(Mouse)  → ピクセル
    パッド：右スティック × PlayerSettings::GetSensitivity(Pad) × 止めない時間             → ピクセル
    → GameScreen::PixelToNdc で画面の位置の量にして足す（端で止める）

PlayerSettings（ゲーム全体）
  段階の値と初めの段階 …… Settings のウィンドウ（Parameters/AimSensitivity/Mouse.json・Pad.json）
  遊ぶ人が選んだ段階 …… PlayerSettings の中（オプション画面ができたら SetSensitivityLevel）
```

---

## パート A：当たった所に出す物（ImpactEffect）【新しいファイル】

`project/Source/Scripts/Combat/` に2つ作ります（VS の「既存の項目を追加」で入れる。パート F）。

### ImpactEffect.h

```cpp
#pragma once
#include <cstdint>

#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 弾が当たった所に出す物
//=============================================================================

/// <summary>
/// 弾が当たった所に出す物（弾の Prefab の一番上の Entity に付ける）
/// <para>出すのは Projectile：相手に当てきった所（当たりの知らせの位置）と、弾を止める物に止められた所。何にも当たらずに着いた・寿命では出さない</para>
/// <para>出す物の Prefab は、一番上の Entity の Particle System を「Looping を外す・Play On Start・Stop Action を Destroy」にしておく（出し終わったら勝手に消える）</para>
/// </summary>
struct ImpactEffect {
	uint32_t prefab = 0; // 当たった所に出す物の Prefab（0 なら出さない）
};

/// <summary>
/// entity の ImpactEffect の Prefab を、point に出す（ImpactEffect が無い・Prefab が 0 なら何もしない）
/// </summary>
void SpawnImpactEffect(Handle<Entity> entity, const Vector3& point);
```

### ImpactEffect.cpp

```cpp
#include "ImpactEffect.h"

#include <HTTEngine/ECS/GameObject.h>


//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(ImpactEffect, "Combat") {
	ui.AssetField("Prefab###prefab", value.prefab, AssetType::Prefab, Tip("当たった所に出す物の Prefab（0 なら出さない）"));
}


//=============================================================================
// 出す
//=============================================================================
void SpawnImpactEffect(Handle<Entity> entity, const Vector3& point) {
	// --- 早期リターン ---
	const ImpactEffect* effect = EntityManager::Get<ImpactEffect>(entity);
	if (effect == nullptr || effect->prefab == 0) {
		return; // 出す物が無い
	}

	// --- Prefab から作る（Particle System が付くのは次のフレームの頭。そのフレームに Play On Start で出て、出し終わったら消える）---
	GameObject::Instantiate(effect->prefab, point);
}
```

### 解説：なぜ弾の Prefab に付けるか

- 何を出すかは**弾の種類**で決まります。撃つ人では決まりません。普通の弾とジャスト反撃の弾（CounterBullet）で火花を変えたいときも、それぞれの Prefab に付けるだけで済みます。
- PlayerShooter に「出す物の Prefab」を持たせると、撃ち方（Fire）を足すたびに渡し忘れが起きます。ジャスト反撃のチャットが PlayerShooter に Fire を足しているので、触らずに済むようにもしています。
- Projectile は撃つ側が AddComponent で付けます（Prefab の Component は次のフレームの頭に付くので、撃った瞬間に値を書けないため）。ImpactEffect は撃った時に変える値が無いので、Prefab に入れておけます。

---

## パート B：Projectile（火花を出す・当てきった弾を止める）

### Projectile.h（前/後）

**前**
```cpp
	bool isLaunched = false; // 実行中のみ使う: 最初のフレームの書き込みを済ませたか
};

// ===== 動き方のシステムから =====
// 弾をnextへ動かす。消すと決めたら false
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, const Projectile& projectile, const Vector3& next);
```

**後**
```cpp
	bool isLaunched = false; // 実行中のみ使う: 最初のフレームの書き込みを済ませたか
	bool isFinished = false; // 実行中のみ使う: 当てきった・止められたので消すと決めたか（当たった所に出す物を2回出さない）
};

// ===== 動き方のシステムから =====
// 弾をnextへ動かす。消すと決めたら false（当てきった弾は動かさない。止める物に当たったら、当たった所に出す物を出して消す）
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, Projectile& projectile, const Vector3& next);
```

`const Projectile&` を `Projectile&` にしました（isFinished を書くため）。HomingArc.cpp は `Projectile& projectile` をそのまま渡しているので、直す所はありません。

### Projectile.cpp（全部差し替え）

```cpp
#include "Projectile.h"

#include <algorithm>
#include <span>

#include <HTTEngine/Combat/HitInfo.h>
#include <HTTEngine/Components/Combat/DamageSourceComponent.h>
#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "BulletBlocker.h"
#include "ImpactEffect.h"

namespace {
// ===== 当たった所に出す物を出して、消す（消すと決めた弾は、もう出さない）=====
void FinishProjectile(Handle<Entity> entity, Projectile& projectile, const Vector3& point) {
	projectile.isFinished = true;
	SpawnImpactEffect(entity, point);
	EntityManager::Destroy(entity);
}
} // namespace


//=============================================================================
// 見せ方（撃つ側が作るので、Inspector では様子を見るだけ）
//=============================================================================
COMPONENT(Projectile, "Combat") {
	ui.Field("Instigator###instigator", value.instigator, Tip("撃った物（Hitbox の Instigator に書く）"));
	ui.Field("Damage Scale###damageScale", value.damageScale, AtLeast(0.0f).Tip("ダメージの倍率（Damage Source の Damage に掛ける）"));
	ui.Field("Life Time###lifeTime", value.lifeTime, Tip("寿命"));
	ui.Field("Limit Hit Height###limitHitHeight", value.limitHitHeight, Tip("true：Max Hit Height より高い所にいる間は当たらない"));
	ui.Field("Max Hit Height###maxHitHeight", value.maxHitHeight, Tip("当たる高さの上限"));
}


//=============================================================================
// 毎フレーム
//=============================================================================
void ProjectileUpdate(Handle<Entity> entity, Projectile& projectile, TransformComponent& transform, float deltaTime) {
	// --- 早期リターン ---
	if (projectile.isFinished) {
		return; // 消すと決めた（次のフレームの頭に消える）
	}

	HitboxComponent* hitbox = EntityManager::Get<HitboxComponent>(entity);
	// --- 最初のフレーム: 撃ったものの倍率を書く ---
	if (!projectile.isLaunched) {
		projectile.isLaunched = true;
		// Hitbox
		if (hitbox != nullptr) {
			hitbox->instigator = projectile.instigator;
		}
		// DamageSource
		if (DamageSourceComponent* source = EntityManager::Get<DamageSourceComponent>(entity)) {
			source->damage *= projectile.damageScale;
		}
	}

	// --- 当てきった：当たった所に出して消える（当たりの知らせは、前のフレームの終わりに HitSystem が作った物）---
	if (hitbox != nullptr && hitbox->IsSpent()) {
		const std::span<const HitInfo> hits = HitSystem::GetAllHits();
		const auto hit = std::ranges::find(hits, entity, &HitInfo::hitbox);
		const Vector3 point = (hit != hits.end()) ? hit->point : transform.translation; // 知らせが無い（念のため）ときは弾の所（弾は親を持たない）
		FinishProjectile(entity, projectile, point);
		return;
	}

	// --- 寿命：何も出さずに消える ---
	projectile.lifeTime -= deltaTime;
	if (projectile.lifeTime <= 0.0f) {
		EntityManager::Destroy(entity);
	}
}
SYSTEM(ProjectileUpdate);


//=============================================================================
// 動き方の SYSTEM から
//=============================================================================
// ===== 弾を動かす =====
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, Projectile& projectile, const Vector3& next) {
	// --- 早期リターン ---
	if (projectile.isFinished) {
		return false; // 消すと決めた
	}
	HitboxComponent* hitbox = EntityManager::Get<HitboxComponent>(entity);
	if (hitbox != nullptr && hitbox->IsSpent()) {
		return false; // 当てきった：動かさない（ProjectileUpdate が当たった所に出して消す。尾が相手の中へ伸びない）
	}

	// --- 止める物：当たった所に置き、出す物を出して消える ---
	RaycastHit block;
	if (RaycastBulletBlocker(transform.translation, next, block)) {
		transform.translation = block.point;
		FinishProjectile(entity, projectile, block.point);
		return false;
	}
	transform.translation = next;

	// --- 当たる高さ ---
	if (hitbox == nullptr || !projectile.limitHitHeight) {
		return true;
	}
	const bool isBelowLimit = next.y <= projectile.maxHitHeight;
	if (isBelowLimit && hitbox->phase != HitboxPhase::Active) {
		HitSystem::Activate(entity);
	} else if (!isBelowLimit && hitbox->phase == HitboxPhase::Active) {
		HitSystem::Deactivate(entity);
	}
	return true;
}
```

変わった所は5つです。
1. `FinishProjectile` を足した（出して消すのを1か所に）
2. ProjectileUpdate の引数に `TransformComponent& transform` を足した（知らせが無いときの位置に使う。SYSTEM は引数の型から、その Component を持つ Entity だけを回す。弾は必ず Transform を持つので、回る弾は変わらない）
3. 当てきったら、当たりの知らせの位置に出して消える（寿命とは分けた）
4. MoveProjectile：消すと決めた弾・当てきった弾は動かさない
5. MoveProjectile：止める物に当たったら FinishProjectile。高さの所の `hitbox->IsSpent()` は上で見たので外した

### 解説：当たった位置はどこから取るか

- ボスに当たったかを決めるのは HitSystem で、フレームの終わり（Script・SYSTEM の後）に動きます。当たると、弾の Hitbox が Spent（Max Targets 1 を当てきった）になり、**当たりの知らせ（HitInfo）**ができます。
- 知らせは「次の HitSystem::Update まで変わらない」ので、次のフレームの ProjectileUpdate で読めます。
- `HitInfo::point` は「Hurtbox の芯の、攻撃に一番近い点から、攻撃の形の縁まで寄せた所」です。エンジンがダメージの数字を出すのにも使う位置です。

### 解説：`std::ranges::find` の3つ目の引数（射影）

```cpp
const auto hit = std::ranges::find(hits, entity, &HitInfo::hitbox);
```

- `std::ranges::find(範囲, 探す値, 射影)` は、範囲の1つずつに**射影**を当ててから、探す値と比べます。
- 射影に `&HitInfo::hitbox`（メンバへのポインタ）を渡すと、「`info.hitbox == entity` の最初の1つ」を探す意味になります。
- ラムダ（`[&](const HitInfo& info) { return info.hitbox == entity; }`）を `find_if` に渡すのと同じです。比べるメンバが1つだけのときは、こちらの方が短く書けます。
- `std::span<const HitInfo>` は「配列のどこからどこまで」を持つだけの物です（中身を写さない）。`GetAllHits()` がこれを返すので、毎回 vector を作らずに済みます。

### 解説：当てきった弾を動かさない理由・isFinished が要る理由

- 当たったフレームの次のフレームで、HomingArc（動かす）と ProjectileUpdate（消す）のどちらが先に回るかは決まっていません（SYSTEM の順番は決められない）。
- HomingArc が先だと、当たった弾がもう1フレーム進んで、ボスの体の中へ入っていました。その先に弾を止める物があると、「壁の火花」も出てしまいます。
- そこで、当てきった弾は MoveProjectile が動かしません。止まったまま ProjectileUpdate が知らせの位置に火花を出して消すので、尾も体の表面で終わります。
- **isFinished**：壁で止められたフレームに ProjectileUpdate がまだ回っていない、などのときに、もう1度出したり動かしたりしないための印です。Destroy は次のフレームの頭に効くので、それまでは SYSTEM が回ってきます。

---

## パート C：遊ぶ人の設定（PlayerSettings）【新しいファイル・新しいフォルダ】

`project/Source/Scripts/Settings/` を作って2つ置きます（パート F）。

### PlayerSettings.h

```cpp
#pragma once

//=============================================================================
// 遊ぶ人の設定（ゲーム全体。照準の感度など）
//=============================================================================

/// <summary>
/// 照準を動かす入力（感度の段階を別々に持つ）
/// </summary>
enum class AimInput {
	Mouse, // マウス（カーソルを閉じ込めている間の、動いた量）
	Pad,   // パッドの右スティック
};

/// <summary>
/// 遊ぶ人の設定（ゲーム全体で1つ。シーンには置かない）
/// <para>段階ごとの値と初めの段階は、作る人が Settings のウィンドウ（グループ AimSensitivity）で調整する（Parameters に保存・製品版にも入る）</para>
/// <para>遊ぶ人が選んだ段階はここが持つ。まだ選んでいなければ初めの段階（Play 中に Settings で変えても、すぐ効く）</para>
/// <para>オプションの画面・保存は後で作り、そこから SetSensitivityLevel を呼ぶ</para>
/// </summary>
class PlayerSettings {
public:
	static constexpr int kSensitivityLevelCount = 5; // 感度の段階の数（1〜5）

	// Settings のウィンドウに項目を登録する（main で Engine::Initialize の後に1回）
	static void Initialize();

	// ===== 照準の感度 =====
	// 今の段階（1〜5。遊ぶ人が選んでいなければ初めの段階）
	static int GetSensitivityLevel(AimInput input);
	// 遊ぶ人が選んだ段階にする（1〜5 に丸める。オプションの画面から）
	static void SetSensitivityLevel(AimInput input, int level);
	// 今の段階の値（Mouse：マウスが1つ数えたら照準を何ピクセル動かすか／Pad：倒しきったときの照準の速さ ピクセル／秒）
	static float GetSensitivity(AimInput input);
};
```

### PlayerSettings.cpp

```cpp
#include "PlayerSettings.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <optional>
#include <string>

#include <HTTEngine/UI/GlobalVariables.h>

namespace {
constexpr int kInputCount = 2;                                  // 照準を動かす入力の数（AimInput の数）
const std::string kGroupName = "AimSensitivity";                // Settings のウィンドウのグループ（Parameters/AimSensitivity/ に保存）
const std::string kDefaultLevelItem = "Default Level";          // 項目：初めの段階（遊ぶ人がまだ選んでいないときの段階。1〜5）

/// <summary>
/// 入力1つ分の、Settings に出す項目の初めの値（保存したファイルが無いときに使う）
/// <para>Settings のウィンドウでは「Level 1」〜「Level 5」（段階ごとの値）と「Default Level」（初めの段階）を調整する</para>
/// </summary>
struct SensitivityDefaults {
	std::string category;                                             // Settings のカテゴリの名前（Parameters/AimSensitivity/<これ>.json）
	std::array<float, PlayerSettings::kSensitivityLevelCount> values; // 段階 1〜5 の値
	int32_t defaultLevel;                                             // 初めの段階
};

// AimInput の順（Mouse・Pad）
const std::array<SensitivityDefaults, kInputCount> kDefaults = {{
    {"Mouse", {0.5f, 0.75f, 1.0f, 1.5f, 2.0f}, 3},         // マウス：1つ数えたら照準を何ピクセル動かすか（1 で Windows の矢印とおよそ同じ）
    {"Pad", {600.0f, 900.0f, 1200.0f, 1600.0f, 2000.0f}, 3}, // パッド：右スティックを倒しきったときの照準の速さ（ピクセル／秒）
}};

std::array<std::optional<int>, kInputCount> chosenLevels; // 遊ぶ人が選んだ段階（まだ選んでいなければ空）

// ===== 道具 =====
size_t ToIndex(AimInput input) { return static_cast<size_t>(input); }
std::string LevelItemName(int level) { return std::format("Level {}", level); } // 項目の名前（"Level 1" など）
int ClampLevel(int level) { return std::clamp(level, 1, PlayerSettings::kSensitivityLevelCount); }
} // namespace


//=============================================================================
// 初期化
//=============================================================================
void PlayerSettings::Initialize() {
	GlobalVariables* gv = GlobalVariables::GetInstance();
	for (const SensitivityDefaults& defaults : kDefaults) {
		GlobalVariables::CategoryBuilder category = gv->Group(kGroupName).Category(defaults.category);
		// --- 段階ごとの値（Level 1 が一番遅い）---
		for (int level = 1; level <= kSensitivityLevelCount; ++level) {
			category.Add<float>(LevelItemName(level), defaults.values[level - 1]);
		}
		// --- 初めの段階 ---
		category.Add<int32_t>(kDefaultLevelItem, defaults.defaultLevel);
	}
}


//=============================================================================
// 照準の感度
//=============================================================================
// ===== 今の段階 =====
int PlayerSettings::GetSensitivityLevel(AimInput input) {
	const std::optional<int>& chosen = chosenLevels[ToIndex(input)];
	if (chosen.has_value()) {
		return *chosen; // 遊ぶ人が選んだ段階
	}
	const std::string& category = kDefaults[ToIndex(input)].category;
	return ClampLevel(GlobalVariables::GetInstance()->Get<int32_t>(kGroupName, category, kDefaultLevelItem));
}

// ===== 遊ぶ人が選んだ段階にする =====
void PlayerSettings::SetSensitivityLevel(AimInput input, int level) { chosenLevels[ToIndex(input)] = ClampLevel(level); }

// ===== 今の段階の値 =====
float PlayerSettings::GetSensitivity(AimInput input) {
	const std::string& category = kDefaults[ToIndex(input)].category;
	return GlobalVariables::GetInstance()->Get<float>(kGroupName, category, LevelItemName(GetSensitivityLevel(input)));
}
```

### Settings のウィンドウで調整する値

グループ **AimSensitivity** の中に、カテゴリ **Mouse** と **Pad** が並びます。

| カテゴリ | 項目 | 初めの値 | 意味 |
|---|---|---|---|
| Mouse | Level 1〜5 | 0.5・0.75・1.0・1.5・2.0 | マウスが1つ数えたら照準を何ピクセル動かすか（1 で Windows の矢印とおよそ同じ） |
| Mouse | Default Level | 3 | 遊ぶ人がまだ選んでいないときの段階（1〜5。外れた値は丸める） |
| Pad | Level 1〜5 | 600・900・1200・1600・2000 | 右スティックを倒しきったときの照準の速さ（ピクセル／秒。3 が今までの Pad Cursor Speed と同じ） |
| Pad | Default Level | 3 | 同上 |

### 解説：層の分け方

| 何を | 誰が持つ | どこで変える |
|---|---|---|
| 5段階それぞれの値・初めの段階 | Settings（GlobalVariables）の AimSensitivity | 作る人が Settings のウィンドウで（Parameters に保存。製品版にも入る） |
| 遊ぶ人が選んだ段階 | PlayerSettings | 後で作るオプション画面から SetSensitivityLevel（閉じても覚えておく保存も後で） |
| 照準をどう動かすか | PlayerAim | 読むだけ（GetSensitivity） |

- 感度は**シーンの物ではなく、遊ぶ人の物**です。PlayerAim の Inspector に置くと、シーンが増えたときに値が分かれます。なので、ゲーム全体で1つのクラスにしました。
- `PlayerSettings` は Script ではありません（シーンに置かない）。だから Inspector が無く、作る人の調整は Settings のウィンドウでします。
- 遊ぶ人がまだ選んでいない間は、毎回 Settings の「Default Level」を読みます。Play 中に Settings で段階や値を変えると、すぐ照準の速さが変わるので、試しやすいです。

### 解説：`std::optional`

- `std::optional<int>` は「int が1つ入っているか、空か」を持つ型です。
- 「まだ選んでいない」を `-1` や `0` のような特別な数で表すと、その数を忘れたときに不具合になります。`optional` なら、`has_value()` で「入っているか」をはっきり見られます。`*chosen` で中身を取り出します。

### 解説：`std::format`

- `std::format("Level {}", level)` は、`{}` の所に値を入れた文字列を作ります（C++20）。`"Level " + std::to_string(level)` と同じ結果です。
- 項目の名前は「Level 1」〜「Level 5」で、段階の番号から作っています。保存のファイルにもこの名前で入ります。

### 解説：なぜ main で登録するか

- `GlobalVariables::Get` は、登録されていない項目を読むと止まります（アサート）。
- PlayerAim の Start で登録すると、Player の無いシーンでは Settings のウィンドウに出てきません。それに、後で作るオプション画面（タイトルにある）も読めなくなります。
- なので、ゲームが始まるとき（main で `Engine::Initialize` の後）に1回登録します。エディタでも、Play を押す前から Settings のウィンドウに出ます。

---

## パート D：main.cpp（前/後）

**前**
```cpp
#include <HTTEngine/Engine.h>

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
```
```cpp
	Engine::Initialize(config, "GameScene");
	while (Engine::ProcessMessage()) {
```

**後**
```cpp
#include <HTTEngine/Engine.h>

#include "Source/Scripts/Settings/PlayerSettings.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
```
```cpp
	Engine::Initialize(config, "GameScene");
	PlayerSettings::Initialize(); // 遊ぶ人の設定を Settings のウィンドウに登録する（ゲームの Script が読む前に）
	while (Engine::ProcessMessage()) {
```

---

## パート E：PlayerAim（カーソルを閉じ込める・動いた量 × 感度）

### PlayerAim.h（前/後）

**前**
```cpp
	void Start() override;
	void Update() override;
```
**後**
```cpp
	void OnEnable() override;
	void OnDisable() override;
	void Update() override;
```

**前**
```cpp
	float maxAimHeight_ = 1.0f; // 高さを合わせる上限
	float padCursorSpeed_ = 1200.0f; // 右スティックで標準を動かす速さ

	// ===== 実行中だけの値 =====
	Vector2 screenPosition_ = {0.0f, 0.0f}; // 標準の画面の位置
	bool wasMouseInGame_ = false;           // 前のフレームにマウスがゲーム画面の中にいたか
	Handle<Entity> aimTarget_;              // 標準が高さを合わせている相手
```
**後**（`padCursorSpeed_` は PlayerSettings の Pad へ、`wasMouseInGame_` はもう使わないので消す）
```cpp
	float maxAimHeight_ = 1.0f; // 高さを合わせる上限

	// ===== 実行中だけの値 =====
	Vector2 screenPosition_ = {0.0f, 0.0f}; // 標準の画面の位置
	Handle<Entity> aimTarget_;              // 標準が高さを合わせている相手
```

### PlayerAim.cpp

**include を1行足す**（`#include "Source/Scripts/Combat/AimTarget.h"` の下）
```cpp
#include "Source/Scripts/Settings/PlayerSettings.h"
```

**「初期化・更新」から「照準の画面の位置」の終わりまでを差し替え**

前（`// 初期化・更新` の大見出しから `UpdateScreenPosition` の閉じかっこまで）を消して、次に置き換えます。

```cpp
//=============================================================================
// 有効・無効・更新
//=============================================================================
// ===== 有効になった：OS のカーソルをゲーム画面に閉じ込める（照準はマウスの動いた量で動く）=====
void PlayerAim::OnEnable() { InputManager::SetCursorConfined(true); }

// ===== 無効になった・消える：閉じ込めるのをやめる =====
void PlayerAim::OnDisable() { InputManager::SetCursorConfined(false); }

// ===== 更新 =====
void PlayerAim::Update() {
	UpdateScreenPosition();
	UpdateAimPoint();
}


//=============================================================================
// 照準の画面の位置
//=============================================================================
void PlayerAim::UpdateScreenPosition() {
	Vector2 pixelMove = {0.0f, 0.0f}; // このフレームに照準を動かす量（ピクセル。右と上が＋）

	// --- マウス：カーソルを閉じ込めている間だけ、動いた量 × 感度（エディタで Shift+F1 で放している間は動かさない）---
	if (InputManager::IsCursorConfineActive()) {
		const float pixelsPerCount = PlayerSettings::GetSensitivity(AimInput::Mouse);
		pixelMove.x += static_cast<float>(InputManager::GetMouseDeltaX()) * pixelsPerCount;
		pixelMove.y -= static_cast<float>(InputManager::GetMouseDeltaY()) * pixelsPerCount; // マウスは下が＋、画面は上が＋
	}

	// --- 右スティック：倒した量 × 感度（スローの間も同じ速さで動かせるように、止めない時間で）---
	const Vector2 stick = {InputManager::GetRightStickX(), InputManager::GetRightStickY()}; // 遊び（デッドゾーン）は InputManager が引いた後
	const float padSpeed = PlayerSettings::GetSensitivity(AimInput::Pad) * Time::GetRealDeltaTime();
	pixelMove.x += stick.x * padSpeed;
	pixelMove.y += stick.y * padSpeed;

	// --- ピクセルで動かした量を、画面の位置の量（端が ±1）に直して足す。画面の端で止める ---
	const Vector2 move = GameScreen::PixelToNdc(pixelMove);
	screenPosition_.x = std::clamp(screenPosition_.x + move.x, -1.0f, 1.0f);
	screenPosition_.y = std::clamp(screenPosition_.y + move.y, -1.0f, 1.0f);
}
```

**Fields から1行消す**
```cpp
	ui.Field("Pad Cursor Speed###padCursorSpeed", padCursorSpeed_, AtLeast(0.0f).Tip("右スティックで照準を動かす速さ"));
```

### 解説：マウスの動いた量の単位

- `GetMouseDeltaX/Y` は**マウスが数えた数**（mickey）です。ピクセルではありません。
- コントロールパネルのポインターの速さ・加速は掛かりません。ふつうの設定なら、1つ数えると Windows の矢印の 1 ピクセルとおよそ同じです（エンジンの InputManager.h のコメント）。
- なので「数えた数 × 感度（1つで何ピクセル）＝ ピクセル」にしてから、右スティックと同じく `GameScreen::PixelToNdc` で画面の位置の量にします。
- マウスは下が＋、画面の位置は上が＋なので、Y だけ引きます。

### 解説：閉じ込めを頼むのが PlayerAim の理由

- 閉じ込めるのは「照準を、マウスの動いた量で動かす」ためです。これは照準の**入力の仕方**なので、入力を読む PlayerAim が頼みます。
- AimReticle（照準の UI）はカーソルを隠すだけです（見た目の代わり）。隠すと閉じ込めるは別の頼みで、エンジンも別の関数にしています。
- `OnEnable`／`OnDisable` で頼むので、ポーズや会話で Player の PlayerAim を無効にすれば、カーソルは放されます。シーンを変えたときはエンジンが戻します（`ResetCursorRequests`）。

### 解説：放している間はマウスで動かさない

- `IsCursorConfineActive()` は、エンジンが**本当に閉じ込めているか**です。頼んだかどうか（`IsCursorConfined`）とは違います。
- 一時停止中・ウィンドウが手前でない・エディタで Shift+F1 で放した間は false です。その間、マウスは照準を動かしません。
- エディタでパネルを触りに行く途中で Game ビューを通っても、照準は飛びません。Game ビューを左クリックすると、また閉じ込めます（そのクリックはゲームに渡りません）。
- 前の「カーソルの位置にそのまま置く」動かし方は消しました。動かし方が「動いた量 × 感度」の1つだけになります。

---

## パート F：VS に足すファイル

ソリューションエクスプローラーで「既存の項目を追加」して、4つ入れます（入れ忘れるとリンクエラー）。

| フォルダ | ファイル |
|---|---|
| Source/Scripts/Combat | ImpactEffect.h・ImpactEffect.cpp |
| Source/Scripts/Settings（新しいフォルダ） | PlayerSettings.h・PlayerSettings.cpp |

---

## パート G：エディタでの作業

### G-1. 弾の尾を「薄くして消す」にする

`resources/prefabs/PlayerBullet.prefab` を開いて、一番上（PlayerBullet）の **Trail** を直します。

| 項目 | 値 | 意味 |
|---|---|---|
| After Owner | Fade | 弾が消えた後、形はそのままで薄くして消す |
| Fade Seconds | 0.25 | 薄くしきるまでの秒 |

Life Time（0.6）は飛んでいる間の尾の長さなので、そのままです。

エンジンが変わり、前の `Fade Out After Owner` の項目は無くなりました。Prefab の中に古いキー（`"fadeOutAfterOwner": true`）が残っていても読まれません（After Owner は Shrink で始まります）。保存し直すと消えます。

### G-2. 当たった所に出す火花の Prefab を作る

1. Hierarchy で空の Entity を作り、名前を **PlayerBulletImpact** にする
2. Transform はすべて 0（Scale は 1）
3. **Particle System** を足して、下の表の値にする（書いていない項目は初めの値のまま）
4. Save As Prefab で `resources/prefabs/PlayerBulletImpact.prefab` に保存し、シーンからは消す

| 項目 | 値 | 意味 |
|---|---|---|
| Play On Start | オン | 付いたフレームから出す |
| Looping | オフ | 1回だけ |
| Duration | 0.1 | 1回の長さ（秒。Burst だけなので短くてよい） |
| Stop Action | Destroy | 出し終わったら（粒が全部消えたら）Entity ごと消える |
| Rate Over Time | 0 | 時間では出さない（Burst だけ） |
| Burst Count | 16 | 1回に出す粒の数 |
| Max Particles | 64 | 同時に出ている数の上限 |
| Shape | Sphere | 球の表面から外へ飛び散る |
| Radius | 0.1 | 球の半径（m） |
| From Surface | オン | 表面から出す |
| Lifetime | 0.2 〜 0.4 | 粒が消えるまでの秒 |
| Speed | 3 〜 6 | 飛び散る速さ（m/s） |
| Size | 0.1 〜 0.2 | 粒の大きさ（m） |
| Color A | (0.706, 0.863, 1.0, 1.0) | 弾の尾と同じ水色 |
| Color B | (1, 1, 1, 1) | 白（A と B の間でランダム） |
| Intensity | 3 | 明るさ（ブルームで光る） |
| Drag | 4 | すぐ止まる火花にする |
| End Size Rate | 0 | 縮んで消える |
| End Color | (1, 1, 1, 0) | A 0 で薄くなって消える |
| Align To Velocity | オン | 飛ぶ向きに向ける |
| Stretch | 3 | 飛ぶ向きに細長い線にする |
| Blend | Add | 光る粒 |
| Use Fog | オフ | 霧の中でもくっきり光らせる |

### G-3. 弾に火花を付ける

`PlayerBullet.prefab` の一番上（PlayerBullet）に **ImpactEffect**（カテゴリ Combat）を足して、Prefab に `PlayerBulletImpact` を選んで保存します。

ジャスト反撃の弾（CounterBullet）にも火花を出したいときは、その Prefab にも ImpactEffect を足せば出ます（別の火花の Prefab でもよい）。

### G-4. ボスの Hurtbox を体に合わせる

GameScene の Boss の子、3つの Hurtbox を直します（Transform はどれも 0 のまま。形は Sphere のまま。Damage Multiplier もそのまま）。

| Entity | Center（前） | Radius（前） | Center（後） | Radius（後） |
|---|---|---|---|---|
| Hurtbox Head | (0, 3.0, 2.16) | 1.0 | **(0, 3.1, 2.3)** | **1.3** |
| Hurtbox Front | (0, 2.5, -0.91) | 1.79 | **(0, 1.7, 0.6)** | **1.6** |
| Hurtbox Rear | (0, 2.95, -2.77) | 1.36 | **(0, 1.8, -1.7)** | **1.5** |

**なぜ直すか**
- 弾は Max Aim Height（杖の先＋1 m。台地の上なら高さ 4.8）より上では当たりません。
- 前の Hurtbox Front は体の後ろ寄りで高い所にあったので、弾は胸の表面から 1.5 m ほど奥でやっと当たっていました。火花が体の中に出て見えず、尾も胸に刺さってから消えていました。
- Boss.gltf の形を高さごとに測ると、ネコのローカル（+Z が顔の向き）でこうなっていました。
  - 体：Y 0.25〜3.2、Z −3.0〜2.3、横 ±1.9
  - 頭：Y 1.75〜4.7、Z 1.0〜3.7、横 ±1.4
- 球をそれに合わせて、表面の少し内側に置き直しました。エンジンの Hurtbox のコメントどおり、見た目より少し小さめです。

### G-5. Settings のウィンドウ

- エディタを開くと、Settings のウィンドウにグループ **AimSensitivity** が出ます（中に Mouse と Pad）。
- 値を変えて保存すると、`project/Parameters/AimSensitivity/Mouse.json`・`Pad.json` ができます。保存しない間は、コードに書いた初めの値で動きます。
- Play 中に Default Level や Level の値を変えると、すぐ照準の速さが変わります。

### G-6. Player の PlayerAim

- PlayerAim の Inspector から **Pad Cursor Speed が無くなります**（Pad の Level 3 ＝ 1200 が同じ速さ）。
- シーンの JSON に古いキー `"padCursorSpeed"` が残っていても使われません。シーンを保存し直すと消えます。

---

## H. 確かめたこと

作業用コピー（エンジン 1d45f28・この md のコードと同じ中身）で確かめました。

| 何を | 結果 |
|---|---|
| ビルド | Debug・Development・Release とも成功。前からある警告（DIRECTINPUT_VERSION・LNK4044）のほかは無し |
| Release の起動 | 警告・エラーのログ無し。Settings に AimSensitivity の Mouse・Pad が登録された |
| 壁で止まった弾 | 止まった所に火花が出た（Boss Wall で、画面で見えた） |
| ボスに当てた弾 | 当たりの知らせの位置に火花が出た。G-4 の前は体の中に隠れて見えず、G-4 の後は胸の前に出て見えた |
| 火花の数 | 撃ち続けても、同時にある火花の Entity は 0〜3 個（出し終わったら消えている） |
| 尾 | 当たった弾は動かなくなり、尾が体の表面で終わる |
| カーソル | PlayerAim が有効の間、閉じ込めの頼みが true。ウィンドウが手前のときは本当に閉じ込めていた（IsCursorConfineActive が true） |
| 感度 | 初めの段階 3 で、マウス 1.0・パッド 1200 が読めた |

## 確かめていないこと

- 本物のマウスを動かしたときの照準の速さ・段階を変えたときの違い（私はマウスを動かせないので）
- パッドの右スティック
- エディタで Shift+F1 で放す・Game ビューのクリックで閉じ込め直す動き
- 床で止まった弾の火花（壁と同じ道を通るので出るはず）
- いつものカメラ（Camera Follow の Offset 8.5）での火花の見え方。確かめは引いたカメラ（14）でしたので、近いともっと大きく見えるはずです。小さければ Size・Burst Count・Stretch を上げてください

---

## 後で

- オプションの画面（感度の段階を選ぶ）と、閉じても覚えておく保存（エンジンに保存の仕組みを頼む）
- 感度の値の調整（遊んでから）
