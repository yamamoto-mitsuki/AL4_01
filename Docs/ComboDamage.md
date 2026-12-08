# コンボで与ダメージが上がる（このゲームだけの要素）（写経用・2026-12-08）

> **2026-12-08：このページの中身は、ユーザーに頼まれてソースへ直接入れた**（写経はしなくてよい。読む用の説明として残す）。
> パート E〜G は、エディタの代わりに JSON で入れた（Player.prefab に PlayerCombo、HUD.prefab に Combo とその子、GameScene・Tutorial の HUD の上書きで ComboView の Player を指す）。

参考：
- このゲームのオリジナル（外の参考は無し）
- エンジン：`HTTEngine/project/HTTEngine/ECS/Script.h`（`OnHitDealt`：撃った本人＝Instigator にも来る・`OnHitTaken`）・`Combat/HitInfo.h`（`result`・`receiver`）・`Components/UI/TextComponent.h`・`Components/UI/VectorShapeComponent.h`（Gauge の `gaugeAmount`）
- 前の段階：[HealthBar.md](HealthBar.md)（HUD.prefab・子の UI を名前で探す形）・[JustCounter.md](JustCounter.md)（`PlayerShooter::Fire` の `damageScale`）

---

## 0. 決めたこと

| 何 | 決めたこと | なぜ |
|---|---|---|
| 数え方 | プレイヤーの弾が **ボスに当たるたびに 1 つ**（普通の弾もジャスト反撃の弾も） | 「当て続ける」をそのまま数える。反撃は 8 発で一気に伸びるので、ジャストのご褒美にもなる |
| 上がり方 | **10 ヒットごとに段階 +1、段階 1 つで倍率 +0.1**、段階 10（＝100 ヒット・**2 倍**）で止まる | 0.15 秒ごとに撃つので、ずっと当てて約 15 秒で最大。数字（×1.1, ×1.2…）が段で変わる方が、上がったのが分かる |
| 切れる | **2 秒当てない**か、**攻撃を受けたら**切れて 0 に戻る | 避けるだけ・逃げるだけだと切れる＝攻め続ける理由になる。被弾で切れるので、避けながら撃つうまさが出る |
| 倍率を掛ける所 | **撃った時**に `PlayerShooter::Fire` で弾の Damage Scale へ掛ける | もう `Projectile::damageScale` の仕組みがある。ジャスト反撃の倍率とも掛け算になる（Just ×3 × コンボ ×2 ＝ ×6） |
| 時間 | 切れるまでの時間は **ゲームの時間**（ヒットストップ・ポーズで止まり、反撃のスローでは遅く減る） | 反撃の演出の間に切れない |
| 見た目 | 画面の **右** に「12 HITS」「DAMAGE x1.2」と、切れるまでの細いゲージ。**2 ヒットから**出す。数が増えると文字が弾み、段階が上がるほど白 → 金に | 照準の邪魔をしない所。倍率が見えないと、オリジナル要素だと気づかれない |

責務（どこに何を書くか）：

| 誰 | 何をする | 何をしない |
|---|---|---|
| `PlayerCombo`（新・Player） | 当たりを数える・切る・段階と倍率を出す | 弾を撃つ・UI |
| `PlayerShooter`（変） | 撃つ時に `PlayerCombo` の倍率を掛ける | 数える |
| `ComboView`（新・UI） | `PlayerCombo` を読んで子の文字・ゲージを書き換える | 数える・倍率を決める |

**エンジンは変えない。**

### 気をつけたこと

- **`OnHitDealt` はプレイヤーにも来る**：弾の Hitbox の Instigator にプレイヤーを書いている（`Projectile` の最初のフレーム）ので、当たりの知らせは「撃った本人」のプレイヤーの Script にも届く。だから弾の側には何も足さなくてよい。
- **`result == Hit` だけ数える**：無敵などで断られた（Ignored）・防がれた（Guarded）当たりは数えない。
- **飛んでいる弾は撃った時の倍率のまま**：当たった時に掛けるには、受ける側（ボス）の `OnBeforeHitTaken` に書く必要があり、ボスがプレイヤーの事情を知ることになる。撃った時なら PlayerShooter の中で閉じる。差は最大でも数発分の 0.1 なので気にならない。
- **`PlayerCombo` が無いプレイヤーでも動く**：倍率は 1 になる（Tutorial など付け忘れても壊れない）。

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Source/Scripts/Player/PlayerCombo.h / .cpp` | 新 | コンボを数える |
| B | `Source/Scripts/Player/PlayerShooter.cpp` | 変 | 撃つ時に倍率を掛ける（2 か所） |
| C | `Source/Scripts/UI/ComboView.h / .cpp` | 新 | コンボの UI |
| D | VS のプロジェクト | — | A・C のファイルを入れてビルド |
| E | `resources/prefabs/Player.prefab`（エディタで） | 変 | Player に PlayerCombo を付ける |
| F | `resources/prefabs/HUD.prefab`（エディタで） | 変 | Combo の UI を組み立てる |
| G | GameScene・Tutorial（エディタで） | 変 | ComboView の Player を指す |

**写す順番**：A → B → C → D（ビルド）→ E → F → G。

作業用コピーで Debug・Development・Release のコンパイルは通した（警告なし）。**ゲームを動かしての確かめはまだ**。

---

## パート A：`Source/Scripts/Player/PlayerCombo.h / .cpp`（新しいファイル）

### しくみ

```
弾がボスに当たる ─(次のフレームの頭)→ PlayerCombo::OnHitDealt   count_ +1・keepTimer_ = Keep Seconds
毎フレーム                           → PlayerCombo::Update        keepTimer_ を減らし、0 以下で切る
攻撃を受けた                         → PlayerCombo::OnHitTaken    切る
PlayerShooter::Fire                  → GetDamageScale()           1 ＋ min(count_ / Hits Per Level, Max Level) × Scale Per Level
```

### `PlayerCombo.h`

```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// コンボ（攻撃を当て続けるほど、与えるダメージが上がる）
//=============================================================================
// プレイヤーの弾（普通の弾・ジャスト反撃の弾）が当たるたびに 1 つ数え、Hits Per Level ごとに段階を 1 つ上げる
// 段階 1 つで、ダメージの倍率が Scale Per Level だけ上がる（Max Level で止まる）
// Keep Seconds のあいだ当てないと切れる。攻撃を受けても切れる
// 倍率は PlayerShooter::Fire が、撃った時に弾の Damage Scale へ掛ける（飛んでいる弾は撃った時の倍率のまま）


/// <summary>
/// コンボ
/// </summary>
class PlayerCombo : public Script {
public:
	void Update() override;
	void OnHitDealt(const HitInfo& hit) override; // 自分の弾が当たった（撃った本人として来る）
	void OnHitTaken(const HitInfo& hit) override; // 攻撃を受けた
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター（PlayerShooter・ComboView が読む）=====
	int GetCount() const { return count_; }          // 今のコンボの数
	int GetBestCount() const { return bestCount_; }  // 一番続いたコンボの数（シーンの始めから。後で結果の画面に出す）
	int GetLevel() const;                            // 今の段階（0 で倍率なし。Max Level まで）
	int GetMaxLevel() const { return maxLevel_; }    // 段階の上限
	float GetDamageScale() const;                    // 今のダメージの倍率（1 ＋ 段階 × Scale Per Level）
	float GetKeepRatio() const;                      // 切れるまでの残りの割合（1：当てた瞬間・0：切れた）

private:
	void ResetCombo(); // コンボを切る

	// ===== Inspector で変える値 =====
	int hitsPerLevel_ = 10;       // この数当てるごとに段階が 1 つ上がる
	float scalePerLevel_ = 0.1f;  // 段階 1 つで上がるダメージの倍率（0.1 で 10% ずつ）
	int maxLevel_ = 10;           // 段階の上限（10 段・0.1 ずつなら 2 倍で止まる）
	float keepSeconds_ = 2.0f;    // 最後に当ててからこの秒のうちに当てないと切れる（ゲームの時間。スロー・ヒットストップ・ポーズの間は減りが遅い・止まる）
	bool resetOnDamaged_ = true;  // true：攻撃を受けたら切れる

	// ===== 実行中だけの値 =====
	int count_ = 0;          // 今のコンボの数
	int bestCount_ = 0;      // 一番続いたコンボの数
	float keepTimer_ = 0.0f; // 切れるまでの残りの秒
};
```

### `PlayerCombo.cpp`

```cpp
#include "PlayerCombo.h"

#include <algorithm>

#include <HTTEngine/Combat/HitInfo.h>

SCRIPT(PlayerCombo, "Player");


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム：切れるまでの時間を減らす =====
void PlayerCombo::Update() {
	// --- 早期リターン ---
	if (count_ <= 0) {
		return; // コンボしていない
	}

	// --- 切れるまでの時間 ---
	keepTimer_ -= Time::GetDeltaTime(); // ヒットストップ・ポーズ中は 0 なので減らない
	if (keepTimer_ <= 0.0f) {
		ResetCombo();
	}
}


//=============================================================================
// 当たり
//=============================================================================
// ===== 自分の弾が当たった：1 つ数える =====
// OnHitDealt は Hitbox の Entity（弾）と、撃った本人（Instigator ＝ プレイヤー）に来る。これはプレイヤーに来た分
void PlayerCombo::OnHitDealt(const HitInfo& hit) {
	// --- 早期リターン ---
	if (hit.result != HitResult::Hit) {
		return; // 防がれた・断られた（無敵など）は数えない
	}
	if (hit.receiver == gameObject.handle) {
		return; // 自分に当たった（念のため）
	}

	// --- 数える ---
	++count_;
	bestCount_ = (std::max)(bestCount_, count_);
	keepTimer_ = keepSeconds_; // 当てるたびに、切れるまでの時間を戻す
}

// ===== 攻撃を受けた：切る =====
void PlayerCombo::OnHitTaken(const HitInfo& hit) {
	if (resetOnDamaged_ && hit.result == HitResult::Hit) {
		ResetCombo();
	}
}


//=============================================================================
// ゲッター
//=============================================================================
// ===== 今の段階 =====
int PlayerCombo::GetLevel() const {
	// --- 早期リターン ---
	if (hitsPerLevel_ <= 0) {
		return 0; // 段階が上がらない設定（0 で割らない）
	}
	return std::clamp(count_ / hitsPerLevel_, 0, (std::max)(maxLevel_, 0));
}

// ===== 今のダメージの倍率 =====
float PlayerCombo::GetDamageScale() const { return 1.0f + static_cast<float>(GetLevel()) * scalePerLevel_; }

// ===== 切れるまでの残りの割合 =====
float PlayerCombo::GetKeepRatio() const {
	// --- 早期リターン ---
	if (count_ <= 0 || keepSeconds_ <= 0.0f) {
		return 0.0f;
	}
	return std::clamp(keepTimer_ / keepSeconds_, 0.0f, 1.0f);
}


//=============================================================================
// 道具
//=============================================================================
// ===== コンボを切る =====
void PlayerCombo::ResetCombo() {
	count_ = 0;
	keepTimer_ = 0.0f;
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerCombo::Fields(ComponentUI& ui) {
	ui.Field("Hits Per Level###hitsPerLevel", hitsPerLevel_, AtLeast(1.0f).Tip("この数当てるごとに段階が 1 つ上がる"));
	ui.Field("Scale Per Level###scalePerLevel", scalePerLevel_, AtLeast(0.0f).Tip("段階 1 つで上がるダメージの倍率（0.1 で 10% ずつ）"));
	ui.Field("Max Level###maxLevel", maxLevel_, AtLeast(0.0f).Tip("段階の上限（倍率の上限 ＝ 1 ＋ Max Level × Scale Per Level）"));
	ui.Field("Keep Seconds###keepSeconds", keepSeconds_, AtLeast(0.0f).Tip("最後に当ててからこの秒のうちに当てないと切れる（ゲームの時間）"));
	ui.Field("Reset On Damaged###resetOnDamaged", resetOnDamaged_, Tip("true：攻撃を受けたら切れる"));
}
```

### Inspector の値（PlayerCombo）

| 欄 | 既定 | 意味 |
|---|---|---|
| Hits Per Level | 10 | この数当てるごとに段階が 1 つ上がる |
| Scale Per Level | 0.1 | 段階 1 つで上がるダメージの倍率（0.1 で 10% ずつ） |
| Max Level | 10 | 段階の上限（倍率の上限 ＝ 1 ＋ Max Level × Scale Per Level ＝ 2.0） |
| Keep Seconds | 2.0 | 最後に当ててからこの秒のうちに当てないと切れる |
| Reset On Damaged | true | 攻撃を受けたら切れる |

---

## パート B：`Source/Scripts/Player/PlayerShooter.cpp`（2 か所）

### B-1. include（`#include "PlayerAim.h"` の下）

前：

```cpp
#include "PlayerAim.h"
#include "PlayerController.h"
```

後：

```cpp
#include "PlayerAim.h"
#include "PlayerCombo.h"
#include "PlayerController.h"
```

### B-2. `Fire` の「弾に共通の部分」

前：

```cpp
	projectile.instigator = EntityManager::RefOf(gameObject.handle);
	projectile.damageScale = damageScale;
	projectile.lifeTime = bulletLifeTime_;
```

後：

```cpp
	projectile.instigator = EntityManager::RefOf(gameObject.handle);
	// 倍率 ＝ 呼んだ側の倍率（ジャスト反撃など） × コンボの倍率（PlayerCombo が無ければ 1）
	const PlayerCombo* combo = GetComponent<PlayerCombo>();
	projectile.damageScale = damageScale * ((combo != nullptr) ? combo->GetDamageScale() : 1.0f);
	projectile.lifeTime = bulletLifeTime_;
```

ジャスト反撃（`JustCounter` → `shooter->Fire(..., reward.damageScale)`）も同じ `Fire` を通るので、何もしなくてもコンボの倍率が掛かる。

---

## パート C：`Source/Scripts/UI/ComboView.h / .cpp`（新しいファイル）

### しくみ

- `LateUpdate`（PlayerCombo が数えた後）で毎フレーム読むだけ。数が Min Show Count より少なければ、子を全部消す。
- **弾む動き**：数が前のフレームより増えたら `popTimer_ = Pop Seconds`。Count Text の Transform の Scale を「ふつうの大きさ × lerp(1, Pop Scale, 残りの割合)」にする。ふつうの大きさは Start で Inspector の値を覚える。
  - 止めない時間（`GetRealDeltaTime`）で戻すので、反撃のスローの間も同じ速さで弾む。
- **色**：段階 ÷ Max Level で Low Color → High Color を混ぜ、数と倍率の両方の文字に塗る。
- `std::format("{} HITS", n)` の結果は `std::string`。`TextComponent::text`（FixedString）は `std::string_view` から入れられるので、そのまま代入できる。

### `ComboView.h`

```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector4.h>

//=============================================================================
// コンボの UI（数・ダメージの倍率・切れるまでのゲージ）
//=============================================================================
// PlayerCombo を読んで、子の UI を出す・消す・書き換えるだけ（数える・倍率を決めるのは PlayerCombo）
// 一番上の Entity に付け、子に次の名前の UI を置く：
//   Count Text（Text。「12 HITS」）・Scale Text（Text。「DAMAGE x1.2」）・Keep Gauge（Vector Shape の Linear。切れるまでの残り）

// 前方宣言
class PlayerCombo;


/// <summary>
/// コンボの UI
/// </summary>
class ComboView : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	void UpdateCount(const PlayerCombo& combo, float deltaTime); // 数の文字と、増えた時に弾む動き
	void UpdateScale(const PlayerCombo& combo);                  // 倍率の文字と色
	void SetVisible(bool isVisible);                             // 子の UI をまとめて出す・消す

	// ===== Inspector で変える値 =====
	GameObject player_;                              // PlayerCombo を付けたプレイヤー
	int minShowCount_ = 2;                           // コンボの数がこれ以上の時だけ出す（1 発目から出すとうるさい）
	float popScale_ = 1.35f;                         // 数が増えた瞬間の文字の大きさの倍率
	float popSeconds_ = 0.12f;                       // 弾んだ大きさから元に戻るまでの秒（止めない時間）
	Vector4 lowColor_ = {1.0f, 1.0f, 1.0f, 1.0f};    // 倍率が上がっていない時の色
	Vector4 highColor_ = {1.0f, 0.75f, 0.2f, 1.0f};  // 倍率が上限の時の色（間は段階で混ぜる）

	// ===== 実行中だけの値 =====
	GameObject countText_;          // 数の文字
	GameObject scaleText_;          // 倍率の文字
	GameObject keepGauge_;          // 切れるまでのゲージ
	Vector3 countBaseScale_ = {};   // 数の文字のふつうの大きさ（Start で Transform の Scale を覚える）
	int shownCount_ = 0;            // 前のフレームに出した数（増えたかを見る）
	float popTimer_ = 0.0f;         // 弾む動きの残りの秒
};
```

### `ComboView.cpp`

```cpp
#include "ComboView.h"

#include <algorithm>
#include <cmath>
#include <format>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>

#include "Source/Scripts/Player/PlayerCombo.h"

SCRIPT(ComboView, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kCountTextName = "Count Text"; // 数
constexpr const char* kScaleTextName = "Scale Text"; // 倍率
constexpr const char* kKeepGaugeName = "Keep Gauge"; // 切れるまでのゲージ

// ===== 文字を出す・消す =====
void SetTextVisible(const GameObject& object, bool isVisible) {
	if (TextComponent* text = object.GetComponent<TextComponent>()) {
		text->enabled = isVisible;
	}
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を名前で探し、消しておく =====
void ComboView::Start() {
	countText_ = gameObject.FindChild(kCountTextName);
	scaleText_ = gameObject.FindChild(kScaleTextName);
	keepGauge_ = gameObject.FindChild(kKeepGaugeName);
	if (!countText_ || !scaleText_ || !keepGauge_) {
		LogManager::Warning("ComboView：子の UI（Count Text・Scale Text・Keep Gauge）のどれかが見つかりません");
	}
	if (countText_) {
		countBaseScale_ = countText_.transform.scale; // Inspector で決めた大きさを、ふつうの大きさにする
	}
	SetVisible(false);
}

// ===== 毎フレーム（PlayerCombo が数えた後）=====
void ComboView::LateUpdate() {
	const PlayerCombo* combo = player_ ? player_.GetComponent<PlayerCombo>() : nullptr;
	const bool isVisible = (combo != nullptr) && (combo->GetCount() >= minShowCount_);
	SetVisible(isVisible);
	// --- 早期リターン ---
	if (!isVisible) {
		shownCount_ = 0;
		popTimer_ = 0.0f;
		return;
	}

	UpdateCount(*combo, Time::GetRealDeltaTime()); // スロー・ヒットストップでも同じ速さで弾む
	UpdateScale(*combo);
	if (VectorShapeComponent* shape = keepGauge_ ? keepGauge_.GetComponent<VectorShapeComponent>() : nullptr) {
		shape->gaugeAmount = combo->GetKeepRatio();
	}
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== 数の文字 =====
void ComboView::UpdateCount(const PlayerCombo& combo, float deltaTime) {
	// --- 増えたら弾む ---
	if (combo.GetCount() > shownCount_) {
		popTimer_ = popSeconds_;
	}
	shownCount_ = combo.GetCount();
	popTimer_ = (std::max)(0.0f, popTimer_ - deltaTime);

	// --- 早期リターン ---
	if (!countText_) {
		return;
	}

	// --- 文字 ---
	if (TextComponent* text = countText_.GetComponent<TextComponent>()) {
		text->text = std::format("{} HITS", shownCount_);
	}

	// --- 大きさ（増えた瞬間に Pop Scale、Pop Seconds で元に戻る）---
	const float t = (popSeconds_ > 0.0f) ? (popTimer_ / popSeconds_) : 0.0f; // 1：増えた瞬間・0：戻った
	countText_.transform.scale = countBaseScale_ * std::lerp(1.0f, popScale_, t);
}

// ===== 倍率の文字と色 =====
void ComboView::UpdateScale(const PlayerCombo& combo) {
	// --- 段階で色を混ぜる（上限で High Color）---
	const float levelRatio = (combo.GetMaxLevel() > 0) ? static_cast<float>(combo.GetLevel()) / static_cast<float>(combo.GetMaxLevel()) : 0.0f;
	const Vector4 color = Lerp(lowColor_, highColor_, levelRatio);

	if (TextComponent* text = scaleText_ ? scaleText_.GetComponent<TextComponent>() : nullptr) {
		text->text = std::format("DAMAGE x{:.1f}", combo.GetDamageScale());
		text->color = color;
	}
	if (TextComponent* text = countText_ ? countText_.GetComponent<TextComponent>() : nullptr) {
		text->color = color;
	}
}

// ===== 子の UI をまとめて出す・消す =====
void ComboView::SetVisible(bool isVisible) {
	SetTextVisible(countText_, isVisible);
	SetTextVisible(scaleText_, isVisible);
	if (VectorShapeComponent* shape = keepGauge_ ? keepGauge_.GetComponent<VectorShapeComponent>() : nullptr) {
		shape->enabled = isVisible;
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void ComboView::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("PlayerCombo を付けたプレイヤー"));
	ui.Field("Min Show Count###minShowCount", minShowCount_, AtLeast(0.0f).Tip("コンボの数がこれ以上の時だけ出す"));
	ui.Field("Pop Scale###popScale", popScale_, AtLeast(0.0f).Tip("数が増えた瞬間の文字の大きさの倍率（1 で弾まない）"));
	ui.Field("Pop Seconds###popSeconds", popSeconds_, AtLeast(0.0f).Tip("弾んだ大きさから元に戻るまでの秒（止めない時間）"));
	ui.Field("Low Color###lowColor", lowColor_, Tip("倍率が上がっていない時の文字の色"));
	ui.Field("High Color###highColor", highColor_, Tip("倍率が上限の時の文字の色（間は段階で混ぜる）"));
}
```

### Inspector の値（ComboView）

| 欄 | 既定 | 意味 |
|---|---|---|
| Player | — | PlayerCombo を付けたプレイヤー（シーンごとに指す） |
| Min Show Count | 2 | コンボの数がこれ以上の時だけ出す |
| Pop Scale | 1.35 | 数が増えた瞬間の文字の大きさの倍率（1 で弾まない） |
| Pop Seconds | 0.12 | 弾んだ大きさから元に戻るまでの秒 |
| Low Color | 白 | 倍率が上がっていない時の文字の色 |
| High Color | 金 (1, 0.75, 0.2) | 倍率が上限の時の文字の色 |

---

## パート D：VS のプロジェクト

1. ソリューション エクスプローラーの `Source/Scripts/Player` を右クリック →「追加」→「既存の項目」→ `PlayerCombo.h`・`PlayerCombo.cpp`
2. `Source/Scripts/UI` に同じく `ComboView.h`・`ComboView.cpp`
3. ビルド（入れ忘れると `SCRIPT` が登録されず、Inspector の Add Component に出ない・リンクエラー）

---

## パート E：Player に PlayerCombo を付ける（エディタで）

1. `resources/prefabs/Player.prefab` を開く（シーンの Player からでもよいが、Prefab に付けると GameScene・Tutorial 両方に入る）
2. 一番上の Player に **Add Component → Player → PlayerCombo**（値は既定のまま）
3. 保存

---

## パート F：HUD.prefab に Combo の UI を組み立てる（エディタで）

`resources/prefabs/HUD.prefab` を開き、一番上の **HUD の子** に次を作る（位置は親からのずれ。HUD の Alpha Group がそのまま効くので、登場の演出の間は一緒に消える）。

| 名前 | 親 | Transform の Translation | 部品 |
|---|---|---|---|
| Combo | HUD | (-60, 60, 0) | **ComboView** |
| Count Text | Combo | (0, 30, 0) | Text |
| Scale Text | Combo | (0, -14, 0) | Text |
| Keep Gauge | Combo | (0, -40, 0) | Vector Shape |

Count Text（Text）：

| 欄 | 値 |
|---|---|
| Text | `0 HITS`（実行中は ComboView が書く） |
| Font | `resources/fonts/DelaGothicOne-Regular.ttf` |
| Font Size | 56 |
| Align | Right |
| Anchor | Right |
| Pivot | (1, 0.5) |
| Order | 150 |
| Outline Width / Color | 4 / 黒 |

Scale Text（Text）：Count Text と同じで、**Text `DAMAGE x1.0`・Font Size 26・Outline Width 3**。

Keep Gauge（Vector Shape）：

| 欄 | 値 |
|---|---|
| Shape | RoundedRectangle |
| Size | (200, 8) |
| Anchor | Right |
| Pivot | (1, 0.5) |
| Order | 150 |
| Corner Radius | (3, 3, 3, 3) |
| Style | Fill |
| Color | (1, 0.85, 0.3, 1) |
| Gauge | Linear |
| Gauge Amount | 1 |
| Gauge Direction | LeftToRight |

保存する。Combo の ComboView の **Player は Prefab では空のまま**（シーンの物は Prefab から指せないので、G でシーンごとに指す）。

---

## パート G：シーンで Player を指す（エディタで）

1. `GameScene` を開き、HUD の子の **Combo** を選んで、ComboView の **Player** に、シーンの **Player** をドラッグ
2. 保存
3. `Tutorial` でも同じことをする

### 確かめる

- 撃ってボスに当て続けると、右に「2 HITS」から出て、当たるたびに数が弾む
- 10 ヒットで「DAMAGE x1.1」、20 で x1.2 … 100 で x2.0 で止まる。段階が上がるほど文字が金色に寄る
- 撃つのをやめると、ゲージが 2 秒で縮み、0 になったら消える
- ボスの攻撃を受けると、すぐ消える
- ボスの体力のバーの減り方が、コンボが高いほど速い（Inspector で Scale Per Level を 1 にすると差がはっきり見える。確かめたら 0.1 に戻す）
- ジャスト反撃の弾も数に入る（8 発で一気に伸びる）

---

## 後でやれること（今回はやらない）

- 結果の画面に「最大コンボ」を出す（`PlayerCombo::GetBestCount` はもう用意してある）
- 段階が上がった瞬間の音・光（`GameSound::Play` を PlayerCombo が段階の変わり目で鳴らす）
- 弾の見た目をコンボで変える（段階で尾の色を変えるなど）
