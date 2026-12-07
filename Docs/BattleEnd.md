# ボス戦の終わり（クリア・ゲームオーバー）とポーズ（写経用・2026-12-05）

参考：
- エンジン：`HTTEngine/project/HTTEngine/UI/UIScreen.h`（`Open`・`CloseContaining`。画面は `resources/ui/〇〇.uiscreen`）・`Components/UI/UIScreenComponent.h`（Pause Game・Show/Hide の Motion・UI Screen Element）・`Time/EngineTime.h`（`SetGameTimeScale`・`GetRealDeltaTime`・`IsGamePaused`）・`Components/Combat/HealthComponent.h`（`IsDefeated`）・`Input/InputManager.h`（`SetCursorVisible`・`SetCursorConfined`）・`Scene/SceneTransition.h`（`LoadScene`・`ReloadScene`）・`Scene/SceneManager.cpp`（ポーズ中は、開いている画面の中の Script だけ呼ぶ）
- 前の段階：[Title.md](Title.md)（MenuBase・TitleMenu・UI の Action）・[JustCounter.md](JustCounter.md)（スローを覚えて戻す形）

---

## 0. 決めたこと

| 何 | 決めたこと | なぜ |
|---|---|---|
| 画面の分け方 | **クリアとゲームオーバーで別のファイル**（`Clear.uiscreen`・`GameOver.uiscreen`）。ポーズは `Pause.uiscreen` | 見た目・出し方を別々に作れる |
| 画面の中身 | 見出し（CLEAR / GAME OVER / PAUSE）＋項目。クリア・ゲームオーバーは Retry・Title、ポーズは Resume・Retry・Title | 記録（タイム・ジャストの回数）は後で BattleDirector に足す |
| 終わりの演出 | 決まった瞬間に**スロー → 普通の速さに戻して倒れるアニメを見せる → 決めた秒の後に画面** | 秒とスローの速さは Inspector で変える |
| ポーズ | この md に入れる。`Pause`（Esc・Start）で開き、Resume・戻る（Esc・B）・もう一度 Pause で閉じる | 終わりの画面と同じ UI Screen ＋ MenuBase の作り |

責務（どこに何を書くか）：

| 誰 | 何をする | 何をしない |
|---|---|---|
| `BattleDirector`（新・`Scripts/Battle`） | Player と Boss の Health を見て、勝ち負けを1回だけ決める。スロー・待つ・結果の画面を出す。ポーズを止める | 体の動き（倒れるアニメは PlayerController・BossCat のまま）、画面の中の選ぶ・決める |
| `PauseInput`（新・`Scripts/UI`） | Pause を押したらポーズ画面を開く | 閉じる（ポーズ中はゲームの Script が呼ばれないので、画面の中の InGameMenu が閉じる） |
| `InGameMenu`（新・`Scripts/UI`。MenuBase の派生） | 画面の中の項目：Resume（閉じる）・Retry（やり直す）・Title（タイトルへ） | いつ画面を出すか |
| `MenuBase`（変） | メニューが有効な間、マウスのカーソルを出す（照準が隠して閉じ込めていても、メニューはマウスで選べる）。シーンを替える道具を、派生クラスで使えるようにする | — |

**エンジンは変えない**（全部ゲームのファイルとデータ）。PlayerController・BossCat・JustCounter も変えない。

### 気をつけたこと

- **スローは「覚えて戻す」**：JustCounter と同じく、スローにする前の速さを覚えておいて戻す。勝ち負けは反撃の輪の間には決まらない（輪の間プレイヤーは無敵、ボスを倒す弾は輪が終わってから撃つ）ので、2つのスローは重ならない。
- **秒は止めない時間（`GetRealDeltaTime`）**：スローにしても、画面が出るまでの秒が伸びない。ポーズ中は Update が呼ばれないので進まない。
- **カーソル**：照準（AimReticle・PlayerAim）はカーソルを隠して閉じ込めるが、ポーズ中は照準の Script が呼ばれない。だからメニューの側（MenuBase の OnEnable）でカーソルを出し、OnDisable（画面が消えるとき）で前の頼みに戻す。
- **ポーズの開け閉めが重ならない**：Esc は Pause（開く・Gameplay）と UICancel（戻る・UI）の両方。開いたフレームはメニューがまだ無く、メニューは最初の1フレームは入力を受けない。閉じた後は消える動きの間 `UIScreen::Open` が false を返すので、すぐ開き直さない。
- **終わった後はポーズしない**：BattleDirector が勝ち負けを決めた瞬間に `PauseInput::SetAllowed(false)`（同じ Entity に付ける）。

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Parameters/Input/InputActions.json` | 変 | Action の `Pause` を足す |
| B | `Source/Scripts/Settings/InputActionNames.h` | 変 | A の名前（1行） |
| C | `Source/Scripts/UI/MenuBase.h / .cpp` | 変（全部差し替え） | カーソルを出す・戻す、戻るの判定を派生で足せる、シーンを替える道具 |
| D | `Source/Scripts/UI/TitleMenu.h / .cpp` | 変 | 自分の OpenScene を消して、MenuBase の物を使う |
| E | `Source/Scripts/UI/InGameMenu.h / .cpp` | 新 | ポーズ・クリア・ゲームオーバーの画面のメニュー |
| F | `Source/Scripts/UI/PauseInput.h / .cpp` | 新 | Pause でポーズ画面を開く |
| G | `Source/Scripts/Battle/BattleDirector.h / .cpp` | 新（新しいフォルダ） | 勝ち負け・終わりの演出・結果の画面 |
| H | VS のプロジェクト | — | E・F・G のファイルを入れる |
| I | `resources/ui/` に画面を3つ | 新 | Pause・Clear・GameOver |
| J | エディタ：`GameScene` | 変 | Battle の Entity（BattleDirector・PauseInput） |

**写す順番**：A → B → C → D → E → F → G → H（ビルド）→ I → J。

---

## パート A：`Parameters/Input/InputActions.json`（1つ足す）

`AimStick` の `}` の後ろ（`UIUp` の前）に、下の1つを足す（後ろに `,`）。
エディタの Settings → Project → Input から足してもよい（同じ物になる）。

```json
        {
            "name": "Pause",
            "label": "ポーズ",
            "group": "ゲーム",
            "context": "Gameplay",
            "tooltip": "ポーズ画面を開く（もう一度押すと閉じる）",
            "bindings": [
                "Key.Escape",
                "Pad.Start"
            ]
        },
```

- `context` は `Gameplay`。Esc は `UICancel`（context が `UI`）とも同じキーだが、context が違うのでぶつかりの警告は出ない（開くのは遊んでいる間、戻るのはメニューの中）。

---

## パート B：`Source/Scripts/Settings/InputActionNames.h`（1行足す）

`kAimStick` の下に足す。

```cpp
inline constexpr std::string_view kPause = "Pause";       // ポーズ画面を開く・閉じる（Button。Esc・Start。PauseInput と InGameMenu が読む）
```

---

## パート C：`Source/Scripts/UI/MenuBase.h / .cpp`（全部差し替え）

### 変えたところ

| 何 | 前 | 後 | なぜ |
|---|---|---|---|
| カーソル | 何もしない | `OnEnable` で出して閉じ込めない、`OnDisable` で前の頼みに戻す（両方 `final`） | ポーズ中は照準の Script が呼ばれず、カーソルが隠れたまま・閉じ込めたままになる。マウスで選ぶのはメニューの仕事なので、メニューの側で出す |
| 戻る | `virtual void OnCancel()` | `virtual bool OnCancel()`（true でもう入力を受けない）＋ `virtual bool IsCancelTriggered() const` | ポーズ画面は「戻る」で閉じる（閉じたら二度押ししない）。開いたボタン（Pause・Start）でも閉じたいので、戻るの判定を派生で足せるように |
| シーンを替える | TitleMenu の private | MenuBase の protected static `OpenScene`・`RestartScene` | タイトル・ポーズ・リザルトの3つが使う（同じ物を2回書かない） |

TitleMenu は `OnCancel` を書いていないので、型が変わっても直す所は無い。

### `MenuBase.h`

```cpp
#pragma once
#include <string>
#include <vector>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// メニュー（項目を選んで決める画面）の共通部分
//=============================================================================

/// <summary>
/// メニューの共通部分。これだけでは付けられない（SCRIPT で登録しない。タイトル・リザルト・ポーズが派生する）
/// <para>項目は、子の Items の子（有効な物だけ。Hierarchy の上から順）。何をするかは派生クラスの Decide が、項目の Entity の名前で決める</para>
/// <para>項目には UI State と Vector Shape（マウスの当たりの形）を付ける。選んだ見た目は UI State の Selected・Hover の Timeline で作る</para>
/// <para>キー・パッド：UIUp・UIDown で選ぶ / UISubmit で決める / UICancel で戻る。マウス：乗せると選ぶ・クリックで決める</para>
/// <para>メニューが有効な間は、マウスのカーソルを出して閉じ込めない（照準が隠していても、マウスで選べるように）。無効になったら元の頼みに戻す</para>
/// </summary>
class MenuBase : public Script {
public:
	void OnEnable() final;  // カーソルを出す（前の頼みは覚えておく。派生では書かない）
	void Start() final;     // 入力を受ける準備（派生では書かない。最初に何かするなら OnStart）
	void Update() final;    // 入力 → 選ぶ・決める・戻る（派生では書かない。何をするかは下の virtual で）
	void OnDisable() final; // カーソルを OnEnable の前の頼みに戻す（派生では書かない）
	void Fields(ComponentUI& ui) override;

protected:
	// ===== 派生クラスで書く =====
	// 最初の Update の前に1回（Start の代わり。最初に選ぶ項目を Select で決めるなど）
	virtual void OnStart() {}
	// 決めた。itemName は項目の Entity の名前。true を返すと、もう入力を受けない（幕が閉じる間に二度押ししないように）
	virtual bool Decide(const std::string& itemName) = 0;
	// 戻る（IsCancelTriggered が true のとき）。何もしない画面は書かない。true を返すと、もう入力を受けない（画面を閉じたなど）
	virtual bool OnCancel() { return false; }
	// 戻るを押したか（ふつうは UICancel だけ。ポーズ画面は、開いたボタンでも閉じられるように足す）
	virtual bool IsCancelTriggered() const;

	// ===== 派生クラスから使う =====
	// 選ぶ項目を決める（多すぎる番号は、次の Update で項目の数に収める）
	void Select(int index);
	int GetSelected() const { return selected_; }
	// 幕を閉じてシーンを替える（シーンが無いときは警告を出して false。メニューはそのまま使える）
	static bool OpenScene(const std::string& sceneName);
	// 幕を閉じて、今のシーンを最初からやり直す（替えられたら true）
	static bool RestartScene();

private:
	// 項目の並び（子の Items の、有効な子。Hierarchy の上から順）
	std::vector<Handle<Entity>> CollectItems() const;
	// マウス：乗った項目を選ぶ・クリックした項目を決める（決めたら true）
	bool HandleMouse(const std::vector<Handle<Entity>>& items);
	// キー・パッド：選ぶ・決める・戻る
	void HandleKeys(const std::vector<Handle<Entity>>& items);
	// index の項目を決める
	void TryDecide(const std::vector<Handle<Entity>>& items, int index);

	// ===== 実行中だけの値 =====
	int selected_ = 0;                 // 選んでいる項目（上から 0, 1, …）
	int lastHovered_ = -1;             // 前のフレームにマウスが乗っていた項目（-1：どれにも乗っていない）
	bool isReady_ = false;             // 入力を受けてよい（最初の1フレームは受けない。前の画面の決定ボタンで、そのまま決めないように）
	bool isDecided_ = false;           // もう決めた（もう入力を受けない）
	bool savedCursorVisible_ = true;   // OnEnable の前に頼まれていた「カーソルを出す」（OnDisable で戻す）
	bool savedCursorConfined_ = false; // OnEnable の前に頼まれていた「カーソルを閉じ込める」（OnDisable で戻す）
};
```

### `MenuBase.cpp`

```cpp
#include "MenuBase.h"

#include <algorithm>
#include <format>
#include <iterator>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/ECS/EntityManager.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Scene/SceneManager.h>
#include <HTTEngine/Scene/SceneTransition.h>
#include <HTTEngine/Systems/UI/UIStateSystem.h>

#include "Source/Scripts/Settings/InputActionNames.h"


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 有効になった：カーソルを出す =====
// 照準（AimReticle・PlayerAim）が隠して閉じ込めていても、ポーズ中は照準の Script が動かないので、ここで出す
// 前の頼みを覚えておき、OnDisable で戻す（メニューを閉じたら、照準の頼みのままに戻る）
void MenuBase::OnEnable() {
	savedCursorVisible_ = InputManager::IsCursorVisible();
	savedCursorConfined_ = InputManager::IsCursorConfined();
	InputManager::SetCursorVisible(true);
	InputManager::SetCursorConfined(false);
}

// ===== 始め =====
void MenuBase::Start() {
	isReady_ = false; // 最初の Update では入力を受けない
	isDecided_ = false;
	lastHovered_ = -1;
	OnStart();
}

// ===== 毎フレーム =====
void MenuBase::Update() {
	const std::vector<Handle<Entity>> items = CollectItems();
	if (items.empty()) {
		return;
	}
	selected_ = std::clamp(selected_, 0, static_cast<int>(std::ssize(items)) - 1); // 項目が減ったとき

	// --- 入力を受けるか（最初の1フレーム・決めた後・幕の間は受けない）---
	const bool canInput = isReady_ && !isDecided_ && !SceneTransition::IsBusy();
	isReady_ = true;
	if (canInput && !HandleMouse(items)) {
		HandleKeys(items);
	}

	// --- 見た目：選んでいる項目にだけ Selected の印（UI State が Selected の Timeline を再生する）---
	for (int i = 0; i < static_cast<int>(std::ssize(items)); ++i) {
		UIStateSystem::SetSelected(items[i], i == selected_);
	}
}

// ===== 無効になった・消える：カーソルを元の頼みに戻す =====
void MenuBase::OnDisable() {
	InputManager::SetCursorVisible(savedCursorVisible_);
	InputManager::SetCursorConfined(savedCursorConfined_);
}

// ===== Inspector =====
void MenuBase::Fields(ComponentUI& ui) {
	ui.Label("子の Items の子が項目（有効な物だけ。上から順）。項目には UI State と Vector Shape（マウスの当たり）を付ける");
	ui.Label("選んだ見た目は、項目の UI State の Selected と Hover に同じ Timeline を入れて作る");
}


//=============================================================================
// 入力
//=============================================================================
// ===== マウス =====
bool MenuBase::HandleMouse(const std::vector<Handle<Entity>>& items) {
	int hovered = -1;
	for (int i = 0; i < static_cast<int>(std::ssize(items)); ++i) {
		// --- クリックした項目を決める（クリックは UI State が、上で押して上で離したのを見ている）---
		if (UIStateSystem::IsClicked(items[i])) {
			selected_ = i;
			TryDecide(items, i);
			return true;
		}
		const UIElementState state = UIStateSystem::GetState(items[i]);
		if (state == UIElementState::Hover || state == UIElementState::Pressed) {
			hovered = i;
		}
	}
	// --- 乗った項目を選ぶ（乗る項目が変わったときだけ。止まったマウスが、キーで選んだ所を取り戻さないように）---
	if (hovered >= 0 && hovered != lastHovered_) {
		selected_ = hovered;
	}
	lastHovered_ = hovered;
	return false;
}

// ===== キー・パッド =====
void MenuBase::HandleKeys(const std::vector<Handle<Entity>>& items) {
	const int count = static_cast<int>(std::ssize(items));
	// --- 選ぶ：端から反対の端へ回る（% は負の数だと負になるので、count を足してから割る）---
	if (GameInput::IsTriggered(InputActionNames::kUIUp)) {
		selected_ = (selected_ - 1 + count) % count;
	}
	if (GameInput::IsTriggered(InputActionNames::kUIDown)) {
		selected_ = (selected_ + 1) % count;
	}
	// --- 決める・戻る ---
	if (GameInput::IsTriggered(InputActionNames::kUISubmit)) {
		TryDecide(items, selected_);
	} else if (IsCancelTriggered() && OnCancel()) {
		isDecided_ = true; // 閉じた（もう入力を受けない）
	}
}

// ===== 戻るを押したか =====
bool MenuBase::IsCancelTriggered() const { return GameInput::IsTriggered(InputActionNames::kUICancel); }


//=============================================================================
// 決める・項目
//=============================================================================
// ===== 決める =====
void MenuBase::TryDecide(const std::vector<Handle<Entity>>& items, int index) {
	const Entity* item = EntityManager::Get(items[index]);
	if (item != nullptr && Decide(item->name)) {
		isDecided_ = true;
	}
}

// ===== 選ぶ項目を決める =====
void MenuBase::Select(int index) { selected_ = (std::max)(index, 0); }

// ===== 項目の並び =====
std::vector<Handle<Entity>> MenuBase::CollectItems() const {
	std::vector<Handle<Entity>> children;
	std::vector<Handle<Entity>> items;
	if (const GameObject list = gameObject.FindChild("Items")) {
		EntityManager::GetChildren(list.handle, children);
	}
	// 有効な子だけ（SetActive(false) にした項目は選べない。余裕ができたら足す Settings など）
	for (const Handle<Entity> child : children) {
		if (EntityManager::IsActiveInHierarchy(child)) {
			items.push_back(child);
		}
	}
	return items;
}


//=============================================================================
// シーンを替える（派生クラスから使う）
//=============================================================================
// ===== 別のシーンへ =====
bool MenuBase::OpenScene(const std::string& sceneName) {
	if (!SceneManager::HasScene(sceneName)) {
		LogManager::Warning(std::format("メニュー：シーンがありません: {}", sceneName));
		return false; // まだ作っていない（チュートリアルなど）。メニューはそのまま使える
	}
	return SceneTransition::LoadScene(sceneName);
}

// ===== 今のシーンをやり直す =====
bool MenuBase::RestartScene() { return SceneTransition::ReloadScene(); }
```

---

## パート D：`Source/Scripts/UI/TitleMenu.h / .cpp`（消すだけ）

### `TitleMenu.h`

前：

```cpp
	static bool OpenScene(const std::string& sceneName); // 幕を閉じてシーンを替える（替えられたら true）
	static bool QuitGame();                              // ゲームを終わる（エディタでは終わらないので false）
```

後（`OpenScene` は MenuBase の物を使う）：

```cpp
	static bool QuitGame(); // ゲームを終わる（エディタでは終わらないので false）
```

### `TitleMenu.cpp`

1. include の `SceneManager.h`・`SceneTransition.h` の2行を消す（MenuBase.cpp に移った）。

前：

```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Engine.h>
#include <HTTEngine/Scene/SceneManager.h>
#include <HTTEngine/Scene/SceneTransition.h>
```

後：

```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Engine.h>
```

2. `// ===== シーンを替える =====` から `TitleMenu::OpenScene` の `}` までを全部消す（`Decide` の中の `OpenScene(...)` はそのまま。MenuBase の物が呼ばれる）。警告の文字は「TitleMenu：」から「メニュー：」に変わる。

---

## パート E：`Source/Scripts/UI/InGameMenu.h / .cpp`（新しいファイル）

### しくみ

- 画面のファイル（`.uiscreen`）の**一番上の Entity** に付ける。項目は、その子の `Items` の子（MenuBase と同じ）。
- 項目の名前で分ける：`Resume`（この画面を閉じる）・`Retry`（シーンを最初から）・`Title`（タイトルへ）。画面ごとに、要る項目だけ置く（クリアに Resume は置かない）。
- **Close On Cancel**：ポーズ画面だけ入れる。戻る（Esc・B）と Pause（Esc・Start）で閉じる。クリア・ゲームオーバーは入れない（戻るで閉じると、戦いが終わったのに続きが動いてしまう）。
- 閉じるのは `UIScreen::CloseContaining(自分)`：自分の入っている画面を閉じる（画面の名前を書かなくてよい）。

### `InGameMenu.h`

```cpp
#pragma once
#include <string>

#include "MenuBase.h"

//=============================================================================
// ゲーム中に出す画面のメニュー（ポーズ・クリア・ゲームオーバー）
//=============================================================================

/// <summary>
/// ゲーム中に出す画面（UI Screen）のメニュー。画面のファイルの一番上の Entity に付ける
/// <para>項目の名前：Resume（画面を閉じて続ける）・Retry（シーンを最初から）・Title（タイトルへ）。画面ごとに、要る項目だけ Items の子に置く</para>
/// <para>Close On Cancel を入れた画面（ポーズ）は、UICancel・Pause でも閉じる。クリア・ゲームオーバーは閉じない（入れない）</para>
/// </summary>
class InGameMenu : public MenuBase {
public:
	void Fields(ComponentUI& ui) override;

protected:
	bool Decide(const std::string& itemName) override;
	bool OnCancel() override;
	bool IsCancelTriggered() const override;

private:
	bool CloseScreen(); // この Script が入っている画面を閉じる（閉じられたら true）

	// ===== Inspector で変える値 =====
	std::string titleScene_ = "Title"; // Title の項目で開くシーンの名前
	bool closeOnCancel_ = false;       // 戻る（UICancel）・Pause を押すと、この画面を閉じる（ポーズ画面だけ入れる）
};
```

### `InGameMenu.cpp`

```cpp
#include "InGameMenu.h"

#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(InGameMenu, "UI");

namespace {
// --- 項目の Entity の名前（画面の Items の子の名前と同じにする）---
constexpr std::string_view kItemResume = "Resume"; // 画面を閉じて続ける（ポーズ）
constexpr std::string_view kItemRetry = "Retry";   // シーンを最初からやり直す
constexpr std::string_view kItemTitle = "Title";   // タイトルへ戻る
} // namespace


//=============================================================================
// 決める・戻る
//=============================================================================
// ===== 決める =====
bool InGameMenu::Decide(const std::string& itemName) {
	if (itemName == kItemResume) {
		return CloseScreen();
	}
	if (itemName == kItemRetry) {
		return RestartScene();
	}
	if (itemName == kItemTitle) {
		return OpenScene(titleScene_);
	}
	LogManager::Warning(std::format("InGameMenu：知らない項目の名前です（Resume・Retry・Title のどれかにする）: {}", itemName));
	return false;
}

// ===== 戻る：Close On Cancel の画面だけ閉じる =====
bool InGameMenu::OnCancel() { return closeOnCancel_ && CloseScreen(); }

// ===== 戻るを押したか：ポーズ画面は、開いたボタン（Pause）でも閉じる =====
bool InGameMenu::IsCancelTriggered() const {
	if (closeOnCancel_ && GameInput::IsTriggered(InputActionNames::kPause)) {
		return true;
	}
	return MenuBase::IsCancelTriggered();
}

// ===== この画面を閉じる =====
// 閉じ始めるとゲームが動き出し（Pause Game の画面）、消し方の動きが終わると Entity ごと消える
bool InGameMenu::CloseScreen() { return UIScreen::CloseContaining(gameObject.handle); }


//=============================================================================
// Inspector
//=============================================================================
void InGameMenu::Fields(ComponentUI& ui) {
	MenuBase::Fields(ui);
	ui.Label("項目の名前：Resume・Retry・Title（この名前で、何をするか分ける。画面ごとに要る物だけ置く）");
	ui.Field("Title Scene###titleScene", titleScene_, Tip("Title の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Close On Cancel###closeOnCancel", closeOnCancel_, Tip("戻る（Esc・B）・Pause（Esc・Start）でこの画面を閉じる。ポーズ画面だけ入れる"));
}
```

---

## パート F：`Source/Scripts/UI/PauseInput.h / .cpp`（新しいファイル）

### しくみ

- ポーズできるシーンに1つ置く（今は GameScene の Battle の Entity。チュートリアルを作ったら、そこにも置く）。
- 開くだけ。**閉じるのは画面の中の InGameMenu**：ポーズ中は、開いている画面の中の Script しか呼ばれない（`SceneManager::Update`）ので、ここの Update は止まっている。
- `SetAllowed(false)` の間は開かない（BattleDirector が、勝ち負けが決まったら呼ぶ）。

### `PauseInput.h`

```cpp
#pragma once
#include <string>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// Pause を押したらポーズ画面を開く
//=============================================================================

/// <summary>
/// Pause（Esc・Start）を押したら、ポーズ画面（UI Screen）を開く。ポーズできるシーンに1つ置く
/// <para>閉じるのは画面の中の InGameMenu（ポーズ中はゲームの Script が呼ばれないので、ここでは閉じない）</para>
/// <para>戦いが終わった後など、開かせたくない間は SetAllowed(false)。ほかの画面がゲームを止めている間・幕の間も開かない</para>
/// </summary>
class PauseInput : public Script {
public:
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ポーズ画面を開いてよいか（BattleDirector が、勝ち負けが決まったら false にする）
	void SetAllowed(bool isAllowed) { isAllowed_ = isAllowed; }
	bool IsAllowed() const { return isAllowed_; }

private:
	// ===== Inspector で変える値 =====
	std::string pauseScreen_ = "Pause"; // 開く画面の名前（resources/ui/〇〇.uiscreen の 〇〇）

	// ===== 実行中だけの値 =====
	bool isAllowed_ = true; // ポーズ画面を開いてよいか
};
```

### `PauseInput.cpp`

```cpp
#include "PauseInput.h"

#include <HTTEngine/Scene/SceneTransition.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(PauseInput, "UI");


//=============================================================================
// 更新
//=============================================================================
void PauseInput::Update() {
	// --- 早期リターン ---
	if (!isAllowed_ || Time::IsGamePaused() || SceneTransition::IsBusy()) {
		return; // 開かせない間・ほかの画面が止めている（ここはふつう呼ばれない）・幕の間
	}
	if (!GameInput::IsTriggered(InputActionNames::kPause)) {
		return;
	}
	UIScreen::Open(pauseScreen_); // もう出ている・消している途中なら、何もしない（false が返るだけ）
}


//=============================================================================
// Inspector
//=============================================================================
void PauseInput::Fields(ComponentUI& ui) {
	ui.Field("Pause Screen###pauseScreen", pauseScreen_, Tip("Pause（Esc・Start）で開く画面の名前（resources/ui/〇〇.uiscreen の 〇〇）。画面の一番上に InGameMenu（Close On Cancel を入れる）を付ける"));
}
```

---

## パート G：`Source/Scripts/Battle/BattleDirector.h / .cpp`（新しいファイル・新しいフォルダ）

### しくみ

```
Fighting ──（Boss か Player の Health が 0）──▶ Finishing ──（Clear Delay / Game Over Delay の秒）──▶ Result
              ・ポーズを止める                     ・Slow Seconds の間スロー             ・結果の画面を出す
              ・スローにする                       ・過ぎたら速さを戻す
```

- 勝ち負けは **Health の `IsDefeated()`** で見る（ボスの攻撃表の Defeated・PlayerController の Down と同じ元）。同じフレームに両方倒れたら、ボスを倒した方（クリア）。
- 秒は止めない時間で数える。Delay は「決まった瞬間から」の秒で、Slow Seconds も中に入る。
  - 初めの値：Slow 0.3 倍を 1 秒 → ボスの Down（2 秒）は 0.3 秒ぶん進んで、残り 1.7 秒を普通の速さで → 2.7 秒で倒れきる → **Clear Delay 3.0**。
  - プレイヤーの Down（1.33 秒）は同じ数え方で 2.03 秒で倒れきる → **Game Over Delay 2.5**。
- 戦いの記録（タイム・ジャストの回数など）を足すときは、ここに置いて結果の画面へ渡す。

### `BattleDirector.h`

```cpp
#pragma once
#include <string>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// ボス戦の流れ（勝ち負けを決める → 終わりの演出 → 画面を出す）
//=============================================================================

// ===== 戦いの結果 =====
enum class BattleResult {
	None,     // まだ戦っている
	Clear,    // ボスを倒した
	GameOver, // プレイヤーが倒れた
};

// ===== 戦いの段階 =====
enum class BattlePhase {
	Fighting,  // 戦っている（勝ち負けを見る）
	Finishing, // 勝ち負けが決まった（スロー → 倒れるアニメを見せている）
	Result,    // 結果の画面を出した
};

/// <summary>
/// ボス戦の流れ。シーンに1つ置く（Player と Boss を Inspector で指す）
/// <para>Player と Boss の Health を見て、先に倒れた方で勝ち負けを1回だけ決める（同じフレームならボスを倒した方＝勝ち）</para>
/// <para>決まったら：ポーズを止める → スロー → 普通の速さに戻して倒れるアニメを見せる → 結果の画面（UI Screen）を出す</para>
/// <para>体の動き（倒れるアニメ）は PlayerController・BossCat、画面の中の選ぶ・決めるは InGameMenu。ここは「いつ・どれを出すか」だけ</para>
/// <para>戦いの記録（タイム・ジャストの回数など）を足すときも、ここに置く</para>
/// </summary>
class BattleDirector : public Script {
public:
	void Update() override;
	void OnDisable() override; // スローの途中で消えたら、速さを戻す
	void Fields(ComponentUI& ui) override;

	BattleResult GetResult() const { return result_; }
	BattlePhase GetPhase() const { return phase_; }

private:
	BattleResult JudgeResult() const;           // 今のフレームの勝ち負け（まだなら None）
	void Finish(BattleResult result);           // 勝ち負けが決まった
	void UpdateFinishing(float seconds);        // スロー → 待つ → 画面を出す
	void EndSlow();                             // スローを戻す（スローの間だけ）
	const std::string& GetResultScreen() const; // 結果ごとの画面の名前

	// ===== Inspector で変える値 =====
	GameObject player_;                       // プレイヤー（Health を見る。倒れたらゲームオーバー）
	GameObject boss_;                         // ボス（Health を見る。倒れたらクリア）
	float slowTimeScale_ = 0.3f;              // 決まった瞬間のスローの速さ（1 で普通）
	float slowSeconds_ = 1.0f;                // スローにしておく秒（止めない時間）
	float clearDelay_ = 3.0f;                 // ボスを倒してから、クリアの画面を出すまでの秒（止めない時間。スローの秒も入る）
	float gameOverDelay_ = 2.5f;              // プレイヤーが倒れてから、ゲームオーバーの画面を出すまでの秒（止めない時間。スローの秒も入る）
	std::string clearScreen_ = "Clear";       // クリアの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）
	std::string gameOverScreen_ = "GameOver"; // ゲームオーバーの画面の名前

	// ===== 実行中だけの値 =====
	BattlePhase phase_ = BattlePhase::Fighting; // 今の段階
	BattleResult result_ = BattleResult::None;  // 決まった結果
	float finishElapsed_ = 0.0f;                // 決まってからの秒（止めない時間）
	bool isSlowing_ = false;                    // スローにしている（戻すのはこの Script）
	float savedTimeScale_ = 1.0f;               // スローにする前のゲームの速さ（戻すときに使う）
};
```

### `BattleDirector.cpp`

```cpp
#include "BattleDirector.h"

#include <format>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/UI/PauseInput.h"

SCRIPT(BattleDirector, "Battle");

namespace {
// ===== 倒れているか（Health が無い・指していないときは、倒れていない扱い）=====
bool IsDefeated(const GameObject& target) {
	const HealthComponent* health = target.GetComponent<HealthComponent>();
	return health != nullptr && health->IsDefeated();
}
} // namespace


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム =====
void BattleDirector::Update() {
	switch (phase_) {
	case BattlePhase::Fighting:
		if (const BattleResult result = JudgeResult(); result != BattleResult::None) {
			Finish(result);
		}
		break;
	case BattlePhase::Finishing:
		UpdateFinishing(Time::GetRealDeltaTime()); // スローの速さで秒が変わらないように、止めない時間で数える（ポーズ中は Update が呼ばれないので進まない）
		break;
	case BattlePhase::Result:
		break;
	}
}

// ===== 無効になった・消える：スローの途中なら戻す =====
void BattleDirector::OnDisable() { EndSlow(); }


//=============================================================================
// 勝ち負け
//=============================================================================
// ===== 今のフレームの勝ち負け =====
BattleResult BattleDirector::JudgeResult() const {
	if (IsDefeated(boss_)) {
		return BattleResult::Clear; // 同じフレームに両方倒れたら、ボスを倒した方を取る
	}
	if (IsDefeated(player_)) {
		return BattleResult::GameOver;
	}
	return BattleResult::None;
}

// ===== 勝ち負けが決まった =====
void BattleDirector::Finish(BattleResult result) {
	result_ = result;
	phase_ = BattlePhase::Finishing;
	finishElapsed_ = 0.0f;

	// --- ポーズはもう開かせない（終わりの演出の間・結果の画面の上にポーズが重ならないように）---
	if (PauseInput* pause = GetComponent<PauseInput>()) {
		pause->SetAllowed(false);
	}

	// --- スロー（前の速さは覚えておき、戻すときに使う）---
	savedTimeScale_ = Time::GetGameTimeScale();
	Time::SetGameTimeScale(slowTimeScale_);
	isSlowing_ = true;
	LogManager::Log(std::format("BattleDirector：{}", result == BattleResult::Clear ? "クリア" : "ゲームオーバー"));
}

// ===== スロー → 待つ → 画面を出す =====
void BattleDirector::UpdateFinishing(float seconds) {
	finishElapsed_ += seconds;
	// --- スローを戻す（倒れるアニメの残りは普通の速さで見せる）---
	if (finishElapsed_ >= slowSeconds_) {
		EndSlow();
	}
	// --- 結果の画面を出す ---
	const float delay = (result_ == BattleResult::Clear) ? clearDelay_ : gameOverDelay_;
	if (finishElapsed_ < delay) {
		return;
	}
	EndSlow(); // Delay を Slow Seconds より短くしたとき
	if (!UIScreen::Open(GetResultScreen())) {
		LogManager::Warning(std::format("BattleDirector：結果の画面を出せません: {}", GetResultScreen()));
	}
	phase_ = BattlePhase::Result; // 出せなくても、何度も試さない（警告が毎フレーム出ないように）
}

// ===== スローを戻す =====
void BattleDirector::EndSlow() {
	if (!isSlowing_) {
		return;
	}
	Time::SetGameTimeScale(savedTimeScale_);
	isSlowing_ = false;
}

// ===== 結果ごとの画面の名前 =====
const std::string& BattleDirector::GetResultScreen() const { return (result_ == BattleResult::Clear) ? clearScreen_ : gameOverScreen_; }


//=============================================================================
// Inspector
//=============================================================================
void BattleDirector::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("プレイヤー（Health を見る。倒れたらゲームオーバー）"));
	ui.Field("Boss###boss", boss_, Tip("ボス（Health を見る。倒れたらクリア）"));
	ui.Separator("Finish");
	ui.Field("Slow Time Scale###slowTimeScale", slowTimeScale_, Range(0.0f, 1.0f).Tip("勝ち負けが決まった瞬間のスローの速さ（1 で普通）"));
	ui.Field("Slow Seconds###slowSeconds", slowSeconds_, AtLeast(0.0f).Tip("スローにしておく秒（止めない時間）。過ぎたら普通の速さに戻して、倒れるアニメの残りを見せる"));
	ui.Field("Clear Delay###clearDelay", clearDelay_, AtLeast(0.0f).Tip("ボスを倒してから、クリアの画面を出すまでの秒（止めない時間。Slow Seconds も入る）。ボスの Down は 2 秒"));
	ui.Field("Game Over Delay###gameOverDelay", gameOverDelay_, AtLeast(0.0f).Tip("プレイヤーが倒れてから、ゲームオーバーの画面を出すまでの秒（止めない時間。Slow Seconds も入る）。プレイヤーの Down は 1.33 秒"));
	ui.Separator("Screens");
	ui.Field("Clear Screen###clearScreen", clearScreen_, Tip("クリアの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）"));
	ui.Field("Game Over Screen###gameOverScreen", gameOverScreen_, Tip("ゲームオーバーの画面の名前"));
}
```

---

## パート H：VS のプロジェクト

ソリューション エクスプローラーで「既存の項目を追加」（入れ忘れるとリンクエラー・SCRIPT が登録されない）：

- `Source\Scripts\UI\InGameMenu.h / .cpp`
- `Source\Scripts\UI\PauseInput.h / .cpp`
- `Source\Scripts\Battle\BattleDirector.h / .cpp`（エクスプローラーで `Battle` のフォルダを先に作る）

ここでビルドする（Debug・Release）。

---

## パート I：画面を3つ作る（`resources/ui/`）

エディタの Project ウィンドウで `resources/ui` のフォルダを作り、Create → UI Screen で作って、Edit UI Screen で中を作る。**下の JSON をそのままファイルにしてもよい**（中身は Prefab と同じ形。エディタで開けば同じ物が見える）。

### 形（3つ共通）

```
Pause（一番上。UI Screen ＋ InGameMenu）
├─ Dim       … 後ろを暗くする（Vector Shape の Rectangle 4000×4000・黒 α0.6・Order 500）。UI Screen Element でフェードだけ
├─ Heading   … 見出し（Text 72・Order 520・縁 4）
└─ Items     … 項目の入れ物（動くときはまとめて1つ）
   ├─ Resume … Vector Shape（角丸 320×64・白 α0.15・Order 510）＋ UI State（タイトルと同じ Timeline）
   │  └─ Label（Text 36・Order 520）
   ├─ Retry
   │  └─ Label
   └─ Title
      └─ Label
```

| 画面 | Pause Game | InGameMenu の Close On Cancel | 見出し（色） | 項目（Y） |
|---|---|---|---|---|
| `Pause` | ✔ | ✔ | PAUSE（白） | Resume 40・Retry -40・Title -120 |
| `Clear` | ✔ | — | CLEAR（1, 0.85, 0.2） | Retry 0・Title -80 |
| `GameOver` | ✔ | — | GAME OVER（1, 0.3, 0.3） | Retry 0・Title -80 |

- UI Screen：Show は Slide（Bottom・60・フェードあり・0.3 秒・OutCubic・Stagger 0.05）、Hide は Fade（0.15 秒・Linear）。
- Order は照準（100）・ジャストの輪と文字（200〜220）より上の 500〜520。
- 項目の UI State の Time Mode は **Real**（ポーズ中も選んだ見た目が動く）。

### `resources/ui/Pause.uiscreen`

```json
{
	"version": 5,
	"entities": [
		{
			"id": 5200000000000000001,
			"name": "Pause",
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
					"closeOnCancel": true
				}
			}
		},
		{
			"id": 5200000000000000002,
			"name": "Dim",
			"parent": 5200000000000000001,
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
			"id": 5200000000000000003,
			"name": "Heading",
			"parent": 5200000000000000001,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 200.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "PAUSE",
					"fontSize": 72.0,
					"color": [1.0, 1.0, 1.0, 1.0],
					"order": 520,
					"outlineWidth": 4.0,
					"outlineColor": [0.0, 0.0, 0.0, 1.0]
				}
			}
		},
		{
			"id": 5200000000000000004,
			"name": "Items",
			"parent": 5200000000000000001,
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
			"id": 5200000000000000005,
			"name": "Resume",
			"parent": 5200000000000000004,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 40.0, 0.0],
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
			"id": 5200000000000000006,
			"name": "Label",
			"parent": 5200000000000000005,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 0.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "Resume",
					"fontSize": 36.0,
					"color": [1.0, 1.0, 1.0, 1.0],
					"order": 520
				}
			}
		},
		{
			"id": 5200000000000000007,
			"name": "Retry",
			"parent": 5200000000000000004,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, -40.0, 0.0],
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
			"id": 5200000000000000008,
			"name": "Label",
			"parent": 5200000000000000007,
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
			"id": 5200000000000000009,
			"name": "Title",
			"parent": 5200000000000000004,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, -120.0, 0.0],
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
			"id": 5200000000000000010,
			"name": "Label",
			"parent": 5200000000000000009,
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

### `resources/ui/Clear.uiscreen`

```json
{
	"version": 5,
	"entities": [
		{
			"id": 5210000000000000001,
			"name": "Clear",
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
					"closeOnCancel": false
				}
			}
		},
		{
			"id": 5210000000000000002,
			"name": "Dim",
			"parent": 5210000000000000001,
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
			"id": 5210000000000000003,
			"name": "Heading",
			"parent": 5210000000000000001,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 200.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "CLEAR",
					"fontSize": 72.0,
					"color": [1.0, 0.85, 0.2, 1.0],
					"order": 520,
					"outlineWidth": 4.0,
					"outlineColor": [0.0, 0.0, 0.0, 1.0]
				}
			}
		},
		{
			"id": 5210000000000000004,
			"name": "Items",
			"parent": 5210000000000000001,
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
			"id": 5210000000000000007,
			"name": "Retry",
			"parent": 5210000000000000004,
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
			"id": 5210000000000000008,
			"name": "Label",
			"parent": 5210000000000000007,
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
			"id": 5210000000000000009,
			"name": "Title",
			"parent": 5210000000000000004,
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
			"id": 5210000000000000010,
			"name": "Label",
			"parent": 5210000000000000009,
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

### `resources/ui/GameOver.uiscreen`

```json
{
	"version": 5,
	"entities": [
		{
			"id": 5220000000000000001,
			"name": "GameOver",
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
					"closeOnCancel": false
				}
			}
		},
		{
			"id": 5220000000000000002,
			"name": "Dim",
			"parent": 5220000000000000001,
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
			"id": 5220000000000000003,
			"name": "Heading",
			"parent": 5220000000000000001,
			"active": true,
			"components": {
				"Transform": {
					"translation": [0.0, 200.0, 0.0],
					"rotation": [0.0, 0.0, 0.0],
					"scale": [1.0, 1.0, 1.0]
				},
				"Text": {
					"enabled": true,
					"text": "GAME OVER",
					"fontSize": 72.0,
					"color": [1.0, 0.3, 0.3, 1.0],
					"order": 520,
					"outlineWidth": 4.0,
					"outlineColor": [0.0, 0.0, 0.0, 1.0]
				}
			}
		},
		{
			"id": 5220000000000000004,
			"name": "Items",
			"parent": 5220000000000000001,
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
			"id": 5220000000000000007,
			"name": "Retry",
			"parent": 5220000000000000004,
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
			"id": 5220000000000000008,
			"name": "Label",
			"parent": 5220000000000000007,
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
			"id": 5220000000000000009,
			"name": "Title",
			"parent": 5220000000000000004,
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
			"id": 5220000000000000010,
			"name": "Label",
			"parent": 5220000000000000009,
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

## パート J：エディタで `GameScene` に Battle を置く

1. Hierarchy で空の Entity を作り、名前を `Battle` にする（位置はどこでもよい）。
2. Add Component → Script → **BattleDirector**：
   - Player：`Player`、Boss：`Boss`（Hierarchy からドラッグ）
   - Slow Time Scale 0.3・Slow Seconds 1・Clear Delay 3・Game Over Delay 2.5・Clear Screen `Clear`・Game Over Screen `GameOver`（初めの値のまま）
3. 同じ Entity に Add Component → Script → **PauseInput**（Pause Screen `Pause` のまま）。**BattleDirector と同じ Entity に付ける**（勝ち負けが決まったら、BattleDirector が GetComponent で見つけて止める）。
4. 保存。

---

## 確かめたこと（作業用コピー）

- Debug・Release・Development のビルド（このファイルのコードと同じ物。足したファイルに警告なし）。
- Release の GameScene で、仮のコード（この md には入れていない）で次を動かした：
  - **ボスの HP を 0 にする** → クリアのスロー → 約 3 秒後に CLEAR の画面が出る（ボスは倒れた姿勢・ゲームは止まる・カーソルは出て閉じ込めない）。
  - **プレイヤーの HP を 0 にする** → GAME OVER の画面が出る。
  - **ポーズ画面を開く** → PAUSE が出てゲームが止まる → Resume で閉じるとゲームが動き出し、画面が消えるときにカーソルが照準の頼み（隠す・閉じ込める）に戻る。
  - クリアの画面で **Retry** → GameScene を最初から読み直す。ゲームオーバーの画面で **Title** → Title のシーンへ。

## 確かめていないこと

- 本物のキー・マウス・パッドで押したとき（Esc・Start で開く、Esc・B・Start で閉じる、マウスで選んでクリック）。
- 仮のコードは HP を直接 0 にしたので、プレイヤーの Down のアニメは流れていない（本当の被弾なら PlayerController が流す）。**Clear Delay・Game Over Delay・Slow の値は、遊んで調整してください。**
- 照準の輪（Aim Reticle。Order 100）が、結果・ポーズの画面の後ろに薄く見える。隠すのは [JustCounter.md](JustCounter.md) の「後で」（照準の UI を隠す）と一緒にやる。
- エディタ（Debug）の Edit UI Screen で3つの画面を開いたときの見た目。

## 後で

- 戦いの記録（クリアタイム・ジャストの回数）を BattleDirector に足して、クリアの画面に出す。
- ポーズ画面の Settings（感度など。PlayerSettings の段階を選ぶ画面）。
- チュートリアルのシーンにも PauseInput を置く。
