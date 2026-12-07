# チュートリアルのシーン（歩く → 回避 → 撃つ → ジャスト反撃 → 終わりの画面）（写経用・2026-12-08）

参考：
- エンジン：`HTTEngine/project/HTTEngine/ECS/Script.h`（`OnBeforeHitTaken`：HP を減らす前に量を書き換えられる）・`Combat/HitInfo.h`・`Systems/Combat/HitSystem.h`（`GetHitsDealt`：最後の Update の当たりだけ。毎フレーム作り直す）・`Systems/Gameplay/AttackTableSystem.h`（`SetEnabled`）・`Components/UI/TextComponent.h`（`text` を Script から書き換える。255 バイトまで）・`Docs/Reference/03-Entity.md`（Prefab から置いた物に、シーンで Component を足すと上書きとして残る）
- 前の段階：[Title.md](Title.md)（タイトルの Tutorial の項目は、もう `Tutorial` のシーンを開く）・[BattleEnd.md](BattleEnd.md)（InGameMenu・PauseInput・画面の作り）・[HideReticle.md](HideReticle.md)（`SetControlEnabled`）・[JustCounter.md](JustCounter.md)（判定）

---

## 0. 決めたこと

| 何 | 決めたこと | なぜ |
|---|---|---|
| 場所 | **GameScene と同じ床・ボス・カメラ**（ファイルを写して作る） | 練習した場所と本番が同じだと迷わない。カメラ・反撃の仕組みをもう一度組まなくてよい |
| 練習の順 | **歩く → 回避ジャンプ → 撃つ → ジャスト反撃** | 後の練習が前の練習を使う順（反撃は回避と撃つボタンを使う） |
| 「できた」の数 | 歩く 6 m・回避 3 回・ボスに 10 発当てる・Good 以上の反撃 1 回（Inspector で変えられる） | 1つずつ短く。反撃の Miss は数えない（タイミングを覚える練習なので）。Good は ±0.2 秒あるので厳しすぎない |
| できたら | 進みの所に「OK!」を 1.2 秒出して、次の練習へ | 何ができたか分かる間を取る |
| ボス | 撃つ練習までは **立っているだけ**（的）。**反撃の練習から攻撃表を動かす**。一度動かしたら止めない | 攻撃の途中で止めると、空中で固まる（攻撃表を止めると、動きもその場で止まるため） |
| 倒れない | **NonLethal**（新しい Script）をプレイヤーとボスに付け、HP が 1 より下がらないようにする | 練習で負けて止まらないように。HP を減らす前に量を減らすので、倒れた知らせ・倒れるアニメも出ない |
| 終わり | 全部できたら、ポーズと操作を止め、1.5 秒後に **TutorialEnd の画面**（Boss Battle・Retry・Title） | ボス戦へそのまま進める。Boss Battle が一番上（最初に選ばれている） |
| ボス戦へ進む項目 | InGameMenu に **Next**（Next Scene のシーンを開く）を足す | 画面ごとに項目を選んで置く今の形のまま。シーンの名前は Inspector |
| ポーズ | PauseInput を置く（GameScene と同じ Pause の画面。Retry はチュートリアルの最初から） | |
| 説明の文字 | 画面の上に、説明（白）と進み（黄）の Text を2つ。文字は TutorialDirector の Inspector で変える | 文字を直すのにビルドが要らない |

責務（どこに何を書くか）：

| 誰 | 何をする | 何をしない |
|---|---|---|
| `TutorialDirector`（新） | 練習の順・数える・説明を書く・ボスの攻撃表を動かす・終わりの画面を出す | 体の動き・反撃の流れ・弾 |
| `NonLethal`（新） | 受けたダメージを、HP が Min Health で止まる量にする | 当たったかどうか（当たる・光る・怯むはそのまま） |
| `PlayerController`（変） | 回避ジャンプした回数を数える（`GetDodgeCount`） | |
| `JustCounter`（変） | 判定ごとの回数を数える（`GetJudgeCount`。後で戦いの記録にも使える） | |
| `InGameMenu`（変） | Next の項目で Next Scene を開く | |

**エンジンは変えない。** GameScene・Player の Prefab も変えない（NonLethal はチュートリアルのシーンの上書きとして付ける）。

### 気をつけたこと

- **回数は「シーンの始めからの数」を読み、練習を始めた時の数を引く**：状態が変わった瞬間を TutorialDirector が見張るより、数える場所（PlayerController・JustCounter）で1回ずつ足す方が、取りこぼさない。
- **当てた数は HitSystem の知らせを毎フレーム読む**：知らせは1つの当たりにつき1フレームだけ出る（毎フレーム作り直す）ので、同じ当たりを2回数えない。Script の OnHitDealt と同じ知らせ。
- **歩いた距離は Move の状態の間だけ**：回避ジャンプで進んだ 4 m を「歩いた」に入れない。高さ（坂）も入れない。
- **秒は止めない時間**（`GetRealDeltaTime`）：反撃のスローの間に練習が終わっても、「OK!」の長さが変わらない。

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Source/Scripts/Combat/NonLethal.h / .cpp` | 新 | HP が Min Health より下がらない |
| B | `Source/Scripts/Player/PlayerController.h / .cpp` | 変 | 回避ジャンプの回数（3行） |
| C | `Source/Scripts/Player/JustCounter.h / .cpp` | 変 | 判定ごとの回数（3行） |
| D | `Source/Scripts/UI/InGameMenu.h / .cpp` | 変 | Next の項目 |
| E | `Source/Scripts/Tutorial/TutorialDirector.h / .cpp` | 新（新しいフォルダ） | チュートリアルの流れ |
| F | VS のプロジェクト | — | A・E のファイルを入れる |
| G | `resources/ui/TutorialEnd.uiscreen` | 新 | 終わりの画面 |
| H | `resources/scenes/Tutorial.scene.json` | 新 | GameScene を写して、チュートリアルの物に変える |

**写す順番**：A → B → C → D → E → F（ビルド）→ G → H。

---

## パート A：`Source/Scripts/Combat/NonLethal.h / .cpp`（新しいファイル）

### しくみ

DamageSystem は、HP を減らす直前に、受ける本体（Health の付いた Entity）の Script の `OnBeforeHitTaken(HitInfo&)` を呼ぶ。ここで `hit.damage` を「今の HP − Min Health」までに減らすと、HP は Min Health で止まる。量が 0 になっても、当たった扱い（光る・ヒットストップ・怯む）はそのまま。

### `NonLethal.h`

```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 倒れない（HP が Min Health より下がらない）
//=============================================================================

/// <summary>
/// 受けたダメージを、HP が Min Health で止まる量まで減らす。Health と同じ Entity に付ける
/// <para>チュートリアルで、プレイヤーとボスが倒れないようにする（当たった・怯んだ・光るなどの知らせはそのまま出る）</para>
/// <para>HP を減らす前（OnBeforeHitTaken）に量を書き換えるので、倒れた知らせ（isDefeated）も出ない</para>
/// </summary>
class NonLethal : public Script {
public:
	void OnBeforeHitTaken(HitInfo& hit) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== Inspector で変える値 =====
	float minHealth_ = 1.0f; // HP はこれより下がらない（0 より大きくする。0 だと倒れる）
};
```

### `NonLethal.cpp`

```cpp
#include "NonLethal.h"

#include <algorithm>

#include <HTTEngine/Combat/HitInfo.h>
#include <HTTEngine/Components/Combat/HealthComponent.h>

SCRIPT(NonLethal, "Combat");


//=============================================================================
// 当たり
//=============================================================================
// ===== HP を減らす前：Min Health より下がらない量にする =====
void NonLethal::OnBeforeHitTaken(HitInfo& hit) {
	const HealthComponent* health = GetComponent<HealthComponent>();
	if (health == nullptr) {
		return; // Health が無い（減る HP が無い）
	}
	const float room = (std::max)(health->health - minHealth_, 0.0f); // まだ減らせる量（もう Min Health 以下なら 0）
	hit.damage = (std::min)(hit.damage, room);
}


//=============================================================================
// Inspector
//=============================================================================
void NonLethal::Fields(ComponentUI& ui) {
	ui.Field("Min Health###minHealth", minHealth_, AtLeast(0.0f).Tip("HP はこれより下がらない（0 より大きくする。0 だと倒れる）"));
}
```

---

## パート B：`Source/Scripts/Player/PlayerController.h / .cpp`（回避の回数）

### `PlayerController.h`

1. ゲッターの所（`IsControlEnabled` の下に1行）

前：

```cpp
	bool IsControlEnabled() const { return isControlEnabled_; }     // 操作を受けているか

	// ===== BattleDirector から呼ぶ =====
```

後：

```cpp
	bool IsControlEnabled() const { return isControlEnabled_; }     // 操作を受けているか
	int GetDodgeCount() const { return dodgeCount_; }               // 回避ジャンプした回数（シーンの始めから。ジャスト回避も入る）

	// ===== BattleDirector から呼ぶ =====
```

2. 一番下の「実行中のみ使用」（`dodgeCooldownTimer_` の下に1行）

前：

```cpp
	float dodgeCooldownTimer_ = 0.0f;             // 次の回避ジャンプができるまでの残りの時間
	CounterPhase counterPhase_ = CounterPhase::Rising; // ジャスト反撃の体の段階（state_ が Counter の間だけ使う）
```

後：

```cpp
	float dodgeCooldownTimer_ = 0.0f;             // 次の回避ジャンプができるまでの残りの時間
	int dodgeCount_ = 0;                          // 回避ジャンプした回数（TutorialDirector が読む）
	CounterPhase counterPhase_ = CounterPhase::Rising; // ジャスト反撃の体の段階（state_ が Counter の間だけ使う）
```

### `PlayerController.cpp`（`StartDodge` に1行）

前：

```cpp
	state_ = PlayerState::Dodge; // 回避状態に
	dodgeElapsedTime_ = 0.0f;    // 経過時間リセット
	dodgeDirection_ = (LengthSq(moveDirection) > 0.0f) ? Normalize(moveDirection) : GetFacingDirection(); // 入力の向きを反映
```

後：

```cpp
	state_ = PlayerState::Dodge; // 回避状態に
	dodgeElapsedTime_ = 0.0f;    // 経過時間リセット
	++dodgeCount_;               // 回数（チュートリアルの練習で数える）
	dodgeDirection_ = (LengthSq(moveDirection) > 0.0f) ? Normalize(moveDirection) : GetFacingDirection(); // 入力の向きを反映
```

---

## パート C：`Source/Scripts/Player/JustCounter.h / .cpp`（判定ごとの回数）

### `JustCounter.h`

1. ゲッターの所（`TryGetTargetPoint` の下に1行）

前：

```cpp
	bool TryGetTargetPoint(Vector3& out) const;                           // 狙う点（反撃の途中だけ true）

private:
```

後：

```cpp
	bool TryGetTargetPoint(Vector3& out) const;                           // 狙う点（反撃の途中だけ true）
	int GetJudgeCount(CounterJudge judge) const { return judgeCounts_[static_cast<size_t>(judge)]; } // その判定になった回数（シーンの始めから）

private:
```

2. 一番下の「実行中だけの値」（`timeSinceResult_` の下に1行）

前：

```cpp
	float timeSinceResult_ = 0.0f;                    // 最後の判定からの秒（止めない時間）
};
```

後：

```cpp
	float timeSinceResult_ = 0.0f;                    // 最後の判定からの秒（止めない時間）
	std::array<int, kCounterJudgeCount> judgeCounts_ = {}; // 判定ごとの回数（TutorialDirector が読む。後で戦いの記録にも使う）
};
```

### `JustCounter.cpp`（`Finish` に1行）

前：

```cpp
	lastJudge_ = judge;
	timeSinceResult_ = 0.0f;

	// --- 判定ごとの数・倍率で撃つ ---
```

後：

```cpp
	lastJudge_ = judge;
	timeSinceResult_ = 0.0f;
	++judgeCounts_[static_cast<size_t>(judge)];

	// --- 判定ごとの数・倍率で撃つ ---
```

---

## パート D：`Source/Scripts/UI/InGameMenu.h / .cpp`（Next の項目）

### `InGameMenu.h`

1. 見出しのコメント

前：

```cpp
// ゲーム中に出す画面のメニュー（ポーズ・クリア・ゲームオーバー）
```

後：

```cpp
// ゲーム中に出す画面のメニュー（ポーズ・クリア・ゲームオーバー・チュートリアルの終わり）
```

2. クラスの説明

前：

```cpp
/// <para>項目の名前：Resume（画面を閉じて続ける）・Retry（シーンを最初から）・Title（タイトルへ）。画面ごとに、要る項目だけ Items の子に置く</para>
```

後：

```cpp
/// <para>項目の名前：Resume（画面を閉じて続ける）・Retry（シーンを最初から）・Next（次のシーンへ）・Title（タイトルへ）。画面ごとに、要る項目だけ Items の子に置く</para>
```

3. Inspector で変える値（`titleScene_` の下に1行）

前：

```cpp
	std::string titleScene_ = "Title"; // Title の項目で開くシーンの名前
	bool closeOnCancel_ = false;       // 戻る（UICancel）・Pause を押すと、この画面を閉じる（ポーズ画面だけ入れる）
```

後：

```cpp
	std::string titleScene_ = "Title"; // Title の項目で開くシーンの名前
	std::string nextScene_ = "GameScene"; // Next の項目で開くシーンの名前（チュートリアルの終わりから、ボス戦へ）
	bool closeOnCancel_ = false;       // 戻る（UICancel）・Pause を押すと、この画面を閉じる（ポーズ画面だけ入れる）
```

### `InGameMenu.cpp`

1. 項目の名前（1行足す）

前：

```cpp
constexpr std::string_view kItemRetry = "Retry";   // シーンを最初からやり直す
constexpr std::string_view kItemTitle = "Title";   // タイトルへ戻る
```

後：

```cpp
constexpr std::string_view kItemRetry = "Retry";   // シーンを最初からやり直す
constexpr std::string_view kItemNext = "Next";     // 次のシーンへ（チュートリアルの終わり → ボス戦）
constexpr std::string_view kItemTitle = "Title";   // タイトルへ戻る
```

2. `Decide`

前：

```cpp
	if (itemName == kItemTitle) {
		return OpenScene(titleScene_);
	}
	LogManager::Warning(std::format("InGameMenu：知らない項目の名前です（Resume・Retry・Title のどれかにする）: {}", itemName));
```

後：

```cpp
	if (itemName == kItemNext) {
		return OpenScene(nextScene_);
	}
	if (itemName == kItemTitle) {
		return OpenScene(titleScene_);
	}
	LogManager::Warning(std::format("InGameMenu：知らない項目の名前です（Resume・Retry・Next・Title のどれかにする）: {}", itemName));
```

3. `Fields`

前：

```cpp
	ui.Label("項目の名前：Resume・Retry・Title（この名前で、何をするか分ける。画面ごとに要る物だけ置く）");
	ui.Field("Title Scene###titleScene", titleScene_, Tip("Title の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
```

後：

```cpp
	ui.Label("項目の名前：Resume・Retry・Next・Title（この名前で、何をするか分ける。画面ごとに要る物だけ置く）");
	ui.Field("Title Scene###titleScene", titleScene_, Tip("Title の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Next Scene###nextScene", nextScene_, Tip("Next の項目で開くシーンの名前（チュートリアルの終わりの画面で、ボス戦の GameScene）"));
```

---

## パート E：`Source/Scripts/Tutorial/TutorialDirector.h / .cpp`（新しいファイル・新しいフォルダ）

### しくみ

```
Start → BeginStep(Move)
  │
  ▼
[練習]   毎フレーム CountProgress で数を出す（歩いた距離・回避の回数 − 始めた時の回数・ボスに当たった数・Good 以上の反撃 − 始めた時の回数）
  │      数が Required に届いた
  ▼
[OK!]   進みの所に「OK!」。Step Clear Seconds（止めない時間）たったら BeginStep(次)
  │      Counter の練習を始める時に、ボスの攻撃表を動かす
  ▼
[Finished] 説明を「チュートリアル完了！」に・ポーズと操作を止める → Finish Delay 後に TutorialEnd の画面
```

- 練習の段階は `TutorialStep` の並びの順に1つずつ進む（`step_ + 1`）。練習を足すときは、enum・`kTutorialLessonCount`・`messages_`・`CountProgress`・`GetRequired`・`Fields` に足す。
- `progress_` は、歩く・撃つは毎フレーム足していき、回避・反撃は「今の回数 − 始めた時の回数」で毎回出し直す。

### `TutorialDirector.h`

```cpp
#pragma once
#include <array>
#include <string>
#include <vector>

#include <HTTEngine/Combat/HitInfo.h>
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// チュートリアルの流れ（練習を1つずつ出す → できたら次へ → 終わりの画面）
//=============================================================================

// ===== 練習の段階（上から順に進む）=====
enum class TutorialStep {
	Move,     // 歩く
	Dodge,    // 回避ジャンプ
	Shoot,    // 照準を合わせて、ボスに弾を当てる
	Counter,  // ボスの攻撃をジャスト回避して、反撃する
	Finished, // 全部できた（終わりの画面を出す）
};
inline constexpr size_t kTutorialLessonCount = 4; // 練習の数（Finished の前まで）


/// <summary>
/// チュートリアルの流れ。チュートリアルのシーンに1つ置く（Player・Boss・説明の Text を Inspector で指す）
/// <para>練習ごとに説明を出し、プレイヤーがした数（歩いた距離・回避の回数・当てた数・反撃の回数）を数える。決めた数に届いたら「OK!」を見せて次へ</para>
/// <para>ボスの攻撃表は、反撃の練習から動かす（それまでは、シーンで Attack Table の Enabled を外しておく。撃つ練習の的になる）</para>
/// <para>全部できたら：ポーズとプレイヤーの操作を止める → 少し待つ → 終わりの画面（UI Screen）を出す</para>
/// <para>数は PlayerController・JustCounter・HitSystem から読むだけ。体の動き・反撃の流れは書き換えない</para>
/// </summary>
class TutorialDirector : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	TutorialStep GetStep() const { return step_; }

private:
	// ===== 段階 =====
	void BeginStep(TutorialStep step);   // 練習を始める（数を 0 に・説明を書く・ボスを動かすか決める）
	void UpdateLesson();                 // 練習の数を進め、届いたら「OK!」にする
	void UpdateStepClear(float seconds); // 「OK!」を見せてから、次の練習へ
	void UpdateFinished(float seconds);  // 少し待ってから、終わりの画面を出す
	void Finish();                       // 全部できた（ポーズと操作を止める）

	// ===== 数える =====
	float CountProgress();                      // 今の練習の数（歩いた距離 m・回数）
	float CountMoveDistance();                  // 前のフレームから歩いた距離（m。横だけ）
	int CountBossHits();                        // このフレームに、プレイヤーの攻撃がボスに当たった数
	int GetCounterSuccessCount() const;         // Good 以上の反撃の回数（シーンの始めから）
	float GetRequired(TutorialStep step) const; // その練習で「できた」にする数
	Vector3 GetPlayerPosition() const;          // プレイヤーの位置

	// ===== 文字 =====
	void WriteProgress();                                              // 進み（「3 / 5」・「OK!」）を書く
	static void WriteText(const GameObject& target, std::string_view text); // Text の文字を書く（Text が無ければ何もしない）

	// ===== Inspector で変える値 =====
	GameObject player_;       // プレイヤー（PlayerController・JustCounter を読む）
	GameObject boss_;         // ボス（撃つ的。反撃の練習から攻撃表を動かす）
	GameObject messageText_;  // 説明を書く Text
	GameObject progressText_; // 進み（「3 / 5」・「OK!」）を書く Text
	// --- できたことにする数 ---
	float moveDistance_ = 6.0f; // 歩く：この距離（m）歩いたら
	int dodgeCount_ = 3;        // 回避：この回数跳んだら
	int shootHitCount_ = 10;    // 撃つ：ボスにこの数当てたら
	int counterCount_ = 1;      // 反撃：Good 以上でこの回数反撃したら
	// --- 説明（練習の順。Text の文字。255 バイト＝日本語で85文字くらいまで）---
	std::array<std::string, kTutorialLessonCount> messages_ = {
	    "WASD・左スティックで歩こう",
	    "Space・A で回避ジャンプ",
	    "マウス・右スティックで照準を合わせて、左クリック・RT でボスを撃とう",
	    "攻撃が当たる直前に回避（ジャスト回避）→ 輪が重なったら 左クリック・RT",
	};
	std::string finishedMessage_ = "チュートリアル完了！"; // 全部できたときの説明
	std::string clearText_ = "OK!";                       // 1つできたときに、進みの所に出す文字
	// --- 間 ---
	float stepClearSeconds_ = 1.2f; // 「OK!」を見せてから次の練習へ移るまでの秒（止めない時間）
	float finishDelay_ = 1.5f;      // 全部できてから、終わりの画面を出すまでの秒（止めない時間）
	// --- 画面 ---
	std::string endScreen_ = "TutorialEnd"; // 終わりの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）

	// ===== 実行中だけの値 =====
	TutorialStep step_ = TutorialStep::Move;     // 今の練習
	float progress_ = 0.0f;                      // 今の練習の数（歩いた距離 m・回数）
	bool isStepCleared_ = false;                 // 今の練習ができた（「OK!」を見せている）
	float elapsed_ = 0.0f;                       // 「OK!」・全部できてからの秒（止めない時間）
	bool isEndScreenOpened_ = false;             // 終わりの画面を出した（何度も出さない）
	int dodgeBase_ = 0;                          // 回避の練習を始めたときの、回避の回数
	int counterBase_ = 0;                        // 反撃の練習を始めたときの、反撃の回数
	Vector3 lastPlayerPosition_ = {0.0f, 0.0f, 0.0f}; // 前のフレームのプレイヤーの位置（歩いた距離に使う）
	std::vector<HitInfo> hits_;                  // 当たりの知らせを受け取る入れ物（毎フレーム作り直さないように持っておく）
};
```

### `TutorialDirector.cpp`

```cpp
#include "TutorialDirector.h"

#include <algorithm>
#include <cmath>
#include <format>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Player/JustCounter.h"
#include "Source/Scripts/Player/PlayerController.h"
#include "Source/Scripts/UI/PauseInput.h"

SCRIPT(TutorialDirector, "Tutorial");


//=============================================================================
// 更新
//=============================================================================
// ===== 最初の練習を始める =====
void TutorialDirector::Start() { BeginStep(TutorialStep::Move); }

// ===== 毎フレーム =====
// 秒は止めない時間で数える（反撃のスローで「OK!」の長さが変わらないように。ポーズ中は Update が呼ばれないので進まない）
void TutorialDirector::Update() {
	const float seconds = Time::GetRealDeltaTime();
	if (step_ == TutorialStep::Finished) {
		UpdateFinished(seconds);
		return;
	}
	if (isStepCleared_) {
		UpdateStepClear(seconds);
		return;
	}
	UpdateLesson();
}


//=============================================================================
// 段階
//=============================================================================
// ===== 練習を始める =====
void TutorialDirector::BeginStep(TutorialStep step) {
	step_ = step;
	progress_ = 0.0f;
	isStepCleared_ = false;
	elapsed_ = 0.0f;

	// --- 数の始まり（回数はシーンの始めからの数なので、始めた時の数を引く）---
	if (const PlayerController* controller = player_.GetComponent<PlayerController>()) {
		dodgeBase_ = controller->GetDodgeCount();
	}
	counterBase_ = GetCounterSuccessCount();
	lastPlayerPosition_ = GetPlayerPosition();

	// --- ボスの攻撃表は、反撃の練習から動かす（一度動かしたら止めない：攻撃の途中で止めると、空中で固まるため）---
	if (step == TutorialStep::Counter && boss_) {
		AttackTableSystem::SetEnabled(boss_.handle, true);
	}

	// --- 全部できた ---
	if (step == TutorialStep::Finished) {
		Finish();
		return;
	}

	// --- 説明と進みを書く ---
	WriteText(messageText_, messages_[static_cast<size_t>(step)]);
	WriteProgress();
}

// ===== 練習の数を進める =====
void TutorialDirector::UpdateLesson() {
	progress_ = CountProgress();
	if (progress_ >= GetRequired(step_)) {
		isStepCleared_ = true; // できた：「OK!」を見せる
		elapsed_ = 0.0f;
	}
	WriteProgress();
}

// ===== 「OK!」を見せてから次の練習へ =====
void TutorialDirector::UpdateStepClear(float seconds) {
	lastPlayerPosition_ = GetPlayerPosition(); // 「OK!」の間に歩いた分は、次の練習に入れない
	elapsed_ += seconds;
	if (elapsed_ < stepClearSeconds_) {
		return;
	}
	BeginStep(static_cast<TutorialStep>(static_cast<int>(step_) + 1));
}

// ===== 少し待ってから、終わりの画面を出す =====
void TutorialDirector::UpdateFinished(float seconds) {
	if (isEndScreenOpened_) {
		return;
	}
	elapsed_ += seconds;
	if (elapsed_ < finishDelay_) {
		return;
	}
	if (!UIScreen::Open(endScreen_)) {
		LogManager::Warning(std::format("TutorialDirector：終わりの画面を出せません: {}", endScreen_));
	}
	isEndScreenOpened_ = true; // 出せなくても、何度も試さない（警告が毎フレーム出ないように）
}

// ===== 全部できた =====
void TutorialDirector::Finish() {
	WriteText(messageText_, finishedMessage_);
	WriteText(progressText_, "");

	// --- ポーズはもう開かせない（終わりの画面の上にポーズが重ならないように）---
	if (PauseInput* pause = GetComponent<PauseInput>()) {
		pause->SetAllowed(false);
	}
	// --- プレイヤーの操作を止める（照準も消える。着地などの体の動きはそのまま）---
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(false);
	}
	LogManager::Log("TutorialDirector：チュートリアル完了");
}


//=============================================================================
// 数える
//=============================================================================
// ===== 今の練習の数 =====
float TutorialDirector::CountProgress() {
	switch (step_) {
	case TutorialStep::Move:
		return progress_ + CountMoveDistance();
	case TutorialStep::Dodge:
		if (const PlayerController* controller = player_.GetComponent<PlayerController>()) {
			return static_cast<float>(controller->GetDodgeCount() - dodgeBase_);
		}
		return 0.0f;
	case TutorialStep::Shoot:
		return progress_ + static_cast<float>(CountBossHits());
	case TutorialStep::Counter:
		return static_cast<float>(GetCounterSuccessCount() - counterBase_);
	case TutorialStep::Finished:
		break;
	}
	return 0.0f;
}

// ===== 前のフレームから歩いた距離 =====
// 歩いている（Move の状態）間だけ数える。回避ジャンプで進んだ分は入れない
float TutorialDirector::CountMoveDistance() {
	const Vector3 position = GetPlayerPosition();
	const Vector3 moved = position - lastPlayerPosition_;
	lastPlayerPosition_ = position;

	const PlayerController* controller = player_.GetComponent<PlayerController>();
	if (controller == nullptr || controller->GetState() != PlayerState::Move) {
		return 0.0f;
	}
	return std::sqrt(moved.x * moved.x + moved.z * moved.z); // 横だけ（坂を上り下りした高さは入れない）
}

// ===== このフレームに、プレイヤーの攻撃がボスに当たった数 =====
// HitSystem の知らせは、1つの当たりにつき1フレームだけ出る（毎フレーム数えれば、同じ当たりを2回数えない）
int TutorialDirector::CountBossHits() {
	if (!player_ || !boss_) {
		return 0;
	}
	HitSystem::GetHitsDealt(player_.handle, hits_); // 撃った本人（弾の Instigator）がプレイヤーの物
	int count = 0;
	for (const HitInfo& hit : hits_) {
		if (hit.receiver == boss_.handle) {
			++count;
		}
	}
	return count;
}

// ===== Good 以上の反撃の回数 =====
int TutorialDirector::GetCounterSuccessCount() const {
	const JustCounter* counter = player_.GetComponent<JustCounter>();
	if (counter == nullptr) {
		return 0;
	}
	return counter->GetJudgeCount(CounterJudge::Just) + counter->GetJudgeCount(CounterJudge::Great) + counter->GetJudgeCount(CounterJudge::Good);
}

// ===== その練習で「できた」にする数 =====
float TutorialDirector::GetRequired(TutorialStep step) const {
	switch (step) {
	case TutorialStep::Move:
		return moveDistance_;
	case TutorialStep::Dodge:
		return static_cast<float>(dodgeCount_);
	case TutorialStep::Shoot:
		return static_cast<float>(shootHitCount_);
	case TutorialStep::Counter:
		return static_cast<float>(counterCount_);
	case TutorialStep::Finished:
		break;
	}
	return 0.0f;
}

// ===== プレイヤーの位置 =====
Vector3 TutorialDirector::GetPlayerPosition() const {
	const TransformComponent* transform = player_.GetComponent<TransformComponent>();
	return (transform != nullptr) ? GetWorldPosition(*transform) : Vector3{0.0f, 0.0f, 0.0f};
}


//=============================================================================
// 文字
//=============================================================================
// ===== 進みを書く =====
void TutorialDirector::WriteProgress() {
	if (isStepCleared_) {
		WriteText(progressText_, clearText_);
		return;
	}
	const float required = GetRequired(step_);
	if (step_ == TutorialStep::Move) {
		// 歩いた距離は m の整数で（届くまでは切り捨て。required より大きく見せない）
		WriteText(progressText_, std::format("{:.0f} / {:.0f} m", std::floor((std::min)(progress_, required)), required));
		return;
	}
	WriteText(progressText_, std::format("{} / {}", static_cast<int>(progress_), static_cast<int>(required)));
}

// ===== Text の文字を書く =====
void TutorialDirector::WriteText(const GameObject& target, std::string_view text) {
	if (TextComponent* component = target.GetComponent<TextComponent>()) {
		component->text = text;
	}
}


//=============================================================================
// Inspector
//=============================================================================
void TutorialDirector::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("プレイヤー（PlayerController・JustCounter から、回避と反撃の回数を読む）"));
	ui.Field("Boss###boss", boss_, Tip("ボス（撃つ的。反撃の練習から攻撃表を動かす。シーンでは Attack Table の Enabled を外しておく）"));
	ui.Field("Message Text###messageText", messageText_, Tip("説明を書く Text"));
	ui.Field("Progress Text###progressText", progressText_, Tip("進み（「3 / 5」・「OK!」）を書く Text"));
	ui.Separator("Required");
	ui.Field("Move Distance###moveDistance", moveDistance_, AtLeast(0.0f).Tip("歩く練習：この距離（m）歩いたらできた（回避ジャンプで進んだ分は入れない）"));
	ui.Field("Dodge Count###dodgeCount", dodgeCount_, AtLeast(0.0f).Tip("回避の練習：この回数跳んだらできた"));
	ui.Field("Shoot Hit Count###shootHitCount", shootHitCount_, AtLeast(0.0f).Tip("撃つ練習：ボスにこの数当てたらできた"));
	ui.Field("Counter Count###counterCount", counterCount_, AtLeast(0.0f).Tip("反撃の練習：Good 以上でこの回数反撃したらできた（Miss は数えない）"));
	ui.Separator("Messages");
	ui.Field("Move Message###moveMessage", messages_[0], Tip("歩く練習の説明"));
	ui.Field("Dodge Message###dodgeMessage", messages_[1], Tip("回避の練習の説明"));
	ui.Field("Shoot Message###shootMessage", messages_[2], Tip("撃つ練習の説明"));
	ui.Field("Counter Message###counterMessage", messages_[3], Tip("反撃の練習の説明"));
	ui.Field("Finished Message###finishedMessage", finishedMessage_, Tip("全部できたときの説明"));
	ui.Field("Clear Text###clearText", clearText_, Tip("1つできたときに、進みの所に出す文字"));
	ui.Separator("Timing");
	ui.Field("Step Clear Seconds###stepClearSeconds", stepClearSeconds_, AtLeast(0.0f).Tip("「OK!」を見せてから次の練習へ移るまでの秒（止めない時間）"));
	ui.Field("Finish Delay###finishDelay", finishDelay_, AtLeast(0.0f).Tip("全部できてから、終わりの画面を出すまでの秒（止めない時間）"));
	ui.Separator("Screens");
	ui.Field("End Screen###endScreen", endScreen_, Tip("終わりの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）"));
}
```

---

## パート F：VS のプロジェクト

ソリューション エクスプローラーで「既存の項目を追加」（入れ忘れるとリンクエラー・SCRIPT が登録されない）：

- `Source\Scripts\Combat\NonLethal.h / .cpp`
- `Source\Scripts\Tutorial\TutorialDirector.h / .cpp`（エクスプローラーで `Tutorial` のフォルダを先に作る）

ここでビルドする（Debug・Release）。

---

## パート G：`resources/ui/TutorialEnd.uiscreen`（終わりの画面）

`Clear.uiscreen` と同じ形で、見出しを `TUTORIAL CLEAR` にし、項目の一番上に **Next**（Label「Boss Battle」・Y 80）を足した物。一番上の InGameMenu の **Next Scene** は `GameScene`。下の JSON をそのままファイルにしてよい（エディタの Edit UI Screen で開けば同じ物が見える）。

| 画面 | Pause Game | Close On Cancel | 見出し（色） | 項目（Y） |
|---|---|---|---|---|
| `TutorialEnd` | ✔ | — | TUTORIAL CLEAR（1, 0.85, 0.2） | Next（Boss Battle）80・Retry 0・Title -80 |

```json
{
	"version": 5,
	"entities": [
		{
			"id": 5410000000000000001,
			"name": "TutorialEnd",
			"parent": 0,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"UI Screen": {
					"pauseGame": true,
					"showTimeline": "",
					"showMotion": "Slide",
					"showSide": "Bottom",
					"showDistance": 60.0,
					"showWithFade": true,
					"showDuration": 0.3,
					"showEase": "OutCubic",
					"showStagger": 0.05,
					"hideTimeline": "",
					"hideMotion": "Fade",
					"hideDuration": 0.15,
					"hideEase": "Linear",
					"hideStagger": 0.0
				},
				"InGameMenu": {
					"Enabled": true,
					"titleScene": "Title",
					"nextScene": "GameScene",
					"closeOnCancel": false
				}
			}
		},
		{
			"id": 5410000000000000002,
			"name": "Dim",
			"parent": 5410000000000000001,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Vector Shape": {
					"enabled": true,
					"shape": "Rectangle",
					"size": [4000.0, 4000.0],
					"order": 500,
					"color": [0.0, 0.0, 0.0, 0.6]
				},
				"UI Screen Element": {
					"overrideShow": true,
					"showMotion": "Fade",
					"showDuration": 0.2,
					"showEase": "Linear",
					"overrideHide": false,
					"delay": 0.0
				}
			}
		},
		{
			"id": 5410000000000000003,
			"name": "Heading",
			"parent": 5410000000000000001,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 200.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "TUTORIAL CLEAR",
					"fontSize": 72.0,
					"color": [1.0, 0.85, 0.2, 1.0],
					"order": 520,
					"outlineWidth": 4.0,
					"outlineColor": [0.0, 0.0, 0.0, 1.0]
				}
			}
		},
		{
			"id": 5410000000000000004,
			"name": "Items",
			"parent": 5410000000000000001,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				}
			}
		},
		{
			"id": 5410000000000000011,
			"name": "Next",
			"parent": 5410000000000000004,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 80.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Vector Shape": {
					"enabled": true,
					"shape": "RoundedRectangle",
					"size": [320.0, 64.0],
					"order": 510,
					"color": [1.0, 1.0, 1.0, 0.15]
				},
				"UI State": {
					"interactable": true,
					"useMouse": true,
					"startVisible": true,
					"timeMode": "Real",
					"normal": "resources/timelines/MenuItemNormal.timeline",
					"hover": "resources/timelines/MenuItemSelected.timeline",
					"pressed": "",
					"selected": "resources/timelines/MenuItemSelected.timeline",
					"disabled": "",
					"clickAction": "None"
				}
			}
		},
		{
			"id": 5410000000000000012,
			"name": "Label",
			"parent": 5410000000000000011,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "Boss Battle",
					"fontSize": 36.0,
					"color": [1.0, 1.0, 1.0, 1.0],
					"order": 520
				}
			}
		},
		{
			"id": 5410000000000000007,
			"name": "Retry",
			"parent": 5410000000000000004,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Vector Shape": {
					"enabled": true,
					"shape": "RoundedRectangle",
					"size": [320.0, 64.0],
					"order": 510,
					"color": [1.0, 1.0, 1.0, 0.15]
				},
				"UI State": {
					"interactable": true,
					"useMouse": true,
					"startVisible": true,
					"timeMode": "Real",
					"normal": "resources/timelines/MenuItemNormal.timeline",
					"hover": "resources/timelines/MenuItemSelected.timeline",
					"pressed": "",
					"selected": "resources/timelines/MenuItemSelected.timeline",
					"disabled": "",
					"clickAction": "None"
				}
			}
		},
		{
			"id": 5410000000000000008,
			"name": "Label",
			"parent": 5410000000000000007,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "Retry",
					"fontSize": 36.0,
					"color": [1.0, 1.0, 1.0, 1.0],
					"order": 520
				}
			}
		},
		{
			"id": 5410000000000000009,
			"name": "Title",
			"parent": 5410000000000000004,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, -80.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Vector Shape": {
					"enabled": true,
					"shape": "RoundedRectangle",
					"size": [320.0, 64.0],
					"order": 510,
					"color": [1.0, 1.0, 1.0, 0.15]
				},
				"UI State": {
					"interactable": true,
					"useMouse": true,
					"startVisible": true,
					"timeMode": "Real",
					"normal": "resources/timelines/MenuItemNormal.timeline",
					"hover": "resources/timelines/MenuItemSelected.timeline",
					"pressed": "",
					"selected": "resources/timelines/MenuItemSelected.timeline",
					"disabled": "",
					"clickAction": "None"
				}
			}
		},
		{
			"id": 5410000000000000010,
			"name": "Label",
			"parent": 5410000000000000009,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "Title",
					"fontSize": 36.0,
					"color": [1.0, 1.0, 1.0, 1.0],
					"order": 520
				}
			}
		}
	]
}
```

---

## パート H：`resources/scenes/Tutorial.scene.json`（チュートリアルのシーン）

### 1. GameScene を写す

エクスプローラーで `project/Resources/scenes/GameScene.scene.json` を写して、名前を **`Tutorial.scene.json`** にする（タイトルの Tutorial Scene の初めの値が `Tutorial`）。エディタで `Tutorial` のシーンを開き、下の 2〜5 を Inspector で直して保存する。

### 2. Battle を消す

Hierarchy の **Battle**（BattleDirector・PauseInput）を消す。チュートリアルでは勝ち負けを決めない（代わりに 5 の Tutorial を置く）。

### 3. Boss

- **Attack Table** の **Enabled** を外す（反撃の練習から TutorialDirector が動かす）。
- Add Component → Script → **NonLethal**（Min Health 1）。

### 4. Player（Prefab から置いた物）

- Add Component → Script → **NonLethal**（Min Health 1）。Prefab には Apply しない（シーンの上書きとして残る。GameScene のプレイヤーは倒れる）。

### 5. 足す Entity（3つ。どれも一番上に置く）

| Entity | 付ける物 | 値 |
|---|---|---|
| **Tutorial** | Script **TutorialDirector** | Player：`Player`・Boss：`Boss`・Message Text：`Tutorial Message`・Progress Text：`Tutorial Progress`（ほかは初めの値） |
| 〃 | Script **PauseInput** | Pause Screen `Pause`。**TutorialDirector と同じ Entity に付ける**（全部できたら、TutorialDirector が GetComponent で見つけて止める） |
| **Tutorial Message** | Text | 位置 (0, 300)・Font Size 32・白・Anchor Center・Pivot (0.5, 0.5)・Order 200・Outline Width 4（黒）。文字は何でもよい（Start で書き換わる） |
| **Tutorial Progress** | Text | 位置 (0, 255)・Font Size 28・色 (1, 0.85, 0.2)・ほかは Tutorial Message と同じ |

Order 200 は、照準（100）より上・ポーズや終わりの画面（500〜）より下。

### （JSON で書くなら）

2〜5 を、写した `Tutorial.scene.json` に直接書いてもよい（確かめたのはこの形）。

- Player の `"JustCounter": {…}` の後ろ：

```json
				"NonLethal": {
					"Enabled": true,
					"minHealth": 1.0
				}
```

- Boss の `"Attack Table"` の `"enabled"` を `false` にし、`"BossCat": {…},` の後ろに：

```json
				"NonLethal": {
					"Enabled": true,
					"minHealth": 1.0
				},
```

- Battle（`5300000000000000001`）の項目を、次の3つに置き換える：

```json
		{
			"id": 5400000000000000001,
			"name": "Tutorial",
			"parent": 0,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"TutorialDirector": {
					"Enabled": true,
					"player": 18404052429168653556,
					"boss": 11760217611290104191,
					"messageText": 5400000000000000002,
					"progressText": 5400000000000000003
				},
				"PauseInput": {
					"Enabled": true,
					"pauseScreen": "Pause"
				}
			}
		},
		{
			"id": 5400000000000000002,
			"name": "Tutorial Message",
			"parent": 0,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 300.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "Message",
					"fontSize": 32.0,
					"color": [1.0, 1.0, 1.0, 1.0],
					"anchor": "Center",
					"pivot": [0.5, 0.5],
					"order": 200,
					"outlineWidth": 4.0,
					"outlineColor": [0.0, 0.0, 0.0, 1.0]
				}
			}
		},
		{
			"id": 5400000000000000003,
			"name": "Tutorial Progress",
			"parent": 0,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 255.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "0 / 0",
					"fontSize": 28.0,
					"color": [1.0, 0.85, 0.2, 1.0],
					"anchor": "Center",
					"pivot": [0.5, 0.5],
					"order": 200,
					"outlineWidth": 4.0,
					"outlineColor": [0.0, 0.0, 0.0, 1.0]
				}
			}
		}
```

---

## 確かめたこと（作業用コピー）

- Debug・Release・Development のビルド（このファイルのコードと同じ物。足した所に警告なし。PlayerSettings.cpp の C4244 は前から）。
- Release で `Tutorial` のシーンから始め、仮のコード（この md には入れていない。環境変数で入力の代わりをする）で次を動かした：
  - 始め：上に「WASD・左スティックで歩こう」「0 / 6 m」（日本語も出る）。
  - 前へ歩かせ続ける → 6 m で OK! → 「Space・A で回避ジャンプ」→ 回避を続ける → 3 回で OK! → 撃つ練習へ。
  - 撃ち続ける（ボスを近くに置いた仮のシーン）→ ボスに 1 発当たるごとに 1 増える（HP 2 ずつ減るのと同じ数）→ 10 で OK! → 反撃の練習へ移り、ボスが歩いて来て攻撃し始める。
  - 反撃の練習でよけずに 30 秒打たれ続ける → プレイヤーの HP は 5 → 1 で止まり、倒れない（照準も出たまま＝Down になっていない）。
  - 自動でジャスト回避・輪に合わせて押す → Just → 1 / 1 で OK! → 「チュートリアル完了！」→ 1.5 秒後に TUTORIAL CLEAR の画面（Boss Battle が選ばれている・照準は消えている）。

## 確かめていないこと

- 本物のキー・マウス・パッドで遊んだとき（特に、撃つ練習で照準をボスへ向けるまでの分かりやすさ）。
- TutorialEnd の画面で **Boss Battle** を決めたとき（`OpenScene("GameScene")`。Title・Retry と同じ道なので動くはず）。タイトルの Tutorial から開くとき。
- エディタ（Debug）で `Tutorial` のシーンを開いたときの Inspector の見え方。

## 気づいたこと

- 仮のコードで前へ歩かせ続けたら、プレイヤーが床の外へ出て、画面から居なくなった。GameScene も同じ床なので、床の端の壁（または落ちたら戻す）は、ボス戦の方でも要るかもしれない。

## 後で

- 説明の文字を、今使っている入力（キーボード・マウスか、パッドか）に合わせて片方だけ出す（今は「Space・A」のように両方書いている）。
- 戦いの記録（クリアタイム・ジャストの回数）を BattleDirector に足す。ジャストの回数は、ここで足した `JustCounter::GetJudgeCount` を読めばよい。
