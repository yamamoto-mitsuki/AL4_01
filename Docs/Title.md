# タイトル画面（写経用・2026-12-05）

参考：
- エンジン：`HTTEngine/project/HTTEngine/Systems/UI/UIStateSystem.h`（`SetSelected`・`GetState`・`IsClicked`）・`Components/UI/UIStateComponent.h`・`Components/UI/VectorShapeComponent.h`・`Scene/SceneTransition.h`・`Scene/SceneManager.h`（`HasScene`）・`Input/Action/GameInput.h`・`Input/Action/InputActionMap.h`（Button に軸を割り当てたときの読み方）・`Engine.h`（`GetWindowManager`）
- 前の設計（別のゲーム）：[OutGame.md](OutGame.md) の 3章 MenuBase。**今回はマウスの当たりと選んだ見た目を、エンジンの UI State に任せる**ので、そこは使わない

---

## 0. 決めたこと

| 何 | 決めたこと | なぜ |
|---|---|---|
| 画面の流れ | 起動 → **Title シーン** → Tutorial（チュートリアルのシーン）／GameStart（`GameScene`＝ボス戦）／Quit | 期限があるので、ステージ選択などは作らない |
| メニューの共通部分 | `MenuBase`（項目を集める・選ぶ・決める）。タイトルは派生の `TitleMenu` | 次の「ボス戦の終わり（リトライ / タイトルへ）」とポーズでも、同じ MenuBase を使う |
| マウス・選んだ見た目 | **エンジンの UI State**（Hover・Selected の Timeline、クリック）に任せる。MenuBase は「どれを選んでいるか」を `UIStateSystem::SetSelected` で伝えるだけ | 当たりの計算・見た目の動きを自前で書かない（エンジンにもうある） |
| キー・パッド | **Action を4つ足す**（UIUp・UIDown・UISubmit・UICancel。context は UI） | キーを直接読まない（キーコンフィグで変えられる・名前が1か所） |
| 項目の見分け方 | 項目の **Entity の名前**（Tutorial・GameStart・Quit） | 並びを入れ替えても動きが変わらない |
| まだ無いシーン | Tutorial のシーンがまだ無いときは、警告を出してメニューはそのまま使える | チュートリアルは後で作る |
| Settings | 今は作らない。足すときは Items に1つ足して、TitleMenu に名前を1つ足すだけ | 余裕があったら |

**エンジンは変えない**（全部ゲームのファイルとデータ）。

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Parameters/Input/InputActions.json` | 変 | メニューの Action を4つ足す |
| B | `Source/Scripts/Settings/InputActionNames.h` | 変 | A の名前 |
| C | `Source/Scripts/UI/MenuBase.h / .cpp` | 新 | メニューの共通部分 |
| D | `Source/Scripts/UI/TitleMenu.h / .cpp` | 新 | タイトルのメニュー |
| E | `main.cpp` | 変 | 最初のシーンを `Title` に |
| F | VS のプロジェクト | — | C・D のファイルを入れる（フィルターは `Source\Scripts\UI`） |
| G | エディタ：`Title` シーン | 新 | 背景・文字・項目・Timeline |

**写す順番**：A → B → C → D → E → F（ビルド）→ G。

---

## パート A：`Parameters/Input/InputActions.json`（4つ足す）

`AimStick` の `}` の後ろに `,` を付けて、下の4つを足す（ファイルの最後は `]` と `}`）。
エディタの Settings → Project → Input から足してもよい（同じ物になる）。

```json
        {
            "name": "UIUp",
            "label": "上の項目へ",
            "group": "メニュー",
            "context": "UI",
            "tooltip": "メニューで上の項目を選ぶ（押した瞬間。スティックは倒した瞬間）",
            "accepts": [
                "Key",
                "PadButton",
                "PadAxis"
            ],
            "bindings": [
                "Key.Up",
                "Key.W",
                "Pad.DpadUp",
                "Pad.LeftStickY:+Y"
            ]
        },
        {
            "name": "UIDown",
            "label": "下の項目へ",
            "group": "メニュー",
            "context": "UI",
            "tooltip": "メニューで下の項目を選ぶ（押した瞬間。スティックは倒した瞬間）",
            "accepts": [
                "Key",
                "PadButton",
                "PadAxis"
            ],
            "bindings": [
                "Key.Down",
                "Key.S",
                "Pad.DpadDown",
                "Pad.LeftStickY:-Y"
            ]
        },
        {
            "name": "UISubmit",
            "label": "決める",
            "group": "メニュー",
            "context": "UI",
            "tooltip": "メニューで選んでいる項目を決める",
            "bindings": [
                "Key.Enter",
                "Key.Space",
                "Pad.A"
            ]
        },
        {
            "name": "UICancel",
            "label": "戻る",
            "group": "メニュー",
            "context": "UI",
            "tooltip": "メニューで1つ前の画面へ戻る",
            "bindings": [
                "Key.Escape",
                "Pad.B"
            ]
        }
```

- **スティックをボタンとして読む**：Button の Action に軸（`Pad.LeftStickY`）を割り当てると、`:+Y` なら上へ、`:-Y` なら下へ **0.5 以上倒したら押した**になる（エンジンの `InputActionMap.cpp` の `kPressThreshold`）。`IsTriggered` は倒した瞬間だけ true なので、倒したままでは1つしか動かない。
- `accepts` は「キーコンフィグで割り当てられる入力」。Button は何も書かないとキー・ボタンだけになるので、スティックも割り当てられるように `PadAxis` を足している。
- `context` が `UI` なので、ゲームの `Move`（W・S）や `Dodge`（Space）と同じキーでも、ぶつかりの警告は出ない（タイトルとボス戦は同時に動かない）。

---

## パート B：`Source/Scripts/Settings/InputActionNames.h`（4行足す）

`kAimStick` の行の下に足す。

```cpp
// --- メニュー（タイトル・リザルト・ポーズ。MenuBase が読む）---
inline constexpr std::string_view kUIUp = "UIUp";         // 上の項目へ（Button。↑・W・十字の上・左スティックの上）
inline constexpr std::string_view kUIDown = "UIDown";     // 下の項目へ（Button。↓・S・十字の下・左スティックの下）
inline constexpr std::string_view kUISubmit = "UISubmit"; // 決める（Button。Enter・Space・A）
inline constexpr std::string_view kUICancel = "UICancel"; // 戻る（Button。Esc・B）
```

---

## パート C：`Source/Scripts/UI/MenuBase.h / .cpp`（新しいファイル）

### しくみ
```
TitleUI（TitleMenu）
 └ Items
    ├ Tutorial   ← Vector Shape（マウスの当たり）＋ UI State（見た目の Timeline）
    │  └ Label   ← Text「Tutorial」
    ├ GameStart
    └ Quit
```
- 毎フレーム、MenuBase は **「どの項目を選んでいるか」を決めて、`UIStateSystem::SetSelected` で項目に伝えるだけ**。
- 見た目は UI State が、状態（Normal・Hover・Selected）が変わったときに Timeline を再生して作る。
- マウス：UI State が「乗った（Hover）」「クリックした（`IsClicked`）」を決める。MenuBase はそれを読んで、選ぶ・決める。
- **マウスが乗った項目は、乗る項目が変わったときだけ選ぶ**。止まったマウスがずっと選び続けると、キーで動かしてもすぐ戻されてしまうので。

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
/// </summary>
class MenuBase : public Script {
public:
	void Start() final;  // 入力を受ける準備（派生では書かない。最初に何かするなら OnStart）
	void Update() final; // 入力 → 選ぶ・決める・戻る（派生では書かない。何をするかは下の virtual で）
	void Fields(ComponentUI& ui) override;

protected:
	// ===== 派生クラスで書く =====
	// 最初の Update の前に1回（Start の代わり。最初に選ぶ項目を Select で決めるなど）
	virtual void OnStart() {}
	// 決めた。itemName は項目の Entity の名前。true を返すと、もう入力を受けない（幕が閉じる間に二度押ししないように）
	virtual bool Decide(const std::string& itemName) = 0;
	// 戻る（UICancel）。何もしない画面は書かない
	virtual void OnCancel() {}

	// ===== 派生クラスから使う =====
	// 選ぶ項目を決める（多すぎる番号は、次の Update で項目の数に収める）
	void Select(int index);
	int GetSelected() const { return selected_; }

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
	int selected_ = 0;      // 選んでいる項目（上から 0, 1, …）
	int lastHovered_ = -1;  // 前のフレームにマウスが乗っていた項目（-1：どれにも乗っていない）
	bool isReady_ = false;  // 入力を受けてよい（最初の1フレームは受けない。前の画面の決定ボタンで、そのまま決めないように）
	bool isDecided_ = false; // もう決めた（もう入力を受けない）
};
```

- `final`：派生クラスで `Start`・`Update` を書き直せないようにする印。書き直すと MenuBase の入力が動かなくなるので、代わりに `OnStart` を用意している。
- `= 0`（純粋仮想関数）：派生クラスが必ず書く関数。MenuBase だけでは何をするか決まらないので、MenuBase は単体で作れない。

### `MenuBase.cpp`

```cpp
#include "MenuBase.h"

#include <algorithm>
#include <iterator>

#include <HTTEngine/ECS/EntityManager.h>
#include <HTTEngine/Scene/SceneTransition.h>
#include <HTTEngine/Systems/UI/UIStateSystem.h>

#include "Source/Scripts/Settings/InputActionNames.h"


//=============================================================================
// 初期化・更新
//=============================================================================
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
	} else if (GameInput::IsTriggered(InputActionNames::kUICancel)) {
		OnCancel();
	}
}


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
```

- `std::ssize`（`<iterator>`）：コンテナの数を **符号付き**（負になれる型）で返す。`size()` は符号なしなので、`i < items.size()` のように `int` と比べると警告が出る。
- `(std::max)(...)`：`max` を `( )` で囲むのは、Windows.h の `max` マクロとぶつからないように。
- `IsClicked` は「上で押して、上で離した」。UI State が決めるのは Script の後なので、Script から見えるのは次のフレームの1回だけ（1フレーム遅れるが、目では分からない）。

---

## パート D：`Source/Scripts/UI/TitleMenu.h / .cpp`（新しいファイル）

### `TitleMenu.h`

```cpp
#pragma once
#include <string>

#include "MenuBase.h"

//=============================================================================
// タイトルのメニュー
//=============================================================================

/// <summary>
/// タイトルのメニュー（Tutorial・GameStart・Quit）
/// <para>項目の Entity の名前で、何をするか分ける。名前は TitleMenu.cpp の kItem〇〇 と同じにする</para>
/// </summary>
class TitleMenu : public MenuBase {
public:
	void Fields(ComponentUI& ui) override;

protected:
	bool Decide(const std::string& itemName) override;

private:
	static bool OpenScene(const std::string& sceneName); // 幕を閉じてシーンを替える（替えられたら true）
	static bool QuitGame();                              // ゲームを終わる（エディタでは終わらないので false）

	// ===== Inspector で変える値 =====
	std::string tutorialScene_ = "Tutorial"; // Tutorial の項目で開くシーンの名前
	std::string gameScene_ = "GameScene";    // GameStart の項目で開くシーンの名前（ボス戦）
};
```

### `TitleMenu.cpp`

```cpp
#include "TitleMenu.h"

#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Engine.h>
#include <HTTEngine/Scene/SceneManager.h>
#include <HTTEngine/Scene/SceneTransition.h>

SCRIPT(TitleMenu, "UI");

namespace {
// --- 項目の Entity の名前（Hierarchy の Items の子の名前と同じにする）---
constexpr std::string_view kItemTutorial = "Tutorial";   // チュートリアル
constexpr std::string_view kItemGameStart = "GameStart"; // ボス戦
constexpr std::string_view kItemQuit = "Quit";           // 終わる
} // namespace


//=============================================================================
// 決める
//=============================================================================
bool TitleMenu::Decide(const std::string& itemName) {
	if (itemName == kItemTutorial) {
		return OpenScene(tutorialScene_);
	}
	if (itemName == kItemGameStart) {
		return OpenScene(gameScene_);
	}
	if (itemName == kItemQuit) {
		return QuitGame();
	}
	LogManager::Warning(std::format("TitleMenu：知らない項目の名前です（Tutorial・GameStart・Quit のどれかにする）: {}", itemName));
	return false;
}

// ===== シーンを替える =====
bool TitleMenu::OpenScene(const std::string& sceneName) {
	if (!SceneManager::HasScene(sceneName)) {
		LogManager::Warning(std::format("TitleMenu：シーンがありません: {}", sceneName));
		return false; // まだ作っていない（チュートリアルなど）。メニューはそのまま使える
	}
	return SceneTransition::LoadScene(sceneName);
}

// ===== ゲームを終わる =====
bool TitleMenu::QuitGame() {
#ifdef USE_IMGUI
	// エディタ（ImGui のあるビルド）では終わらない。Play を止めるのはエディタのボタンで
	LogManager::Log("TitleMenu：Quit（製品版ではここでウィンドウを閉じる）");
	return false;
#else
	// エンジンに「終わる」関数は無いので、ウィンドウに「閉じて」の知らせを送る（× ボタンを押したのと同じ）
	PostMessage(Engine::GetWindowManager()->GetMainHWND(), WM_CLOSE, 0, 0);
	return true;
#endif
}


//=============================================================================
// Inspector
//=============================================================================
void TitleMenu::Fields(ComponentUI& ui) {
	MenuBase::Fields(ui);
	ui.Label("項目の名前：Tutorial・GameStart・Quit（この名前で、何をするか分ける）");
	ui.Field("Tutorial Scene###tutorialScene", tutorialScene_, Tip("Tutorial の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Game Scene###gameScene", gameScene_, Tip("GameStart の項目で開くシーンの名前（ボス戦）"));
}
```

- `std::string == std::string_view` はそのまま比べられる（中の文字が同じなら true）。
- **Settings を足すとき**：`kItemSettings = "Settings"` を足して、`Decide` に `if` を1つ足す。Items に `Settings` の項目を足す。

---

## パート E：`main.cpp`（1か所）

```cpp
	Engine::Initialize(config, "Title");
```
- 製品版（Release）はこのシーンから始まる。エディタ（Debug）は前回開いていたシーンから始まるので、Title を開いてから Play する。

---

## パート F：VS のプロジェクト

ソリューション エクスプローラーで `Source\Scripts\UI` フィルターを作り、`MenuBase.h / .cpp`・`TitleMenu.h / .cpp` を入れる → ビルド。

---

## パート G：エディタで `Title` シーンを作る

> 2026-12-05：**直接入れた**（`resources/scenes/Title.scene.json`・`resources/timelines/MenuItem*.timeline`）。カメラは (-7, 6.5, 2.5)・回転 (15, 100, 0) でボスを右に、メニューは左（TitleUI の X が -380）。ロゴの文字は仮の「TITLE」。ボスの Attack Table の Target は空（Player がいないので）。下はその中身の説明。

### G-1. シーン
1. `GameScene` を開いて **Save As → `Title`**（地面・壁・ライト・ボスがそのまま背景になる）。
2. 消す：**Player・Aim Point・Aim Reticle**。
3. Boss：そのまま置いておく。相手（Player）がいないので、攻撃表の Chase が **その場で待ちのアニメ（Idle）** をする（タイトルの背景として、ボスが待っている絵になる）。
4. Main Camera：Camera Follow の Target が消えるので、**Camera Follow を外して**、ボスがよく見える位置・向きに置く。

### G-2. UI
| Entity | Component | 値 |
|---|---|---|
| TitleUI（空） | **TitleMenu** | Tutorial Scene：`Tutorial`／Game Scene：`GameScene` |
| ├ Logo | Text | ゲームの名前（大きめ。Anchor は Center、上の方に） |
| └ Items（空） | — | |
| 　├ **Tutorial** | Vector Shape・UI State | Vector Shape：RoundedRectangle・Size 320×64・色は白の **A を 0.15** くらい（うっすら板）。UI State：下の Timeline |
| 　│ └ Label | Text「Tutorial」 | 項目の真ん中に（Order は Vector Shape より大きく） |
| 　├ **GameStart** | 同じ | Text「Game Start」 |
| 　└ **Quit** | 同じ | Text「Quit」 |

- **項目の Entity の名前は `Tutorial`・`GameStart`・`Quit` ちょうど**（TitleMenu が名前で分ける。文字の Text は「Game Start」のように空白があってよい）。
- 1つ作って、Duplicate で増やすと早い。
- Vector Shape の色の A を 0 にしても、マウスの当たりは残る（形で当たるので）。

### G-3. 選んだ見た目（Timeline を2つ）
| ファイル | 中身（Tween Track・0.12 秒。対象は空＝その項目自身。From は Current、To は Multiply＝元の値に掛ける） |
|---|---|
| `resources/timelines/MenuItemNormal.timeline` | Transform の scale → 元 × 1・Vector Shape の color → 元 × (1, 1, 1, 1) |
| `resources/timelines/MenuItemSelected.timeline` | Transform の scale → 元 × 1.1・Vector Shape の color → 元 × (1, 1, 1, 3)（A が 0.15 → 0.45） |

- **From を Current** にすると、動いている途中の値から続けて動く（選んですぐ外しても値が飛ばない）。
- **To を Multiply** にすると「置いた時の値に掛ける」なので、板の大きさや色が違う項目にも、同じファイルを使い回せる（リザルト・ポーズのメニューでも使える）。

各項目の UI State：
- **Normal**：MenuItemNormal
- **Hover**・**Selected**：**どちらも** MenuItemSelected（Hover の方が強いので、マウスが乗った項目は Hover の Timeline になる。空にすると Normal に戻ってしまう）
- Pressed：空のまま（Normal に戻る）でもよい。押した感じを出すなら scale 1.05 の Timeline
- Click Action：**None**（決めたときの動きは TitleMenu が書く）

### G-4. 確かめる
| 操作 | 期待 |
|---|---|
| Title を開いて Play | Tutorial が選ばれている（大きく・濃く） |
| ↑↓・W S・十字・左スティック | 選ぶ項目が動く（端から反対の端へ回る） |
| マウスを項目に乗せる | その項目が選ばれる。マウスを止めたまま ↓ を押しても、↓ の方へ動く |
| GameStart で Enter・Space・A・クリック | 幕が閉じて GameScene（ボス戦）が始まる |
| Tutorial で決める | Console に「シーンがありません: Tutorial」。メニューはそのまま動く |
| Quit | エディタ：Console に「Quit」／製品版：ウィンドウが閉じる |
