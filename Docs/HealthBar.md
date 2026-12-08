# 体力のバー（ボスとプレイヤー）（写経用・2026-12-08）

> **2026-12-08：このページの中身は、ユーザーに頼まれてソースへ直接入れた**（写経はしなくてよい。読む用の説明として残す）。
> パート D・E のシーンは、エディタの代わりに JSON で入れた（`resources/prefabs/HUD.prefab` を作り、GameScene・Tutorial に置いて Target を上書き）。
> チュートリアルは説明の文字（Tutorial Message・Tutorial Progress）がボスのバーと重なったので、Y を 300 → 255・255 → 210 に下げた。

参考：
- エンジン：`HTTEngine/project/HTTEngine/Components/Combat/HealthComponent.h`（`GetRatio`）・`Components/UI/VectorShapeComponent.h`（Gauge の `gaugeAmount`）・`Components/UI/AlphaGroupComponent.h`（子の UI をまとめて透明にする。Vector Shape にも効く）・`Time/EngineTime.h`（`GetDeltaTime`：ヒットストップ・ポーズで止まる／`GetRealDeltaTime`：止まらない）
- エンジンの説明：`HTTEngine/Docs/Reference/20-UI.md`（Vector Shape・Alpha Group）・`03-Entity.md` の Prefab（シーンの物を指す欄は、置いた所ごとの上書きになる）
- 前の段階：[BossIntroStage.md](BossIntroStage.md)（登場の演出。BattleDirector の Intro）・[JustCounter.md](JustCounter.md)（JustCounterView：Script が子の UI を名前で探して動かす形）

---

## 0. 決めたこと

| 何 | 決めたこと | なぜ |
|---|---|---|
| 置き場所 | ボス：**画面の上の真ん中**（640×14）。プレイヤー：**左下**（320×12） | ボスのバーは長く目立たせ、自分のは視線の邪魔をしない所に |
| 減り方 | **Fill はすぐ減る**。後ろの **Trail（薄い黄）が 0.5 秒残ってから追いかける** | 「今どれだけ減ったか」が見える（格闘ゲームの赤ゲージと同じ考え）。続けて当たると待ち直すので、連続で当てた量がまとまって見える |
| 当たった瞬間 | Fill を **0.15 秒白く光らせて** から元の色へ | 当たったのがバーでも分かる |
| 少ない時 | HP の割合が Low Ratio 以下で **Fill を赤** に（ボス 0.3・プレイヤー 0.4＝5 のうち 2） | 危ないのが色で分かる |
| 時間 | バーの動きは **ゲームの時間**（`GetDeltaTime`）。ヒットストップ・ポーズの間は止まる | 当たった瞬間の白さが、ヒットストップの間ずっと見える |
| 登場の演出の間 | **HUD を消しておき、戦いが始まったら 0.5 秒で出す**。結果の画面を出す時に消す | 演出のカメラにバーが重ならない。「いつ出すか」は BattleDirector の仕事（流れを持っているのはここだけ） |
| 1つの Script で両方 | **HealthBar**（新）を、ボスのバーにもプレイヤーのバーにも付ける。違うのは Target と色だけ | 同じコードを2つ書かない |
| チュートリアル | 同じ HUD を **Prefab** にして置き、Target だけ指し直す | 見た目を直すのが1か所で済む。チュートリアルは登場の演出が無いので、始めから出しておく（Alpha Group は 1 のまま） |

責務（どこに何を書くか）：

| 誰 | 何をする | 何をしない |
|---|---|---|
| `HealthBar`（新） | Target の Health の割合を読んで、子の Fill・Trail のゲージと Fill の色を動かす | HP を減らす（DamageSystem）・倒れたか決める（BattleDirector） |
| `BattleDirector`（変） | HUD（Alpha Group）を、登場の演出の間は 0、戦いが始まったら 1 へ、結果の画面で 0 | バーの中身 |

**エンジンは変えない。**

### 気をつけたこと

- **HP は毎フレーム読むだけ**（OnHitTaken を使わない）：OnHitTaken は受けた本体（ボス・プレイヤー）の Script にしか来ない。読むだけにすれば、回復・やり直しで増えたときもそのまま合う。「前のフレームより減った」を見て、待ち・光るを始める。
- **Fill のふつうの色は、Fill の Vector Shape の Color**：Start で覚えておき、少ない時・光る時だけ書き換える。色を変えたいときは Inspector の Fill の Color を直せばよい（HealthBar に同じ色の欄を2つ持たない）。
- **Trail は Fill より奥**（Order が小さい）：Fill の右に、減った分だけ見える。
- **Gauge は縁取りも一緒に切る**ので、枠（Frame）は別の Vector Shape にして一番奥に置く。
- **HUD は止めない時間で出す**（`GetRealDeltaTime`）：反撃のスローの間に戦いが始まっても、出る速さが変わらない。
- **Alpha Group の Alpha は、Prefab では 1 のまま**：GameScene は BattleDirector が Start で 0 にする。チュートリアルは誰も触らないので始めから見える。

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Source/Scripts/UI/HealthBar.h / .cpp` | 新 | 体力のバー |
| B | `Source/Scripts/Battle/BattleDirector.h / .cpp` | 変 | HUD を出す・消す |
| C | VS のプロジェクト | — | A のファイルを入れてビルド |
| D | `resources/scenes/GameScene.scene.json`（エディタで） | 変 | HUD を組み立てる → Prefab にする → Battle の Hud に入れる |
| E | `resources/scenes/Tutorial.scene.json`（エディタで） | 変 | HUD の Prefab を置き、Target を指す |

**写す順番**：A → B → C（ビルド）→ D → E。

---

## パート A：`Source/Scripts/UI/HealthBar.h / .cpp`（新しいファイル）

### しくみ

毎フレーム（`LateUpdate`。ダメージの後）：

1. Target の `HealthComponent::GetRatio()` を読む（0〜1）。
2. **前のフレームより減っていたら**、Trail の待ち（Trail Delay）と光る時間（Flash Seconds）を始め直す。
3. Trail：増えたらすぐ合わせる／待っている間はそのまま／待ち終わったら Trail Speed で今の割合まで下がる。
4. Fill：ゲージ＝今の割合。色＝（少ないなら Low Color、でなければふつうの色）と Flash Color を、光る残りの割合で混ぜる。

### `HealthBar.h`

```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector4.h>

//=============================================================================
// 体力のバー（ボス・プレイヤーで使い回す）
//=============================================================================
// Target の Health を毎フレーム読んで、子の Vector Shape のゲージを動かすだけ（HP を減らす・倒れたか決めるのは DamageSystem・BattleDirector）
// 一番上の Entity に付け、子に次の名前の Vector Shape を置く（Gauge は Linear）：
//   Fill（今の HP。すぐ減る）・Trail（減った分を少し残してから追いかける。Fill より奥）
// 枠・背景は、名前を決めずに好きな Vector Shape を置いてよい（Script は触らない）
// Fill の色は Inspector の Color を「ふつうの色」として覚え、少ない時・当たった瞬間だけ書き換える


/// <summary>
/// 体力のバー
/// </summary>
class HealthBar : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	float ReadRatio() const;                        // Target の HP の割合（Health が無ければ 1）
	void UpdateTrail(float ratio, float deltaTime); // 残す分を追いかけさせる
	void UpdateFill(float ratio, float deltaTime);  // ゲージと色

	// ===== Inspector で変える値 =====
	GameObject target_;                             // HP を見る物（Health の付いた Entity。ボスかプレイヤー）
	float trailDelay_ = 0.5f;                       // 減ってから、残した分が追いかけ始めるまでの秒
	float trailSpeed_ = 0.6f;                       // 残した分が追いかける速さ（1 秒に減る割合。1 で満タンから空まで 1 秒）
	float flashSeconds_ = 0.15f;                    // 当たった瞬間に Fill を光らせる秒
	Vector4 flashColor_ = {1.0f, 1.0f, 1.0f, 1.0f}; // 光らせる色
	float lowRatio_ = 0.3f;                         // この割合以下で「少ない」（Fill を Low Color にする）
	Vector4 lowColor_ = {1.0f, 0.3f, 0.25f, 1.0f};  // 少ない時の Fill の色

	// ===== 実行中だけの値 =====
	GameObject fill_;          // 今の HP のゲージ
	GameObject trail_;         // 残す分のゲージ
	Vector4 normalColor_ = {}; // Fill のふつうの色（Start で Fill の Color を覚える）
	float shownRatio_ = 1.0f;  // 前のフレームに出した割合（減ったかを見る）
	float trailRatio_ = 1.0f;  // 残す分の割合
	float trailWait_ = 0.0f;   // 追いかけ始めるまでの残りの秒
	float flashTimer_ = 0.0f;  // 光らせる残りの秒
};
```

### `HealthBar.cpp`

```cpp
#include "HealthBar.h"

#include <algorithm>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Time/EngineTime.h>

SCRIPT(HealthBar, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kFillName = "Fill";   // 今の HP
constexpr const char* kTrailName = "Trail"; // 残す分

// ===== ゲージの割合を書く =====
void SetGauge(const GameObject& object, float amount) {
	if (VectorShapeComponent* shape = object.GetComponent<VectorShapeComponent>()) {
		shape->gaugeAmount = amount;
	}
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を探し、今の HP から始める =====
void HealthBar::Start() {
	fill_ = gameObject.FindChild(kFillName);
	trail_ = gameObject.FindChild(kTrailName);
	if (!fill_ || !trail_) {
		LogManager::Warning("HealthBar：子の Vector Shape（Fill・Trail）のどちらかが見つかりません");
	}
	if (const VectorShapeComponent* shape = fill_.GetComponent<VectorShapeComponent>()) {
		normalColor_ = shape->color; // Inspector で決めた色を、ふつうの色にする
	}

	// --- 始めから減っていても、減る演出は出さない ---
	shownRatio_ = ReadRatio();
	trailRatio_ = shownRatio_;
	SetGauge(fill_, shownRatio_);
	SetGauge(trail_, trailRatio_);
}

// ===== 毎フレーム（ダメージを受けた後）=====
void HealthBar::LateUpdate() {
	// ゲームの時間で数える：ヒットストップ・ポーズの間は、残した分も光るのも止まる（当たった瞬間を長く見せる）
	const float deltaTime = Time::GetDeltaTime();
	const float ratio = ReadRatio();

	// --- 減った瞬間：残した分を待たせ直し、光らせる ---
	if (ratio < shownRatio_) {
		trailWait_ = trailDelay_;
		flashTimer_ = flashSeconds_;
	}
	shownRatio_ = ratio;

	UpdateTrail(ratio, deltaTime);
	UpdateFill(ratio, deltaTime);
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== Target の HP の割合 =====
float HealthBar::ReadRatio() const {
	const HealthComponent* health = target_.GetComponent<HealthComponent>();
	if (health == nullptr) {
		return 1.0f; // 指していない・Health が無い：満タンで出しておく
	}
	return std::clamp(health->GetRatio(), 0.0f, 1.0f);
}

// ===== 残す分 =====
void HealthBar::UpdateTrail(float ratio, float deltaTime) {
	// --- 増えた（回復・やり直し）：すぐ合わせる ---
	if (ratio >= trailRatio_) {
		trailRatio_ = ratio;
	}
	// --- 待ってから、一定の速さで今の HP まで下がる ---
	else if (trailWait_ > 0.0f) {
		trailWait_ -= deltaTime;
	} else {
		trailRatio_ = (std::max)(ratio, trailRatio_ - trailSpeed_ * deltaTime);
	}
	SetGauge(trail_, trailRatio_);
}

// ===== ゲージと色 =====
void HealthBar::UpdateFill(float ratio, float deltaTime) {
	VectorShapeComponent* shape = fill_.GetComponent<VectorShapeComponent>();
	// --- 早期リターン ---
	if (shape == nullptr) {
		return;
	}
	shape->gaugeAmount = ratio;

	// --- 色：少ない時は Low Color。当たった瞬間は Flash Color から戻す ---
	const Vector4 baseColor = (ratio <= lowRatio_) ? lowColor_ : normalColor_;
	flashTimer_ = (std::max)(0.0f, flashTimer_ - deltaTime);
	const float flash = (flashSeconds_ > 0.0f) ? flashTimer_ / flashSeconds_ : 0.0f; // 1（光った瞬間）→ 0（ふつう）
	shape->color = Lerp(baseColor, flashColor_, flash);
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void HealthBar::Fields(ComponentUI& ui) {
	ui.Field("Target###target", target_, Tip("HP を見る物（Health の付いた Entity。ボスかプレイヤー）"));
	ui.Separator("Trail");
	ui.Field("Trail Delay###trailDelay", trailDelay_, AtLeast(0.0f).Tip("減ってから、残した分（Trail）が追いかけ始めるまでの秒。続けて当たると待ち直す"));
	ui.Field("Trail Speed###trailSpeed", trailSpeed_, AtLeast(0.0f).Tip("残した分が追いかける速さ（1 秒に減る割合。1 で満タンから空まで 1 秒）"));
	ui.Separator("Fill");
	ui.Field("Flash Seconds###flashSeconds", flashSeconds_, AtLeast(0.0f).Tip("当たった瞬間に Fill を光らせる秒（0 で光らない）"));
	ui.ColorField("Flash Color###flashColor", flashColor_, Tip("光らせる色。Flash Seconds かけて Fill の色へ戻る"));
	ui.Field("Low Ratio###lowRatio", lowRatio_, Range(0.0f, 1.0f).Tip("HP の割合がこれ以下で「少ない」（Fill を Low Color にする）"));
	ui.ColorField("Low Color###lowColor", lowColor_, Tip("少ない時の Fill の色。ふつうの色は、子の Fill の Vector Shape の Color"));
}
```

**解説**
- `Lerp(baseColor, flashColor_, flash)` は `Math/Vector4.h` の線形補間（t は 0〜1 に収める）。`flash` が 1 の瞬間は Flash Color、0 でふつうの色。
- `(std::max)` を括弧で囲むのは、Windows.h の `max` マクロとぶつからないように（CLAUDE.md の方針）。
- Trail が「増えた時はすぐ合わせる」のは、HP が戻ったのに Trail が Fill より短く見える（後ろに隠れて見えない）のを避けるため。

---

## パート B：`Source/Scripts/Battle/BattleDirector.h / .cpp`（HUD を出す・消す）

### `BattleDirector.h`

**前：**
```cpp
	void EndSlow();                             // スローを戻す（スローの間だけ）
	const std::string& GetResultScreen() const; // 結果ごとの画面の名前

	// ===== Inspector で変える値 =====
	GameObject player_;                       // プレイヤー（Health を見る。倒れたらゲームオーバー）
	GameObject boss_;                         // ボス（Health を見る。倒れたらクリア。攻撃表は戦いを始めるときに動かす）
	uint32_t introTimeline_ = 0;
```
（最後の行のコメントは省略。そのまま）

**後：**
```cpp
	void EndSlow();                             // スローを戻す（スローの間だけ）
	void FadeInHud(float seconds);              // 体力のバーなどの HUD を出していく
	void SetHudAlpha(float alpha);              // HUD の透明度（Alpha Group）を書く
	const std::string& GetResultScreen() const; // 結果ごとの画面の名前

	// ===== Inspector で変える値 =====
	GameObject player_;                       // プレイヤー（Health を見る。倒れたらゲームオーバー）
	GameObject boss_;                         // ボス（Health を見る。倒れたらクリア。攻撃表は戦いを始めるときに動かす）
	GameObject hud_;                          // 体力のバーなどの HUD をまとめた親（Alpha Group を付ける。登場の演出の間は消し、戦いが始まったら出す）
	float hudFadeSeconds_ = 0.5f;             // HUD を出しきるまでの秒（止めない時間）
	uint32_t introTimeline_ = 0;
```

### `BattleDirector.cpp`

**① include**（前 → 後）
```cpp
#include <format>

#include <HTTEngine/Components/Combat/HealthComponent.h>
```
```cpp
#include <algorithm>
#include <format>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
```

**② `Start`**：`AttackTableSystem::SetEnabled(boss_.handle, false);` の次に足す
```cpp
	AttackTableSystem::SetEnabled(boss_.handle, false);

	// --- 体力のバーは、戦いが始まってから出す ---
	SetHudAlpha(0.0f);
	if (hud_ && hud_.GetComponent<AlphaGroupComponent>() == nullptr) {
		LogManager::Warning("BattleDirector：Hud に Alpha Group がありません（登場の演出の間も出たままになります）");
	}

	// --- 流す（選んでいない・読めないなら、すぐ戦う）---
```

**③ `Update`**：Fighting と Finishing に1行ずつ
```cpp
	case BattlePhase::Fighting:
		FadeInHud(Time::GetRealDeltaTime()); // スロー・ヒットストップでも同じ秒で出す
		if (const BattleResult result = JudgeResult(); result != BattleResult::None) {
			Finish(result);
		}
		break;
	case BattlePhase::Finishing:
		FadeInHud(Time::GetRealDeltaTime()); // 出しきる前に決まったときも、出しきる
		UpdateFinishing(Time::GetRealDeltaTime()); // （ここから下はそのまま）
```

**④ `UpdateFinishing`**：画面を出す前
```cpp
	EndSlow(); // Delay を Slow Seconds より短くしたとき
```
↓
```cpp
	EndSlow();         // Delay を Slow Seconds より短くしたとき
	SetHudAlpha(0.0f); // 結果の画面の後ろに、体力のバーを残さない
```

**⑤ 関数を2つ足す**：`// ===== 結果ごとの画面の名前 =====` の上に
```cpp
// ===== HUD を出していく（Hud Fade Seconds かけて 0 → 1）=====
void BattleDirector::FadeInHud(float seconds) {
	AlphaGroupComponent* group = hud_.GetComponent<AlphaGroupComponent>();
	// --- 早期リターン ---
	if (group == nullptr) {
		return;
	}
	const float step = (hudFadeSeconds_ > 0.0f) ? seconds / hudFadeSeconds_ : 1.0f;
	group->alpha = (std::min)(1.0f, group->alpha + step);
}

// ===== HUD の透明度を書く =====
void BattleDirector::SetHudAlpha(float alpha) {
	if (AlphaGroupComponent* group = hud_.GetComponent<AlphaGroupComponent>()) {
		group->alpha = alpha;
	}
}

```

**⑥ `Fields`**：Boss の次（`ui.Separator("Intro");` の上）に
```cpp
	ui.Field("Hud###hud", hud_, Tip("体力のバーなどの HUD をまとめた親（Alpha Group を付ける）。登場の演出の間は消し、戦いが始まったら Hud Fade Seconds で出す。結果の画面を出す時に消す"));
	ui.Field("Hud Fade Seconds###hudFadeSeconds", hudFadeSeconds_, AtLeast(0.0f).Tip("HUD を出しきるまでの秒（止めない時間。0 ですぐ）"));
```

**解説**
- 「足していく」形（`alpha + step`）にしたので、出しきった後は毎フレーム 1 のまま（何もしない）。出す途中で Finishing に入っても、続きから出しきる。
- 結果の画面が Pause Game ならゲームが止まり、Update が来なくなる。どちらの画面でも確実に消えるように、消すのは「出す直前」に1回で書く（フェードにしない）。

---

## パート C：VS のプロジェクト

ソリューション エクスプローラーの `Source/Scripts/UI` を右クリック → **追加 → 既存の項目** で `HealthBar.h`・`HealthBar.cpp` を入れる（入れ忘れるとリンクエラー）。**ビルド**して通るのを確かめる。

---

## パート D：GameScene に HUD を置く（エディタで）

### D-1. 組み立てる

Hierarchy で次の形に作る（＋ → Create Empty と ＋ → Vector Shape）。**番号は手で付けない**（エディタに任せる。JSON を手で書くと既存の番号とぶつかることがある）。

```
HUD                （Alpha Group：Alpha 1）
├─ Boss HP         （Transform の Translation (0, -44, 0)・HealthBar）
│   ├─ Frame       （Vector Shape）
│   ├─ Trail       （Vector Shape）
│   └─ Fill        （Vector Shape）
└─ Player HP       （Transform の Translation (210, 44, 0)・HealthBar）
    ├─ Frame
    ├─ Trail
    └─ Fill
```

子の名前の **Trail・Fill は Script が名前で探す**ので、そのとおりに（Frame は何でもよい）。

**Vector Shape の値**（書いていない所は最初のまま。子の Translation は全部 (0, 0, 0)。Shape は全部 RoundedRectangle）：

| | Anchor | Size | Order | Corner Radius | Style | Color | Gauge |
|---|---|---|---|---|---|---|---|
| Boss HP / Frame | Top | 652, 26 | 100 | 7, 7, 7, 7 | FillAndStroke（Stroke Width 2・Inside・Stroke Color 1, 1, 1, 0.85） | 0.05, 0.04, 0.08, 0.75 | None |
| Boss HP / Trail | Top | 640, 14 | 101 | 4, 4, 4, 4 | Fill | 1, 0.85, 0.55, 1 | Linear・LeftToRight |
| Boss HP / Fill | Top | 640, 14 | 102 | 4, 4, 4, 4 | Fill | 0.95, 0.4, 0.65, 1 | Linear・LeftToRight |
| Player HP / Frame | BottomLeft | 332, 24 | 100 | 7, 7, 7, 7 | Frame と同じ | 0.05, 0.04, 0.08, 0.75 | None |
| Player HP / Trail | BottomLeft | 320, 12 | 101 | 4, 4, 4, 4 | Fill | 1, 0.85, 0.55, 1 | Linear・LeftToRight |
| Player HP / Fill | BottomLeft | 320, 12 | 102 | 4, 4, 4, 4 | Fill | 0.4, 0.9, 0.65, 1 | Linear・LeftToRight |

**HealthBar の値**：

| | Target | Trail Delay | Trail Speed | Flash Seconds | Flash Color | Low Ratio | Low Color |
|---|---|---|---|---|---|---|---|
| Boss HP | Boss | 0.5 | 0.6 | 0.15 | 1, 1, 1, 1 | 0.3 | 1, 0.3, 0.25, 1 |
| Player HP | Player | 0.5 | 0.6 | 0.15 | 1, 1, 1, 1 | 0.4 | 1, 0.3, 0.25, 1 |

- Order 100〜102 は、ジャスト反撃の輪（210〜）より奥。
- Player HP の位置 (210, 44) は、左下の角から右へ 210・上へ 44（バーの真ん中）。

### D-2. Prefab にする

HUD を右クリック → **Save As Prefab**（名前は `HUD`）。名前が青くなる。

- Target（Boss・Player）は Prefab の外の物なので、Prefab のファイルには入らない（書くときに警告が出るのは正しい）。**シーンの上書きとして残る**ので、GameScene ではそのまま。

### D-3. Battle に入れる

Battle の BattleDirector の **Hud** に HUD を入れる。**Hud Fade Seconds** は 0.5。

### 確かめる

- 登場の演出の間はバーが出ない → カメラが戻ると 0.5 秒で出る。
- ボスに当てる：ピンクが減り、白く光り、後ろの黄色が少し残ってから追いかける。続けて当てると黄色が待ち直す。
- 当たる：左下の緑が 1/5 ずつ減る。残り 2 で赤くなる。
- クリア・ゲームオーバーの画面が出た時、バーが消えている。

---

## パート E：チュートリアルに置く（エディタで）

1. Tutorial を開き、Project ウィンドウの `resources/prefabs/HUD.prefab` を右クリック → **Place in Scene**。
2. Boss HP の HealthBar の **Target** に Boss、Player HP の **Target** に Player を入れる（シーンの上書きになる）。
3. 保存。

- TutorialDirector は HUD を触らないので、始めから出ている（Alpha は Prefab の 1 のまま）。
- チュートリアルは NonLethal で HP が 1 より下がらないので、ボスのバーは少し残って止まる（当てた手ごたえは見える）。

### 確かめる

- 撃つ練習でボスのバーが減る。プレイヤーが当たると左下が減り、1 で止まる。

---

## 後でやれること（今回はやらない）

- ボスの名前の Text（Boss HP の子に置けば一緒に出る・消える。Script は要らない）。
- プレイヤーの HP を区切り（5 つの粒）で見せる：HealthBar に「区切りの数」を足し、Frame の上に線を並べる。
- HP が少ない時に Fill をゆっくり点滅させる。
