# 照準と射撃（狙って撃つ・大きく回り込むホーミング・高さを合わせる）

## 参照・参考元
- 設計書：`C:\Users\K025G\Downloads\ShooterGameDesign.md`（4章 攻撃・9章 UI・11章 ゲームの仕組み・12章 計画）
- 前の作業：[BossAttack.md](BossAttack.md)（PlayerController・JustCounter・ボス・攻撃表）
- 弾の軌道の参考：ユーザーが送った絵（杖から光る弾がいくつも出て、横・上・後ろへ大きく弧を描いて広がり、長い光の尾を引いて相手へ集まる）
- エンジンの見本：`HTTEngine/project/Sandbox/Source/Scripts/TestBullet`（Hitbox＋Damage Source の弾・Is Spent で消す）
- エンジンの md：`HTTEngine/Docs/Tasks/HitDamage.md`（Hitbox・Damage Source・Is Spent）
- エンジンのコード：`HTTEngine/project/HTTEngine/Systems/Physics/CollisionSystem.h`（`Raycast`・`CollisionFilter`）、`Systems/Combat/HitSystem.h`（`Activate`・`Deactivate`）、`Systems/Effects/TrailSystem.cpp`（光の尾）、`Systems/EngineSystems.cpp`（1フレームの順番）
- エンジンの md：`HTTEngine/Docs/Tasks/ScreenTrailCursor.md`（`GameScreen::NdcToPixel`・`PixelToNdc`、Trail の Fade Out After Owner、`InputManager::SetCursorVisible`）
- エンジンの見本：`HTTEngine/project/Sandbox/Source/Scripts/CursorTrailSamples`（照準とカーソル・3通りの尾）
- 3次ベジェ曲線：https://ja.wikipedia.org/wiki/%E3%83%99%E3%82%B8%E3%82%A7%E6%9B%B2%E7%B7%9A
- 偏りの少ない数の列（R2 列）：Martin Roberts「The Unreasonable Effectiveness of Quasirandom Sequences」https://extremelearning.com.au/unreasonable-effectiveness-of-quasirandom-sequences/
- 画面の点から線を飛ばす（Unity の同じ考え方）：https://docs.unity3d.com/ScriptReference/Camera.ScreenPointToRay.html
- `std::uniform_real_distribution`：https://cpprefjp.github.io/reference/random/uniform_real_distribution.html

---

## 0. 決まったこと

2026-11-07 に相談して決めた。弾の軌道（形）は、同じ日にもう一度相談してやり直した（浅い弧 → 大きく回り込む弧）。

| 項目 | 決まり |
|---|---|
| 狙う | 画面の照準（UI）で狙う。マウスはゲーム画面の中ならカーソルの位置。外へ出たら出た所（画面の端）で止まる。カーソルは閉じ込めない。右スティックは照準を速さで動かす（パッドでも動き方は同じ。パッドはおすすめしないゲーム） |
| 撃つ | RT・右クリックを**押している間ずっと**。押した瞬間に1発、その後は間隔ごと |
| 撃てる状態 | 歩く・止まっている間（Move）だけ。回避ジャンプ中・のけぞり中・倒れた後は、押していても撃たない |
| 弾の軌道 | 照準へ**ホーミング**。**決まった線（3次ベジェ）**で必ず着く。終わりは毎フレーム照準へ取り直す |
| 出る向き | 相手への線から開く角度（Spread）と、線のまわりの側（Roll）。**横・上・後ろまで**出す。撃つたびに**偏りの少ない数の列で順に巡らせ**、少しだけ揺らす |
| 膨らみ | **距離に比例**させ、下限〜上限（m）で止める |
| 膨らむ側と床 | **右〜上〜左だけ**（下へは出さない）。出る向きは下を向かず、着く向きは上を向かないので、弧は杖の先と着く所の低い方より下へ行かない |
| 弾を止める物 | 壁・床・台地・坂に**印の Component（BulletBlocker）**を付け、弾がぶつかったら**消える**。ボス・プレイヤーの体には付けない |
| 進む速さ | **弧に沿って一定の速さ**。照準を動かしても急に速くならず、着くのが遅れるだけ。ただし Max Flight Time のうちには必ず着く |
| 着いた後 | 何にも当たらなかったら、**着いた所で消える**（着いたフレームは残して、そのフレームの当たりを調べる） |
| 高さ | 照準がボス（AimTarget）に重なっていたら、ボスの狙う点の高さへ自動で合わせる。ただし**杖の先から Max Aim Height まで**。弾も**この高さより上にいる間は当たらない**（上へ回っている弾が、飛びかかりで跳んでいるボスに当たらない） |
| 光の尾 | エンジンの Trail を弾の Prefab に付ける。弾が消えても、尾は寿命で消えきるまで残る（Fade Out After Owner） |
| カーソル | 照準の UI が有効な間は、ゲーム画面の上で OS のカーソルを隠す（照準がカーソルの代わり） |
| 威力 | 距離で変えない（Falloff は使わない）。倍率はジャスト反撃のためだけに残す（`Fire(相手, 倍率)`） |
| 体の向き | 変えない（止まってもボス・照準の方を向かない） |
| 撃つアニメ | 作らない |
| 必殺ゲージの入口 | 作らない。弾の Instigator がプレイヤーなので、エンジンがプレイヤーの Script に `OnHitDealt` を送る。ゲージの Script が後でそれを受ける |
| 当たったときの見た目 | 今回は作らない（作りながら別の案を探す） |
| 回避のボタン | パッドは LT か RB にする予定（今回は変えない。遊んでから） |

### エンジンに足りなかった物（エンジン 095a419 で入った。AL4_01 では埋めていない）
この md を写経する前に、エンジンへ先に入れた（エンジンの md：`HTTEngine/Docs/Tasks/ScreenTrailCursor.md`）。AL4_01 はそれを使うだけ。
1. **OS のカーソルを隠す**：`InputManager::SetCursorVisible(false)` で頼むと、ゲーム画面の上にいる間だけ Windows の矢印が隠れる（ほかの窓・ゲームの外・一時停止中はエンジンが出す。シーンを変えると出すに戻る）。照準の UI がカーソルの代わりなので、**AimReticle が有効な間だけ**隠す（パート G）。
2. **画面の位置（端が ±1）と UI のピクセルの変換**：`GameScreen::NdcToPixel`・`PixelToNdc`。どちらも真ん中が 0 なので、位置にも量（動いた分）にも使える。AimReticle（位置）と PlayerAim（右スティックで動かした量）で使う。
3. **持ち主が消えた後も、光の尾が消えきるまで描く**：Trail の `Fade Out After Owner`（初めの値 true）。弾は必ず消える（当たる・止める物・着く）が、尾は TrailSystem が設定を写して持ち、寿命で消えきるまで描く（新しい点は足さない）。弾の Prefab に Trail を付ける（パート I-1）。

---

## 1. 分け方

| 物 | 種類・置き場所 | やること |
|---|---|---|
| `AimTarget` | COMPONENT・`Scripts/Combat` | 照準が「高さを合わせる相手」の印と狙う点（ボスに付ける。道中の壊せる壁にも使える） |
| `BulletBlocker` | COMPONENT・`Scripts/Combat` | 弾を止める物の印（壁・床・台地・坂）と、動いた線で探す道具 `RaycastBulletBlocker`。ボスの毛玉も使う |
| `Projectile` | COMPONENT＋SYSTEM・`Scripts/Combat` | 弾に共通の部分。撃った物（Instigator）と倍率を最初のフレームに Hitbox・Damage Source へ書く・寿命・当てきったら（Is Spent）消える。動き方が弾を動かす `MoveProjectile`（止める物で消える・当たる高さで Hitbox を開け閉め）。ボスの毛玉も使う |
| `HomingArc` | COMPONENT＋SYSTEM・`Scripts/Combat` | 弾の動き方。追う相手へ大きく膨らむ弧（3次ベジェ）を一定の速さで進み、必ず着く。着いたら次のフレームに消える |
| `PlayerAim` | Script・`Scripts/Player` | 照準の画面の点を決めて、そこが指すワールドの点を出し、`Aim Point` の Entity に書く |
| `PlayerShooter` | Script・`Scripts/Player` | RT・右クリックで、間隔ごとに弾を作る。弾ごとに出る向きと膨らみを決める。`Fire(相手, 倍率)` を公開（ジャスト反撃からも呼ぶ） |
| `AimReticle` | Script・`Scripts/UI` | 照準の UI を、PlayerAim の画面の点に置く。照準の見た目を変えるのは後でここに足す |
| `PlayerController` | 1行足す | `CanShoot()`（Move のときだけ true） |
| 弾の Prefab | `resources/prefabs/PlayerBullet.prefab` | Hitbox・Damage Source・見た目 |
| シーン | `GameScene` | 壁・床・台地・坂に BulletBlocker を付ける |

### 1フレームの流れ
```
[Script の Update]
  PlayerAim     ：マウス・右スティック → 照準の画面の点 → カメラから線 → ワールドの点 → Aim Point の位置に書く
  PlayerShooter ：押している・Move・間隔が空いた → Prefab から弾を作り、出る向きと膨らみを決めて、Projectile と HomingArc を AddComponent
[Script の LateUpdate]
  AimReticle    ：照準の UI を画面の点に置く
[SYSTEM]（2つの順番は決まっていない。どちらが先でも同じ結果になるように作っている）
  ProjectileUpdate ：最初のフレームなら Instigator・倍率を書く。当てきった・寿命で消す
  HomingArcUpdate  ：着いた次のフレームなら消す。でなければ Aim Point の今の位置へ、弧の上を一定の速さで進む
                     → MoveProjectile：動いた線が BulletBlocker に当たったら、そこで消す。高さで Hitbox を開け閉め
[エンジン]
  EntityManager::FlushDestroy ：消すと決めた弾を消す（このフレームの当たりより前）
  HitSystem・DamageSystem ：弾の Hitbox がボスの Hurtbox に当たる → ボスの HP が減る → 次のフレームにプレイヤーへ OnHitDealt
```

### 解説：弾の Component を AddComponent で付ける理由
`GameObject::Instantiate` で Prefab から作った物は、Transform だけすぐ付き、ほかの Component（Hitbox・Damage Source）は**次のフレームの頭**に付く（`PrefabManager::Flush`）。なので撃った瞬間には Hitbox の Instigator を書けない。

代わりに、撃つ側が `Projectile`・`HomingArc` を `AddComponent` で付けておく。`AddComponent` の予約も次のフレームの頭に付く（`EntityManager::FlushComponentChanges` → `PrefabManager::Flush` の順）ので、次のフレームには全部そろっている。そのフレームの SYSTEM（`ProjectileUpdate`）が Instigator と倍率を書く。SYSTEM は HitSystem より前に回るので、当たり始めに間に合う。

`Projectile`・`HomingArc` は**弾の Prefab には入れない**（撃つ側が付けるので、Prefab にもあると同じ Component が2つになる）。

---

## パート A：AimTarget（新しいファイル）

`project/Source/Scripts/Combat/AimTarget.h`
```cpp
#pragma once
#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 照準が「高さを合わせる相手」の印（ボス・道中の壊せる壁などに付ける）
//=============================================================================

/// <summary>
/// 照準が高さを合わせる相手
/// <para>照準の線（カメラから照準の UI へ）が、この Entity か子の Collider に当たったら、弾は Point Offset の点へ飛ぶ（高さは PlayerAim の Max Aim Height まで）</para>
/// </summary>
struct AimTarget {
	bool enabled = true;                      // false の間は、照準が高さを合わせない（倒れた後など）
	Vector3 pointOffset = {0.0f, 1.0f, 0.0f}; // 狙う点（この Entity の位置からのずれ。ローカル。回転・大きさも掛かる）
};

// ===== 道具 =====
/// <summary>
/// entity か、その親のどれかに付いている、有効な AimTarget の持ち主を探す（Collider が子に付いていても見つかる）
/// </summary>
/// <returns>見つからなければ無効な Handle</returns>
Handle<Entity> FindAimTargetOwner(Handle<Entity> entity);

/// <summary>
/// AimTarget の狙う点（ワールド）を出す
/// </summary>
/// <returns>entity に有効な AimTarget が無ければ false（out は変えない）</returns>
bool TryGetAimPoint(Handle<Entity> entity, Vector3& out);
```

`project/Source/Scripts/Combat/AimTarget.cpp`
```cpp
#include "AimTarget.h"


//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(AimTarget, "Combat") {
	ui.Field("Enabled###enabled", value.enabled, Tip("false の間は、照準が高さを合わせない（倒れた後など）"));
	ui.Field("Point Offset###pointOffset", value.pointOffset, Tip("狙う点（この Entity の位置からのずれ。ローカル。回転・大きさも掛かる）"));
}


//=============================================================================
// 道具
//=============================================================================
// ===== 持ち主を探す =====
Handle<Entity> FindAimTargetOwner(Handle<Entity> entity) {
	// 自分から親へたどる（Collider は子に付けることがあるので）
	for (Handle<Entity> current = entity; EntityManager::IsAlive(current);) {
		const AimTarget* target = EntityManager::Get<AimTarget>(current);
		if (target != nullptr && target->enabled) {
			return current;
		}
		const Entity* data = EntityManager::Get(current);
		if (data == nullptr) {
			break;
		}
		current = data->parent;
	}
	return {};
}

// ===== 狙う点 =====
bool TryGetAimPoint(Handle<Entity> entity, Vector3& out) {
	const AimTarget* target = EntityManager::Get<AimTarget>(entity);
	const TransformComponent* transform = EntityManager::Get<TransformComponent>(entity);
	if (target == nullptr || !target->enabled || transform == nullptr) {
		return false;
	}
	out = TransformPoint(target->pointOffset, transform->worldMatrix); // ローカルのずれを、回転・大きさごとワールドへ
	return true;
}
```

---

## パート A2：BulletBlocker（新しいファイル）

弾を止める物（壁・床・台地・坂）の印。エンジンは「レイヤーの代わりに、相手が持っている Component で絞る」作り（`CollisionFilter` のコメント）なので、それに合わせた印にしている。ボスの毛玉など、ほかの弾も同じ印を使う。

`project/Source/Scripts/Combat/BulletBlocker.h`
```cpp
#pragma once
#include <HTTEngine/ECS/GameComponent.h>
#include <HTTEngine/Systems/Physics/CollisionSystem.h>

//=============================================================================
// 弾を止める物の印（壁・床・台地・坂など。弾がぶつかったら消える）
//=============================================================================

/// <summary>
/// 弾を止める物の印。Collider と同じ Entity に付ける（親・子の Collider は見ない）
/// <para>キャラ（プレイヤー・ボス）の体の Collider には付けない（弾が Hurtbox に当たる前に、体で消えないように）</para>
/// </summary>
struct BulletBlocker {
	bool enabled = true; // false の間は、弾が通り抜ける（壊れた壁など）
};

// ===== 道具 =====
/// <summary>
/// from から to までの線で、一番近い「弾を止める物」を探す（弾が1フレームに動いた分を調べる。速い弾でもすり抜けない）
/// </summary>
/// <param name="hit">当たった物と位置が入る（当たらなければ変えない）</param>
/// <returns>当たったか</returns>
bool RaycastBulletBlocker(const Vector3& from, const Vector3& to, RaycastHit& hit);
```

`project/Source/Scripts/Combat/BulletBlocker.cpp`
```cpp
#include "BulletBlocker.h"

namespace {
constexpr float kMinRayLength = 0.0001f; // これより短い動きは調べない（動いていない）
} // namespace


//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(BulletBlocker, "Combat") {
	ui.Field("Enabled###enabled", value.enabled, Tip("false の間は、弾が通り抜ける（壊れた壁など）"));
}


//=============================================================================
// 道具
//=============================================================================
// ===== 弾を止める物を探す =====
bool RaycastBulletBlocker(const Vector3& from, const Vector3& to, RaycastHit& hit) {
	// --- 早期リターン ---
	const Vector3 move = to - from;
	const float length = Length(move);
	if (length < kMinRayLength) {
		return false;
	}

	// --- 有効な BulletBlocker を持つ物だけを調べる ---
	const CollisionFilter filter = [](Handle<Entity> entity) {
		const BulletBlocker* blocker = EntityManager::Get<BulletBlocker>(entity);
		return blocker != nullptr && blocker->enabled;
	};
	return CollisionSystem::Raycast(Ray{from, move}, length, hit, filter);
}
```
- `CollisionSystem::Raycast` の向きは長さ1でなくてよい（中で長さ1にする）ので、動いた分 `to - from` をそのまま渡し、調べる長さに `Length` を渡している。
- 印は **Collider と同じ Entity** だけを見る（親をたどらない）。子に Collider を並べた建物なら、Collider を持つ子それぞれに付ける。キャラの体に付けないことをはっきりさせるため。

---

## パート B：Projectile（新しいファイル）

`project/Source/Scripts/Combat/Projectile.h`
```cpp
#pragma once
#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 弾に共通の部分（撃った物・ダメージの倍率・寿命・当てきったら消える・止める物で消える・当たる高さ）
//=============================================================================

/// <summary>
/// 弾に共通の部分。撃つ側が、Prefab から作った弾に AddComponent で付ける（Prefab には入れない）
/// <para>Prefab から作った物の Component は次のフレームの頭に付くので、撃つ側は Hitbox・Damage Source にすぐ書けない。
/// 代わりにここへ入れておき、最初のフレームに ProjectileUpdate が Hitbox の Instigator と Damage Source の Damage へ書く（HitSystem より前なので、当たり始めに間に合う）</para>
/// <para>弾の Prefab には Hitbox（Active・Max Targets 1・Just Enabled オフ）・Damage Source・見た目を付ける。動き方は別の Component（HomingArc など）。
/// 動き方の SYSTEM は、弾を MoveProjectile で動かす（止める物・当たる高さを、動いたそのフレームに調べるため）</para>
/// </summary>
struct Projectile {
	EntityRef instigator;          // 撃った物（Hitbox の Instigator に書く。撃った物には当たらず、当てた知らせ OnHitDealt が届く）
	float damageScale = 1.0f;      // ダメージの倍率（Damage Source の Damage に掛ける。ジャスト反撃の判定の倍率など）
	float lifeTime = 3.0f;         // 残りの寿命（秒。0 以下で消える。動き方が弾を消し損ねたときの保険）
	bool limitHitHeight = false;   // true：Max Hit Height より高い所にいる間は当たらない（Hitbox を切る）
	float maxHitHeight = 0.0f;     // 当たる高さの上限（ワールドの Y。Limit Hit Height のときだけ使う）
	bool isLaunched = false;       // 最初のフレームの書き込みを済ませたか（実行中だけ）
};

// ===== 動き方の SYSTEM から =====
/// <summary>
/// 弾を next へ動かす（動き方の SYSTEM は、弾をいつもこれで動かす）
/// <para>動いた線が「弾を止める物」（BulletBlocker）に当たったら、当たった所に置いて消す。
/// 消さなかったら、当たる高さに合わせて Hitbox を開け閉めする（当てきった弾は開け直さない）</para>
/// </summary>
/// <returns>消すと決めたら false（そのフレームは、もう動かさない）</returns>
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, const Projectile& projectile, const Vector3& next);
```

`project/Source/Scripts/Combat/Projectile.cpp`
```cpp
#include "Projectile.h"

#include <HTTEngine/Components/Combat/DamageSourceComponent.h>
#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "BulletBlocker.h"


//=============================================================================
// 見せ方（撃つ側が作るので、Inspector では様子を見るだけ）
//=============================================================================
COMPONENT(Projectile, "Combat") {
	ui.Field("Instigator###instigator", value.instigator, Tip("撃った物（Hitbox の Instigator に書く。撃った物には当たらず、当てた知らせ OnHitDealt が届く）"));
	ui.Field("Damage Scale###damageScale", value.damageScale, AtLeast(0.0f).Tip("ダメージの倍率（Damage Source の Damage に掛ける。ジャスト反撃の判定の倍率など）"));
	ui.Field("Life Time###lifeTime", value.lifeTime, Tip("残りの寿命（秒。0 以下で消える。動き方が弾を消し損ねたときの保険）"));
	ui.Field("Limit Hit Height###limitHitHeight", value.limitHitHeight, Tip("true：Max Hit Height より高い所にいる間は当たらない（Hitbox を切る）"));
	ui.Field("Max Hit Height###maxHitHeight", value.maxHitHeight, Tip("当たる高さの上限（ワールドの Y。Limit Hit Height のときだけ使う）"));
}


//=============================================================================
// 毎フレーム
//=============================================================================
void ProjectileUpdate(Handle<Entity> entity, Projectile& projectile, float deltaTime) {
	HitboxComponent* hitbox = EntityManager::Get<HitboxComponent>(entity);

	// --- 最初のフレーム：撃った物と倍率を、Hitbox・Damage Source へ書く ---
	if (!projectile.isLaunched) {
		projectile.isLaunched = true;
		if (hitbox != nullptr) {
			hitbox->instigator = projectile.instigator;
		}
		if (DamageSourceComponent* source = EntityManager::Get<DamageSourceComponent>(entity)) {
			source->damage *= projectile.damageScale;
		}
	}

	// --- 消える：当てきった（前のフレームの終わりに HitSystem が数えた）か、寿命が尽きた ---
	projectile.lifeTime -= deltaTime;
	const bool isSpent = (hitbox != nullptr) && hitbox->IsSpent();
	if (isSpent || projectile.lifeTime <= 0.0f) {
		EntityManager::Destroy(entity);
	}
}
SYSTEM(ProjectileUpdate);


//=============================================================================
// 動き方の SYSTEM から
//=============================================================================
// ===== 弾を動かす =====
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, const Projectile& projectile, const Vector3& next) {
	// --- 止める物：動いた線が当たったら、当たった所に置いて消す ---
	// 弾は親を持たない（Translation がそのままワールドの位置）
	RaycastHit block;
	if (RaycastBulletBlocker(transform.translation, next, block)) {
		transform.translation = block.point;
		EntityManager::Destroy(entity);
		return false;
	}
	transform.translation = next;

	// --- 当たる高さ：上限より上にいる間は Hitbox を切る ---
	// Activate は「新しい攻撃の回」を始める（当てた記録が空になる）ので、段階が変わるときだけ呼ぶ。当てきった弾は開け直さない
	HitboxComponent* hitbox = EntityManager::Get<HitboxComponent>(entity);
	if (hitbox == nullptr || !projectile.limitHitHeight || hitbox->IsSpent()) {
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
- SYSTEM の引数に `HitboxComponent&` を書かず、中で `EntityManager::Get` で取っている。Hitbox を付け忘れた Prefab でも寿命で消えるように（引数に書くと、Hitbox が無い弾ではこの関数が呼ばれず、消えなくなる）。

### 解説：「止める物」と「当たる高さ」を、動き方の SYSTEM から呼ぶ理由
- SYSTEM の回る順番は決められない（`SYSTEM(...)` で登録した順＝ファイルが読まれた順で、決まりが無い）。`ProjectileUpdate` の中で調べると、`HomingArcUpdate` より先に回ったフレームは「前のフレームの位置」で調べることになり、1フレーム遅れる（壁の向こうへ1フレーム出て見える・高さの切り替えが1フレームずれる）。
- そこで「弾を動かす」をいつも `MoveProjectile` に通し、**動かしたその場で**調べる。弾の決まり（止める物・当たる高さ）は Projectile に1つだけ置き、動き方（HomingArc・後で作る毛玉のまっすぐ飛ぶ動きなど）は呼ぶだけにする。
- 消すと決めた Entity は、そのフレームの当たり（`HitSystem::Update`）より前に消える（`EngineSystems.cpp` の順番：SYSTEM → … → `EntityManager::FlushDestroy` → `HitSystem::Update`）。壁で消える弾はそのフレームに当たらない。
- `HitSystem::Activate` は「新しい攻撃の回」を始める（当てた相手の記録が空になる）。毎フレーム呼ぶと、同じ相手に何度も当たってしまうので、**段階が変わるときだけ**呼ぶ。当てきった弾（Is Spent）は開け直さない（開け直すと当てた数が 0 に戻り、もう1回当たる）。

---

## パート C：HomingArc（新しいファイル）

`project/Source/Scripts/Combat/HomingArc.h`
```cpp
#pragma once
#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 弾の動き方：追う相手へ、大きく膨らむ弧（3次ベジェ）で必ず着く
//=============================================================================

/// <summary>
/// 追う相手へ、大きく膨らむ弧（3次ベジェ）で必ず着く動き。撃つ側が、Prefab から作った弾に Projectile と一緒に AddComponent で付ける（Prefab には入れない）
/// <para>弧の4つの点：始まり＝出た所、1つ目の制御点＝撃った時に決めた所（出る向きと膨らみ）、
/// 2つ目の制御点＝終わりから、まっすぐの線を戻った所（下からは着かない）、終わり＝追う相手の今の位置（毎フレーム取り直す）</para>
/// <para>弧の上を Speed（m/s）で進む。ただし Max Flight Time（秒）のうちには必ず着く。着いたフレームはそこに残り（そのフレームの当たりを調べるため）、次のフレームに消える</para>
/// <para>Projectile が無いと動かない（弾を Projectile の MoveProjectile で動かすため）</para>
/// </summary>
struct HomingArc {
	EntityRef target;                          // 追う相手（その Entity のワールドの位置へ着く）
	Vector3 start = {0.0f, 0.0f, 0.0f};        // 出た所（ワールド）
	Vector3 launchControl = {0.0f, 0.0f, 0.0f}; // 1つ目の制御点（ワールド。出る向きと膨らみ。撃った時に決めたまま）
	Vector3 targetPoint = {0.0f, 0.0f, 0.0f};  // 着く所（ワールド。追う相手が居る間は毎フレーム書き直す）
	float speed = 20.0f;                       // 弧の上を進む速さ（m/s）
	float maxFlightTime = 1.5f;                // 遅くてもこの秒のうちに着く（照準を振り回しても、周りを回り続けない）
	float progress = 0.0f;                     // 弧のどこまで進んだか（0 で始まり、1 で着いた。実行中だけ）
	bool hasArrived = false;                   // 着いたか（次のフレームに消える。実行中だけ）
};
```

`project/Source/Scripts/Combat/HomingArc.cpp`
```cpp
#include "HomingArc.h"

#include <algorithm>

#include "Projectile.h"

namespace {
constexpr float kMinLineLength = 0.001f;        // 始まりと終わりがこれより近いと、線の向きが決まらない（まっすぐ扱い）
constexpr float kArriveControlRate = 1.0f / 3.0f; // 2つ目の制御点を、終わりから「まっすぐの線の長さ × これ」だけ戻す（1/3 で、まっすぐの線と同じ入り方）
constexpr int kStepCount = 4;                   // 1フレームの進みを何回に分けて測るか（大きく曲がる所でも、速さがそろうように）
constexpr float kMinCurveSpeed = 0.001f;        // 弧の傾きがこれより小さい所（尖った所）で、進みが大きくなりすぎないように

/// <summary>
/// 弧の4つの点（3次ベジェ）
/// </summary>
struct ArcPoints {
	Vector3 p0; // 始まり
	Vector3 c1; // 1つ目の制御点
	Vector3 c2; // 2つ目の制御点
	Vector3 p1; // 終わり
};

/// <summary>
/// 今の弧の4つの点を作る（終わりが動くので、毎フレーム作り直す）
/// </summary>
ArcPoints MakeArcPoints(const HomingArc& arc) {
	ArcPoints points{arc.start, arc.launchControl, arc.targetPoint, arc.targetPoint};
	const Vector3 line = arc.targetPoint - arc.start;
	const float length = Length(line);
	if (length < kMinLineLength) {
		return points; // ほぼ同じ所：2つ目の制御点は終わりのまま
	}

	// --- 着く向き：まっすぐの線の向き。ただし上へ向かっては着かない（下から着くと、終わりより下へ潜ることがある）---
	Vector3 arrive = line / length;
	arrive.y = (std::min)(arrive.y, 0.0f);
	if (LengthSq(arrive) < kMinLineLength) {
		return points; // 真上へ向かう線：2つ目の制御点は終わりのまま
	}
	points.c2 = arc.targetPoint - Normalize(arrive) * (length * kArriveControlRate);
	return points;
}

/// <summary>
/// 弧の上の位置（(1-t)^3 P0 + 3(1-t)^2 t C1 + 3(1-t) t^2 C2 + t^3 P1）
/// </summary>
Vector3 CalcArcPoint(const ArcPoints& points, float t) {
	const float u = 1.0f - t;
	return points.p0 * (u * u * u) + points.c1 * (3.0f * u * u * t) + points.c2 * (3.0f * u * t * t) + points.p1 * (t * t * t);
}

/// <summary>
/// 弧の傾き（t を 1 進めたときに動く向きと長さ。3(1-t)^2 (C1-P0) + 6(1-t)t (C2-C1) + 3t^2 (P1-C2)）
/// </summary>
Vector3 CalcArcTangent(const ArcPoints& points, float t) {
	const float u = 1.0f - t;
	return (points.c1 - points.p0) * (3.0f * u * u) + (points.c2 - points.c1) * (6.0f * u * t) + (points.p1 - points.c2) * (3.0f * t * t);
}
} // namespace


//=============================================================================
// 見せ方（撃つ側が作るので、Inspector では様子を見るだけ）
//=============================================================================
COMPONENT(HomingArc, "Combat") {
	ui.Field("Target###target", value.target, Tip("追う相手（その Entity のワールドの位置へ着く）"));
	ui.Field("Launch Control###launchControl", value.launchControl, Tip("1つ目の制御点（ワールド。出る向きと膨らみ。撃った時に決めたまま）"));
	ui.Field("Speed###speed", value.speed, AtLeast(0.0f).Tip("弧の上を進む速さ（m/s）"));
	ui.Field("Max Flight Time###maxFlightTime", value.maxFlightTime, AtLeast(0.0f).Tip("遅くてもこの秒のうちに着く（照準を振り回しても、周りを回り続けない）"));
}


//=============================================================================
// 毎フレーム
//=============================================================================
void HomingArcUpdate(Handle<Entity> entity, HomingArc& arc, Projectile& projectile, TransformComponent& transform, float deltaTime) {
	// --- 早期リターン ---
	if (deltaTime <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}

	// --- 着いた次のフレーム：消える（着いたフレームの当たりは、HitSystem が調べ終わっている）---
	if (arc.hasArrived) {
		EntityManager::Destroy(entity);
		return;
	}

	// --- 追う相手の今の位置（居なくなったら、最後に見た所のまま）---
	const Handle<Entity> target = EntityManager::Find(arc.target);
	if (const TransformComponent* targetTransform = EntityManager::Get<TransformComponent>(target)) {
		arc.targetPoint = GetWorldPosition(*targetTransform);
	}
	const ArcPoints points = MakeArcPoints(arc);

	// --- 弧の上を Speed で進む ---
	// t の進み ＝ 進む距離 ÷ 弧の傾きの長さ。傾きは場所で変わるので、何回かに分けて測る
	const float before = arc.progress;
	const float stepDistance = arc.speed * deltaTime / static_cast<float>(kStepCount);
	for (int i = 0; i < kStepCount && arc.progress < 1.0f; ++i) {
		const float curveSpeed = (std::max)(Length(CalcArcTangent(points, arc.progress)), kMinCurveSpeed);
		arc.progress += stepDistance / curveSpeed;
	}

	// --- 遅くても Max Flight Time のうちに着く（終わりが逃げ続けても、進みの下限で追いつく）---
	if (arc.maxFlightTime > 0.0f) {
		arc.progress = (std::max)(arc.progress, before + deltaTime / arc.maxFlightTime);
	} else {
		arc.progress = 1.0f; // 0 秒：すぐ着く
	}
	arc.progress = (std::min)(arc.progress, 1.0f);

	// --- 動かす（止める物に当たったら、そこで消える）---
	const Vector3 next = (arc.progress >= 1.0f) ? arc.targetPoint : CalcArcPoint(points, arc.progress);
	if (!MoveProjectile(entity, transform, projectile, next)) {
		return;
	}
	arc.hasArrived = (arc.progress >= 1.0f);
}
SYSTEM(HomingArcUpdate);
```

### 解説：大きく膨らむ弧（3次ベジェ）
- 4つの点 P0（出た所）・C1・C2・P1（着く所）から、`(1-t)³P0 + 3(1-t)²t C1 + 3(1-t)t² C2 + t³P1` で、t が 0→1 のときに P0 から P1 へ進む線になる。出る向きは P0→C1、着く向きは C2→P1。
- **C1 は撃った時に決めて動かさない**（撃つ側が「出る向き × 膨らみ」で置く）。横・上・後ろへ置けば、弾はそちらへ大きく出てから回り込む。
- **C2 は毎フレーム作り直す**：終わり P1 から、まっすぐの線（P0→P1）の向きに、線の長さの 1/3 だけ戻った所。弾は最後に相手の方へまっすぐ入る（1/3 は、C1 も線の上にあれば、ちょうどまっすぐの線になる長さ）。
- P1 は毎フレーム追う相手の今の位置に取り直す。式の P1・C2 に掛かる重さ `3(1-t)t² + t³` は、出たばかり（t が小さい）ではほぼ 0 なので、照準を動かしても、出たばかりの弾は形を保ち、着く前の弾ほど強く付いて来る。

### 解説：床に潜らない理由
- 3次ベジェの重さ `(1-t)³`・`3(1-t)²t`・`3(1-t)t²`・`t³` は、0〜1 の間でいつも 0 以上で、足すと 1 になる。なので弧の高さは、4つの点の高さの一番低い物より下へは行かない。
- 撃つ側は **出る向きを下へ向けない**（C1 の高さ ≧ P0 の高さ）。HomingArc は **着く向きを上へ向けない**（C2 の高さ ≧ P1 の高さ）。すると4つの点の一番低い物は「杖の先と着く所の低い方」になり、弧はそれより下へ行かない。
- 照準の点は、床・壁を指したときは杖の先の高さ、ボスを指したときはボスの狙う点（杖の先より上）なので、弾は杖の先の高さより下へ行かない。
- それでも床より下の点を追うことがあれば（追う相手が床に潜るなど）、`MoveProjectile` が床（BulletBlocker）で止める。

### 解説：弧の上を一定の速さで進む
- t を一定の割合で進めると、弧の傾き（t を 1 進めたときに動く長さ）が場所で違うので、大きく曲がる所と、まっすぐな所で速さが変わる。
- そこで毎フレーム「進む距離 ÷ その場所の傾きの長さ」だけ t を進める。傾きは進む間にも変わるので、1フレームを 4 回に分けて測る（`kStepCount`）。
- 照準を遠くへ動かすと弧が長くなるが、弾の速さは変わらず、着くのが遅れるだけ。ただし `Max Flight Time` の秒のうちには必ず着くように、t の進みに下限（`deltaTime ÷ Max Flight Time`）を付けている。照準を振り回し続けても、弾が周りを回り続けることはない。
- 照準が動いている間は、弾が「動く終わり」に付いて行く分だけ、着く前が少し速くなる（試しで、左右に振れ幅 7 m・最も速い所 14 m/s で振ったとき、24 m/s が最大 33 m/s ほど）。止まった照準では速さは変わらない。

### 解説：着いたフレームは残って、次のフレームに消える
- 消すと決めた Entity は、そのフレームの当たり（`HitSystem::Update`）より前に消える。着いたフレームに消すと、ちょうど着いた所でボスに重なっていても当たらない。
- なので着いたフレームは照準の所に残し（`hasArrived`）、次のフレームの頭で消す。そのフレームに当たっていれば、Projectile も当てきり（Is Spent）で消す（どちらが先でも、消すのは1回）。

---

## パート D：PlayerController（1行足す）

`project/Source/Scripts/Player/PlayerController.h` のゲッター

前：
```cpp
	bool CanDodge() const;                                          // 回避を始められるか
```
後：
```cpp
	bool CanDodge() const;                                          // 回避を始められるか
	bool CanShoot() const { return state_ == PlayerState::Move; }   // 撃てるか（歩く・止まっている間だけ。回避・のけぞり・倒れた後は撃たない）
```

---

## パート E：PlayerShooter（新しいファイル）

`project/Source/Scripts/Player/PlayerShooter.h`
```cpp
#pragma once
#include <cstdint>
#include <random>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// プレイヤーの射撃（RT・右クリックを押している間、照準へ撃つ）
//=============================================================================

/// <summary>
/// プレイヤーの射撃
/// <para>同じ Entity の PlayerAim（照準・高さの上限）・PlayerController（撃てる状態か）を使う。弾は Bullet Prefab から作り、Projectile と HomingArc を付ける</para>
/// <para>出る向きは「相手への線から開く角度（Spread）」と「線のまわりの側（Roll。右 0・上 90・左 180。下へは出さない）」。撃つたびに偏りの少ない数の列で巡らせ、少しだけ揺らす</para>
/// </summary>
class PlayerShooter : public Script {
public:
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== ほかの Script から =====
	/// <summary>
	/// 弾を1発撃つ（ジャスト反撃からも呼ぶ）
	/// </summary>
	/// <param name="target">弾が追う相手（その Entity のワールドの位置へ着く）</param>
	/// <param name="damageScale">ダメージの倍率（弾の Prefab の Damage Source の Damage に掛ける）</param>
	void Fire(GameObject target, float damageScale = 1.0f);

	Vector3 GetMuzzlePosition() const; // 杖の先（ワールド）

private:
	static bool IsFirePressed();                      // 撃つボタンを押しているか
	Vector3 NextLaunchDirection(const Vector3& line); // 次の弾の出る向き（長さ1。下は向かない）。line は杖の先から着く所への線

	// ===== Inspector で変える値 =====
	uint32_t bulletPrefab_ = 0;                 // 撃つ弾の Prefab（Hitbox・Damage Source・見た目を付けた物）
	float fireInterval_ = 0.15f;                // 撃つ間隔（秒）
	Vector3 muzzleOffset_ = {0.3f, 0.8f, 0.4f}; // 杖の先（足元からのずれ。プレイヤーの向きで回る）
	float bulletSpeed_ = 24.0f;                 // 弾が弧の上を進む速さ（m/s）
	float maxFlightTime_ = 1.2f;                // 遅くてもこの秒のうちに着く（照準を振り回しても、周りを回り続けない）
	float minSpreadAngle_ = 40.0f;              // 出る向きが、相手への線から開く角度の下限（度）
	float maxSpreadAngle_ = 150.0f;             // 出る向きが、相手への線から開く角度の上限（度。90 より大きいと後ろへ出て回り込む）
	float spreadJitter_ = 8.0f;                 // 出る向きの揺らぎ（度。開く角度と側に、±この範囲でランダムに足す）
	float bulgeRate_ = 0.6f;                    // 膨らみ ＝ 相手までの距離 × これ（膨らみは、杖の先から1つ目の制御点までの距離。弾が離れるのはその半分弱）
	float minBulge_ = 3.0f;                     // 膨らみの下限（m。近い相手でも、これだけは大きく回る）
	float maxBulge_ = 10.0f;                    // 膨らみの上限（m。遠い相手でも、画面の外へ出過ぎない）
	float bulletLifeTime_ = 3.0f;               // 弾の寿命（秒。Max Flight Time より長くする。消し損ねたときの保険）

	// ===== 実行中だけの値 =====
	float fireTimer_ = 0.0f;                      // 次に撃てるまでの残りの秒
	float sequenceRoll_ = 0.5f;                   // 偏りの少ない数の列の今の値（0〜1。側 Roll に使う）
	float sequenceSpread_ = 0.5f;                 // 同じ列のもう1つの値（0〜1。開く角度 Spread に使う）
	std::mt19937 random_{std::random_device{}()}; // 出る向きの揺らぎを決める乱数
};
```

`project/Source/Scripts/Player/PlayerShooter.cpp`
```cpp
#include "PlayerShooter.h"

#include <algorithm>
#include <cmath>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Input/InputManager.h>

#include "PlayerAim.h"
#include "PlayerController.h"
#include "Source/Scripts/Combat/HomingArc.h"
#include "Source/Scripts/Combat/Projectile.h"

SCRIPT(PlayerShooter, "Player");

namespace {
constexpr float kTriggerThreshold = 0.5f; // RT をこれより深く引いたら「押している」
constexpr int kMouseRightButton = 1;      // 右クリック（0 が左、1 が右）
constexpr float kMaxRollAngle = 180.0f;   // 出る側の範囲（度。0 で右、90 で上、180 で左。下へは出さない＝床に潜らない）
constexpr float kMaxSpreadAngle = 180.0f; // 開く角度の範囲の上限（度。180 で真後ろ）
constexpr float kMinLineLength = 0.001f;  // 杖の先と着く所がこれより近いと、線の向きが決まらない
constexpr Vector3 kWorldUp = {0.0f, 1.0f, 0.0f};      // 線の「上」を作る基準
constexpr Vector3 kWorldRight = {1.0f, 0.0f, 0.0f};   // 線が真上・真下を向いているときの「右」
constexpr Vector3 kWorldForward = {0.0f, 0.0f, 1.0f}; // 線の向きが決まらないときの「前」

// --- 偏りの少ない数の列（R2 列）---
// 2つの値を、撃つたびに決まった量だけ足して 1 で折り返す。足す量は「プラスチック数」g（g^3 = g + 1 の実数解）の 1/g と 1/g^2
// どこで区切っても 2つの値の組が四角の中に偏らずに散る（黄金比を2次元にした物）
constexpr float kPlasticNumber = 1.32471795724474602596f;                     // g
constexpr float kSequenceStepRoll = 1.0f / kPlasticNumber;                    // 側 Roll の値に足す量（1/g）
constexpr float kSequenceStepSpread = 1.0f / (kPlasticNumber * kPlasticNumber); // 開く角度 Spread の値に足す量（1/g^2）

/// <summary>
/// 0〜1 の値に step を足し、1 を超えたら折り返す
/// </summary>
float AdvanceSequence(float value, float step) {
	const float next = value + step;
	return next - std::floor(next);
}
} // namespace


//=============================================================================
// 更新
//=============================================================================
void PlayerShooter::Update() {
	const float dt = Time::GetDeltaTime();
	// --- 早期リターン ---
	if (dt <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}

	// --- 間隔 ---
	fireTimer_ = (std::max)(0.0f, fireTimer_ - dt);

	// --- 撃つか（押している・撃てる状態・間隔が空いた）---
	const PlayerController* controller = GetComponent<PlayerController>();
	const bool canShoot = (controller != nullptr) && controller->CanShoot();
	if (!IsFirePressed() || !canShoot || fireTimer_ > 0.0f) {
		return;
	}
	const PlayerAim* aim = GetComponent<PlayerAim>();
	if (aim == nullptr) {
		return; // PlayerAim を付け忘れている
	}
	Fire(aim->GetAimPointObject());
	fireTimer_ = fireInterval_; // 押した瞬間に1発、その後は間隔ごと
}


//=============================================================================
// 撃つ
//=============================================================================
// ===== 1発撃つ =====
void PlayerShooter::Fire(GameObject target, float damageScale) {
	// --- 早期リターン ---
	if (bulletPrefab_ == 0) {
		LogManager::Warning("PlayerShooter：Bullet Prefab が選ばれていません");
		return;
	}
	if (!target) {
		return; // 追う相手が居ない
	}

	// --- 弾を作る（Hitbox などが付くのは次のフレームの頭。Projectile・HomingArc も同じときに付く）---
	const Vector3 muzzle = GetMuzzlePosition();
	const GameObject bullet = GameObject::Instantiate(bulletPrefab_, muzzle);
	if (!bullet) {
		return; // Prefab が読めていない
	}

	// --- 弾に共通の部分（高さの上限は、照準が高さを合わせる上限と同じ＝飛びかかりで高く跳んだ相手には当たらない）---
	Projectile projectile;
	projectile.instigator = EntityManager::RefOf(gameObject.handle);
	projectile.damageScale = damageScale;
	projectile.lifeTime = bulletLifeTime_;
	if (const PlayerAim* aim = GetComponent<PlayerAim>()) {
		projectile.limitHitHeight = true;
		projectile.maxHitHeight = muzzle.y + aim->GetMaxAimHeight();
	}
	bullet.AddComponent(projectile);

	// --- 動き方：照準へ大きく膨らむ弧で着く ---
	// 膨らみ ＝ 距離 × 割合 を、下限〜上限で止める（下限と上限を逆に入れても動くように並べ直す）
	const Vector3 targetPoint = GetWorldPosition(target.transform);
	const Vector3 line = targetPoint - muzzle;
	const float lowBulge = (std::min)(minBulge_, maxBulge_);
	const float highBulge = (std::max)(minBulge_, maxBulge_);
	const float bulge = std::clamp(Length(line) * bulgeRate_, lowBulge, highBulge);

	HomingArc arc;
	arc.target = EntityManager::RefOf(target.handle);
	arc.start = muzzle;
	arc.launchControl = muzzle + NextLaunchDirection(line) * bulge;
	arc.targetPoint = targetPoint;
	arc.speed = bulletSpeed_;
	arc.maxFlightTime = maxFlightTime_;
	bullet.AddComponent(arc);
}

// ===== 次の弾の出る向き =====
Vector3 PlayerShooter::NextLaunchDirection(const Vector3& line) {
	// --- 線の「前・右・上」（線が真上・真下なら、世界の右を使う）---
	const float length = Length(line);
	const Vector3 forward = (length > kMinLineLength) ? line / length : kWorldForward;
	Vector3 right = Cross(kWorldUp, forward);
	right = (LengthSq(right) > kMinLineLength) ? Normalize(right) : kWorldRight;
	const Vector3 up = Cross(forward, right);

	// --- 偏りの少ない数の列を1つ進めて、側と開く角度にする（少しだけ揺らす）---
	sequenceRoll_ = AdvanceSequence(sequenceRoll_, kSequenceStepRoll);
	sequenceSpread_ = AdvanceSequence(sequenceSpread_, kSequenceStepSpread);
	std::uniform_real_distribution<float> jitterDistribution(-spreadJitter_, spreadJitter_);
	const float lowSpread = (std::min)(minSpreadAngle_, maxSpreadAngle_);
	const float highSpread = (std::max)(minSpreadAngle_, maxSpreadAngle_);
	const float rollDegree = std::clamp(sequenceRoll_ * kMaxRollAngle + jitterDistribution(random_), 0.0f, kMaxRollAngle);
	const float spreadDegree = std::clamp(lowSpread + (highSpread - lowSpread) * sequenceSpread_ + jitterDistribution(random_), 0.0f, kMaxSpreadAngle);

	// --- 向き：線から Spread だけ開き、線のまわりの Roll の側へ ---
	const float roll = rollDegree * kDegToRad;
	const float spread = spreadDegree * kDegToRad;
	const Vector3 side = right * std::cos(roll) + up * std::sin(roll);
	Vector3 direction = forward * std::cos(spread) + side * std::sin(spread);

	// --- 下は向かない（線が下を向いていると、前寄りの向きが下を向くことがある）---
	// 出る向きが下を向かず、着く向きが上を向かなければ、弧は杖の先と着く所の低い方より下へ行かない（HomingArc の解説）
	direction.y = (std::max)(direction.y, 0.0f);
	return (LengthSq(direction) > kMinLineLength) ? Normalize(direction) : kWorldUp;
}

// ===== 杖の先 =====
Vector3 PlayerShooter::GetMuzzlePosition() const { return TransformPoint(muzzleOffset_, transform.worldMatrix); }

// ===== 撃つボタン =====
bool PlayerShooter::IsFirePressed() { return InputManager::GetRightTrigger() > kTriggerThreshold || InputManager::IsMouseButtonPressed(kMouseRightButton); }


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerShooter::Fields(ComponentUI& ui) {
	ui.AssetField("Bullet Prefab###bulletPrefab", bulletPrefab_, AssetType::Prefab, Tip("撃つ弾の Prefab（Hitbox・Damage Source・見た目を付けた物）"));
	ui.Field("Fire Interval###fireInterval", fireInterval_, AtLeast(0.0f).Tip("撃つ間隔（秒）"));
	ui.Field("Muzzle Offset###muzzleOffset", muzzleOffset_, Tip("杖の先（足元からのずれ。プレイヤーの向きで回る）"));
	ui.Field("Bullet Speed###bulletSpeed", bulletSpeed_, AtLeast(0.0f).Tip("弾が弧の上を進む速さ（m/s）"));
	ui.Field("Max Flight Time###maxFlightTime", maxFlightTime_, AtLeast(0.0f).Tip("遅くてもこの秒のうちに着く（照準を振り回しても、周りを回り続けない）"));
	ui.Field("Min Spread Angle###minSpreadAngle", minSpreadAngle_, Range(0.0f, kMaxSpreadAngle).Tip("出る向きが、相手への線から開く角度の下限（度）"));
	ui.Field("Max Spread Angle###maxSpreadAngle", maxSpreadAngle_, Range(0.0f, kMaxSpreadAngle).Tip("出る向きが、相手への線から開く角度の上限（度。90 より大きいと後ろへ出て回り込む）"));
	ui.Field("Spread Jitter###spreadJitter", spreadJitter_, AtLeast(0.0f).Tip("出る向きの揺らぎ（度。開く角度と側に、±この範囲でランダムに足す）"));
	ui.Field("Bulge Rate###bulgeRate", bulgeRate_, AtLeast(0.0f).Tip("膨らみ ＝ 相手までの距離 × これ（膨らみは、杖の先から1つ目の制御点までの距離。弾が離れるのはその半分弱）"));
	ui.Field("Min Bulge###minBulge", minBulge_, AtLeast(0.0f).Tip("膨らみの下限（m。近い相手でも、これだけは大きく回る）"));
	ui.Field("Max Bulge###maxBulge", maxBulge_, AtLeast(0.0f).Tip("膨らみの上限（m。遠い相手でも、画面の外へ出過ぎない）"));
	ui.Field("Bullet Life Time###bulletLifeTime", bulletLifeTime_, AtLeast(0.0f).Tip("弾の寿命（秒。Max Flight Time より長くする。消し損ねたときの保険）"));
}
```

### 解説：出る向き（Spread と Roll）
- 杖の先から着く所への線を「前」にして、線と直角な「右」と「上」を作る（`Cross`）。
- **Roll**（線のまわりの側）で「右」と「上」を回して横の向きを決める（0 で右・90 で上・180 で左。下半分は使わない）。
- **Spread**（線から開く角度）で「前」と横の向きを混ぜる。0 でまっすぐ、90 で真横、90 より大きいと後ろ向きに出て、弾は後ろから回り込む。
- 線が下を向いていると（低い所を狙うと）、前寄りの向きが少し下を向くことがある。床に潜らない決まり（HomingArc の解説）を守るため、最後に向きの Y を 0 より下にしない。

### 解説：偏りの少ない数の列（R2 列）
- 毎回ランダムに選ぶと、1秒に約 7 発しか無いので、たまたま片側に寄って見えることがある。そこで「撃つたびに決まった量を足して、1 を超えたら折り返す」数の列で、側（Roll）と開く角度（Spread）を巡らせる。
- 足す量は、プラスチック数 g（`g³ = g + 1` の実数解。約 1.3247）を使った `1/g` と `1/g²`。1次元の黄金比（黄金角）を2次元に広げた物で、どこで区切っても、2つの値の組が四角の中に偏らずに散る（参考元の Martin Roberts の記事）。
- このままだと機械的に見えるので、`Spread Jitter` の度だけ、ランダムに揺らす。

### 解説：`std::uniform_real_distribution`
- `std::mt19937`（乱数の元）から、決めた範囲の中の小数を、どの値も同じくらいの出やすさで取り出す道具。`jitterDistribution(random_)` と呼ぶたびに、`-Spread Jitter` 以上 `+Spread Jitter` 未満の値が1つ出る。
- 範囲の下限が上限より大きいと決まりの外（未定義の動作）。`Spread Jitter` は Inspector で 0 以上にしか入らない（`AtLeast(0.0f)`）ので、下限 ≦ 上限になる。
- 作るのは軽いので、撃つたびに作ってよい（範囲が Inspector で変わっても、次の弾からそのまま効く）。

### 解説：膨らみと、当たる高さ
- 膨らみ（C1 を杖の先からどれだけ離すか）＝ 距離 × `Bulge Rate` を `Min Bulge`〜`Max Bulge` で止める。中くらいの距離ではどこで撃っても同じ形、近い相手でも下限ぶんは大きく回り、遠い相手でも上限で画面の外へ出過ぎない。下限＝上限にすれば、いつも同じ m にもできる。弾が線から一番離れるのは、その半分弱（3次ベジェの `3(1-t)²t` の一番大きい値 4/9）。
- 当たる高さの上限は、PlayerAim の Max Aim Height（照準が高さを合わせる上限）と**同じ値**を使う。「飛びかかりで高く跳んだボスには当たらない」を、照準と弾で同じ1つの値で決めるため。上へ大きく回っている間の弾は当たらず、降りて来て上限より下に入ってから当たる。

---

## パート F：PlayerAim（新しいファイル）

`project/Source/Scripts/Player/PlayerAim.h`
```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// プレイヤーの照準（画面の点を決めて、そこが指すワールドの点を出す）
//=============================================================================

/// <summary>
/// プレイヤーの照準
/// <para>画面の点：マウスがゲーム画面の中で動いたらその位置。外へ出たら、出た所（画面の端）で止まる。右スティックでは、今の所から速さで動かす（最後に動かした方が勝つ）</para>
/// <para>ワールドの点：カメラから画面の点へ線を飛ばし、AimTarget の付いた物に当たったら、その狙う点（高さは杖の先 ＋ Max Aim Height まで）。
/// ほかの物（床・壁）なら、当たった所の真上の、杖の先の高さ。何にも当たらなければ、杖の先の高さの平面との交わり</para>
/// <para>出したワールドの点は Aim Point の Entity の位置に書く（弾はこの Entity を追う）。照準の UI を置くのは AimReticle</para>
/// </summary>
class PlayerAim : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター =====
	Vector2 GetScreenPosition() const { return screenPosition_; } // 照準の画面の位置（真ん中 0、右と上が＋、端が ±1）
	GameObject GetAimPointObject() const { return aimPoint_; }   // 照準のワールドの点を書く Entity（弾はこれを追う）
	Handle<Entity> GetAimTarget() const { return aimTarget_; }   // 照準が高さを合わせている相手（AimTarget の持ち主。無ければ無効）
	float GetMaxAimHeight() const { return maxAimHeight_; }      // 杖の先から、高さを合わせる上限（m。弾が当たる高さの上限にも使う）

private:
	void UpdateScreenPosition(); // マウス・右スティックで、照準の画面の位置を動かす
	void UpdateAimPoint();       // 照準の画面の位置から、ワールドの点を出す
	Vector3 GetMuzzlePosition() const; // 杖の先（PlayerShooter が無ければ自分の位置）

	// ===== Inspector で変える値 =====
	GameObject aimPoint_;            // 照準のワールドの点を書く Entity（見えない空の Entity。弾はこれを追う）
	float maxAimHeight_ = 1.0f;      // 杖の先から、高さを合わせる上限（m。これより高い所にいる相手には届かない）
	float padCursorSpeed_ = 1200.0f; // 右スティックで照準を動かす速さ（ピクセル／秒。倒しきったとき）

	// ===== 実行中だけの値 =====
	Vector2 screenPosition_ = {0.0f, 0.0f}; // 照準の画面の位置（真ん中 0、右と上が＋、端が ±1）
	bool wasMouseInGame_ = false;           // 前のフレームに、マウスがゲーム画面の中にいたか（外へ出た瞬間を知るため）
	Handle<Entity> aimTarget_;              // 照準が高さを合わせている相手
};
```

`project/Source/Scripts/Player/PlayerAim.cpp`
```cpp
#include "PlayerAim.h"

#include <algorithm>

#include <HTTEngine/Components/Physics/ColliderComponent.h>
#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Systems/Physics/CollisionSystem.h>

#include "PlayerShooter.h"
#include "Source/Scripts/Combat/AimTarget.h"

SCRIPT(PlayerAim, "Player");

namespace {
constexpr float kRayDistance = 500.0f;    // 照準の線を調べる長さ（m。カメラから床まで届けばよい）
constexpr float kMinRayDownward = 0.001f; // 線の下向きがこれより小さいと、平面と交わらない（水平・上向き）
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 初期化 =====
void PlayerAim::Start() {
	// マウスがゲーム画面の中なら、そこから始める（外なら画面の真ん中）
	wasMouseInGame_ = InputManager::IsMouseInGame();
	if (wasMouseInGame_) {
		screenPosition_ = InputManager::GetMousePositionInGame();
	}
}

// ===== 更新 =====
void PlayerAim::Update() {
	UpdateScreenPosition();
	UpdateAimPoint();
}


//=============================================================================
// 照準の画面の位置
//=============================================================================
void PlayerAim::UpdateScreenPosition() {
	// --- マウス：動いたときだけ（右スティックで動かした後、マウスを触らなければそのまま）---
	const bool isMouseInGame = InputManager::IsMouseInGame();
	const bool isMouseMoved = InputManager::GetMouseDeltaX() != 0 || InputManager::GetMouseDeltaY() != 0;
	if (isMouseMoved && isMouseInGame) {
		screenPosition_ = InputManager::GetMousePositionInGame(); // 画面の中：カーソルの位置
	} else if (isMouseMoved && wasMouseInGame_) {
		// 外へ出た瞬間：出た所（画面の端）で止める。外で動かしても、また中へ入るまで動かない
		const Vector2 mouse = InputManager::GetMousePositionInGame();
		screenPosition_ = {std::clamp(mouse.x, -1.0f, 1.0f), std::clamp(mouse.y, -1.0f, 1.0f)};
	}
	if (isMouseMoved) {
		wasMouseInGame_ = isMouseInGame;
	}

	// --- 右スティック：今の所から速さで動かす（スローの間も同じ速さで動かせるように、止めない時間で）---
	const Vector2 stick = {InputManager::GetRightStickX(), InputManager::GetRightStickY()}; // 遊び（デッドゾーン）は InputManager が引いた後
	if (LengthSq(stick) > 0.0f) {
		// ピクセルで動かした量を、画面の位置の量（端が ±1）に直す
		const Vector2 move = GameScreen::PixelToNdc(stick * (padCursorSpeed_ * Time::GetRealDeltaTime()));
		screenPosition_.x = std::clamp(screenPosition_.x + move.x, -1.0f, 1.0f);
		screenPosition_.y = std::clamp(screenPosition_.y + move.y, -1.0f, 1.0f);
	}
}


//=============================================================================
// 照準のワールドの点
//=============================================================================
void PlayerAim::UpdateAimPoint() {
	aimTarget_ = {};
	// --- 早期リターン ---
	const Camera* camera = CameraSystem::GetMainCamera();
	if (camera == nullptr || !aimPoint_) {
		return; // カメラが無い・Aim Point を入れ忘れている
	}

	// --- カメラから照準へ線を飛ばす（自分の体と、すり抜ける当たりは見ない）---
	const Ray ray = camera->ScreenPointToRay(screenPosition_);
	const Vector3 muzzle = GetMuzzlePosition();
	const Handle<Entity> self = gameObject.handle;
	const CollisionFilter filter = [self](Handle<Entity> entity) {
		if (EntityManager::IsRelated(entity, self)) {
			return false; // 自分とその親子
		}
		const ColliderComponent* collider = EntityManager::Get<ColliderComponent>(entity);
		return collider == nullptr || !collider->isTrigger;
	};

	Vector3 point = {0.0f, 0.0f, 0.0f};
	RaycastHit hit;
	if (CollisionSystem::Raycast(ray, kRayDistance, hit, filter)) {
		// --- 当たった：AimTarget なら狙う点（高さに上限）、ほかの物なら杖の先の高さ ---
		const Handle<Entity> owner = FindAimTargetOwner(hit.entity);
		Vector3 targetPoint = {0.0f, 0.0f, 0.0f};
		if (TryGetAimPoint(owner, targetPoint)) {
			aimTarget_ = owner;
			point = {targetPoint.x, (std::min)(targetPoint.y, muzzle.y + maxAimHeight_), targetPoint.z};
		} else {
			point = {hit.point.x, muzzle.y, hit.point.z};
		}
	} else {
		// --- 何にも当たらない：杖の先の高さの平面との交わり（交わらなければ、前の点のまま）---
		const Vector3 direction = Normalize(ray.direction);
		if (direction.y > -kMinRayDownward) {
			return;
		}
		const float distance = (muzzle.y - ray.origin.y) / direction.y;
		point = ray.origin + direction * distance;
	}
	aimPoint_.transform.translation = point; // Aim Point は親を持たない（Translation がそのままワールドの位置）
}


//=============================================================================
// 道具
//=============================================================================
// ===== 杖の先 =====
Vector3 PlayerAim::GetMuzzlePosition() const {
	if (const PlayerShooter* shooter = GetComponent<PlayerShooter>()) {
		return shooter->GetMuzzlePosition();
	}
	return GetWorldPosition(transform);
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerAim::Fields(ComponentUI& ui) {
	ui.Field("Aim Point###aimPoint", aimPoint_, Tip("照準のワールドの点を書く Entity（見えない空の Entity。弾はこれを追う）"));
	ui.Field("Max Aim Height###maxAimHeight", maxAimHeight_, AtLeast(0.0f).Tip("杖の先から、高さを合わせる上限（m。これより高い所にいる相手には届かない）"));
	ui.Field("Pad Cursor Speed###padCursorSpeed", padCursorSpeed_, AtLeast(0.0f).Tip("右スティックで照準を動かす速さ（ピクセル／秒。倒しきったとき）"));
}
```

### 解説：照準のワールドの点
- `Camera::ScreenPointToRay` で、カメラから照準の点の奥へ向かう線を作り、`CollisionSystem::Raycast` で一番近い Collider を探す。
- **カーソルをボスに重ねたら、ボスを狙う**：線がボスの Collider に当たる → 親へたどって AimTarget を探す → ボスの狙う点（Point Offset）へ撃つ。地面へ落とした点を使うと、斜め上のカメラではボスのずっと後ろの点になり、ボスの正面にいないと撃つ向きがずれる（視差）。線をまず物に当てるのは、これを防ぐため。
- **高さの上限**：狙う点の高さは `杖の先 ＋ Max Aim Height` で止める。ボスが飛びかかりで高く跳んでいると、狙う点がそれより上になり、弾は下を通って当たらない。
- 床・壁を指したときは、その点の真上の杖の先の高さへ水平に撃つ（床に向かって撃ち下ろさない）。
- 何にも当たらない（Collider の無い所）ときは、杖の先の高さの水平な面と線の交わる所。線が水平・上向きなら交わらないので、前の点のまま。
- 線を飛ばすのは Script の Update なので、カメラはまだこのフレームに動く前（1フレーム前の絵）。弾は毎フレーム追い直すので、ずれは見えない。

---

## パート G：AimReticle（新しいフォルダ `UI`・新しいファイル）

`project/Source/Scripts/UI/AimReticle.h`
```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 照準の UI（PlayerAim の画面の点に置く・OS のカーソルの代わり）
//=============================================================================

/// <summary>
/// 照準の UI を、PlayerAim の画面の点に置く
/// <para>画面に重ねる UI（Vector Shape など。Anchor は Center）の Entity に付ける。置くのは LateUpdate（PlayerAim の Update の後）</para>
/// <para>有効な間は、ゲーム画面の上で OS のカーソルを隠す（この照準がカーソルの代わり）。無効になったら出す</para>
/// <para>照準の見た目（相手に重なったら変える・反撃で縮む など）は、後でここに足す</para>
/// </summary>
class AimReticle : public Script {
public:
	void OnEnable() override;
	void OnDisable() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== Inspector で変える値 =====
	GameObject player_; // 照準を持つプレイヤー（PlayerAim を付けた Entity）
};
```

`project/Source/Scripts/UI/AimReticle.cpp`
```cpp
#include "AimReticle.h"

#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Input/InputManager.h>

#include "Source/Scripts/Player/PlayerAim.h"

SCRIPT(AimReticle, "UI");


//=============================================================================
// 有効・無効
//=============================================================================
// ===== 有効になった：OS のカーソルを隠す（ゲーム画面の上だけ。外・一時停止中はエンジンが出す）=====
void AimReticle::OnEnable() { InputManager::SetCursorVisible(false); }

// ===== 無効になった・消える：OS のカーソルを出す =====
void AimReticle::OnDisable() { InputManager::SetCursorVisible(true); }


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム（Script の Update の後）=====
void AimReticle::LateUpdate() {
	// --- 早期リターン ---
	if (!player_) {
		return; // Player を入れ忘れている
	}
	const PlayerAim* aim = player_.GetComponent<PlayerAim>();
	if (aim == nullptr) {
		return;
	}

	// --- 画面の位置（真ん中 0・端 ±1）を、UI のピクセル（真ん中が 0、上が＋）に直して置く ---
	const Vector2 pixel = GameScreen::NdcToPixel(aim->GetScreenPosition());
	transform.translation.x = pixel.x;
	transform.translation.y = pixel.y;
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void AimReticle::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("照準を持つプレイヤー（PlayerAim を付けた Entity）"));
}
```
- 照準は画面の点が先に決まる（マウス）ので、UI World Follow（ワールドの点 → 画面）は使わない。UI World Follow は、ダメージの数字で使う。
- カーソルを隠すのを `Start` でなく `OnEnable`・`OnDisable` にしているのは、照準の UI を消したとき（会話・ポーズの画面などで照準を出さないとき）に、矢印が戻るように。「照準が見えている間だけ、照準がカーソルの代わり」を、照準の UI 自身が持つ。シーンを変えるとエンジンが出すに戻すので、次のシーンへ持ち越さない。

---

## パート H：Visual Studio に足す

ソリューションエクスプローラーで、`Source/Scripts` の下のフォルダを右クリック → **追加 → 既存の項目** で、次の 14 ファイルを足す（入れ忘れるとリンクエラー）。`UI` フォルダは新しく作る。

| フォルダ | ファイル |
|---|---|
| Combat | AimTarget.h・AimTarget.cpp・BulletBlocker.h・BulletBlocker.cpp・Projectile.h・Projectile.cpp・HomingArc.h・HomingArc.cpp |
| Player | PlayerAim.h・PlayerAim.cpp・PlayerShooter.h・PlayerShooter.cpp |
| UI | AimReticle.h・AimReticle.cpp |

---

## パート I：エディタ

### I-1. 弾の Prefab（`resources/prefabs/PlayerBullet.prefab`）
1. 空の Entity を作り、名前を `PlayerBullet`、レイヤーを `Player` にする。
2. **Hitbox** を付ける。
   | 項目 | 値 |
   |---|---|
   | Shape | Sphere・Radius 0.2 |
   | Targets | Enemy だけ |
   | Phase | Active（出たときから当たる。高い所では Projectile が切る） |
   | Max Targets | 1（1体に当たったら Is Spent → Projectile が消す） |
   | Just Enabled | オフ（弾はジャスト判定に使わない） |
3. **Damage Source** を付ける。Damage 2（ボスの HP 100 を 0.15 秒ごとに撃ち続けて約 7.5 秒）、Hit Stop 0・Shake 0（連射で毎回止まると重いので）。Falloff は空のまま。
4. 子の Entity `Look` を作り、**Primitive Renderer**（Sphere・好きな色）、Scale 0.3。
   - 当たる形（親の Hitbox）と見た目（子）を分けている。親の Scale を変えると Hitbox の半径にも掛かるので、親は 1 のまま。
5. 親の `PlayerBullet` に **Trail** を付ける（光の尾。弾が消えても、尾は寿命で消えきるまで残る）。
   | 項目 | 値 |
   |---|---|
   | Emitting | オン（動いたら自動で点を足す） |
   | Fade Out After Owner | オン（弾が消えた後も、尾を消えきるまで描く） |
   | Min Vertex Distance | 0.1 |
   | Life Time | 0.6（尾の長さ。弾は約 24 m/s なので、約 14 m の尾） |
   | Width・End Width Rate | 0.15・0（先へ行くほど細くなる） |
   | Alignment | View |
   | Color・Intensity | (0.7, 0.95, 1.0, 1.0)・3（ブルームで光る） |
   | Blend | Add（重なるほど明るい） |
6. `PlayerBullet` を Prefab として保存し、シーンからは消す。
7. **Projectile・HomingArc は付けない**（撃つ側が付ける）。

### I-2. 照準のワールドの点（`Aim Point`）
- 空の Entity を一番上（親なし）に作り、名前を `Aim Point` にする。何も付けない（PlayerAim が毎フレーム位置を書く。弾はこれを追う）。

### I-3. 照準の UI（`Aim Reticle`）
- 画面に重ねる UI の Entity を作り、名前を `Aim Reticle` にする。
  | Component | 値 |
  |---|---|
  | Vector Shape | Shape Ring・Size 48×48・Ring Thickness 4・Anchor **Center**・Order 100（ほかの UI より手前） |
  | AimReticle | Player ＝ `Player` |

### I-4. プレイヤー
| Script | 値 |
|---|---|
| PlayerAim | Aim Point ＝ `Aim Point`、Max Aim Height 1.0、Pad Cursor Speed 1200 |
| PlayerShooter | Bullet Prefab ＝ `PlayerBullet.prefab`、ほかは初めの値（Bullet Speed 24・Max Flight Time 1.2・Spread 40〜150・Spread Jitter 8・Bulge Rate 0.6・Bulge 3〜10・Bullet Life Time 3） |

### I-5. ボス
- `Boss`（Collider・Health の付いた一番上）に **AimTarget** を付ける。Point Offset (0, 2.5, 0)（胸のあたり）。

### I-6. 弾を止める物
- 次の 8 つの Entity（どれも Collider を持つ物）に **BulletBlocker**（Enabled オン）を付ける。
  | Entity | |
  |---|---|
  | `Ground` | 外の床 |
  | `Boss Plateau` | ボスの台地 |
  | `Boss Slope` | 台地へ上がる坂 |
  | `Boss Wall N`・`Boss Wall S`・`Boss Wall E`・`Boss Wall W (+Z)`・`Boss Wall W (-Z)` | 闘技場の壁 |
- `Player`・`Boss` の体（Character Controller・Collider）には**付けない**（付けると、弾が Hurtbox に当たる前に体で消える）。
- これから置く壁・床にも付ける（付け忘れると、弾がすり抜けて見える）。

---

## パート J：確かめ

作業用コピー（自分専用の subst）で、3構成（Debug・Development・Release）のビルドが通ることと（警告・エラーの行なし）、Release で次を確かめた。試しのときだけ、照準の点を決めた所に固定して撃ちっぱなしにし、ボスの動きと攻撃を止め、カメラを離した（`// TEST` とシーンの試しの変更は外してある）。軌道は Trail の無い版（エンジン f6038eb のとき、試しに Trail を付けて）で確かめ、エンジン 095a419 に上げた後に、Trail・変換・カーソルを確かめ直した。

| 確かめたこと | 結果 |
|---|---|
| 弾が横・上・後ろへ大きく出て、回り込んでボスへ集まる | 見えた（画面を撮った。後ろへ出た弾がプレイヤーの手前を回ってボスへ入る） |
| 撃つたびに出る側が偏らない | 見えた（どの瞬間も左右・手前・奥に散っている） |
| 止まった照準で、弧の上の速さが一定 | 24 m/s から 1.3 倍を超えたフレームは 0。距離約 14 m で、着くまで 0.67〜0.82 秒 |
| 照準を動かしたとき | 左右に振れ幅 7 m で振ると、着く前の弾が最大 33 m/s（1.38 倍）。着くまで最長 1.0 秒（Max Flight Time 1.2 秒より前） |
| ボスに当たる | 高さの上限（杖の先＋1.0）の点を狙うと、当てきり（Is Spent）で消えた弾が 22 発 |
| 高い所では当たらない | 上限（4.805）を越えると Hitbox を切り、降りて来て下に入ると開いた（ログ） |
| 壁で消える | 壁の向こうを狙うと、全部の弾が `Boss Wall S` で消えた（高さ 3.9〜6.8 の所） |
| 床で消える | 床の下の点を追わせると、全部の弾が `Boss Plateau` の上の面（高さ 3.0）で消えた |
| 光の尾が残る | ボスに当たって弾が消えた後も、尾がボスの所まで残り、寿命で消えていった（画面を撮った） |
| 照準の UI の位置（`GameScreen::NdcToPixel`） | 前と同じ所に出た（画面の真ん中） |
| カーソルを隠す頼み | AimReticle が有効になった後、`InputManager::IsCursorVisible()` が false（ログ） |

**確かめていないこと**（本物のマウス・パッドを動かしていないため）
- マウスを動かして照準が付いて来る・画面の外へ出たら端で止まる
- 右スティックで照準が動く（`GameScreen::PixelToNdc` に変えた所）
- ゲーム画面の上で本当に矢印が消える・外へ出たら出る（画面撮りには OS のカーソルが写らない）
- RT・右クリックで撃つ（試しは撃ちっぱなし）
- 回避ジャンプ・のけぞりの間に撃たない（`CanShoot` で止める形。ログでは撃った時を出していない）
- 飛びかかりで跳んでいるボスに当たらないこと（ボスを止めて試したので、跳んでいるボスでは見ていない。高さで切ることはログで見た）

### 調整のめやす
- **Max Aim Height**（PlayerAim）：照準の高さの上限と、弾の当たる高さの上限の両方になる。ボスの Front の Hurtbox は足元から 0.71 m まで下がっているので、上限を高くすると、跳んでいる間もかすって当たる。
- **Bullet Speed・Max Flight Time**：速さを上げると早く着く。照準を振り回したときに遅く着く上限が Max Flight Time。
- **Min/Max Spread Angle**：上限を 90 より大きくするほど、後ろへ回り込む弾が増える。下限を上げると、まっすぐ寄りの弾が減る。
- **Bulge Rate・Min/Max Bulge**：大きいほど大きく回る。見下ろしのカメラで画面の外へ出るなら Max Bulge を下げる。

---

## 後で（今回はしない）
- 回避を LT か RB へ（遊んでから）
- ジャスト反撃：RT のタイミング合わせ → `PlayerShooter::Fire(ボスの狙う点, 判定の倍率)`
- ボスが倒れたら AimTarget の Enabled をオフにする（今は倒れた後も照準が合い、弾は当たるが HP は減らない）
- 当たったときの見た目・ダメージの数字（UI World Follow を使う）・必殺ゲージ（OnHitDealt を受ける）
- 照準の見た目（ボスに重なったら変える）
