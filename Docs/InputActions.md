参考：
- エンジン `HTTEngine/Docs/Reference/11-Input.md` の「Action の名前で読む（GameInput・キーコンフィグ）」と、その下のだめな例（マウスの動きとスティックは別の Action にする）
- エンジン `HTTEngine/Docs/Tasks/GameInput.md`
- エンジンのコード `HTTEngine/project/HTTEngine/Input/Action/InputActionMap.cpp`（Update：割り当てを足し、Vector2 は clampLength で長さ 1 まで）・`InputBinding.cpp`（割り当ての名前の一覧 kControlNames）・`InputActionFile.cpp`（json の読み方）
- エンジンの見本 `HTTEngine/project/Sandbox/Parameters/Input/InputActions.json`
- 前の md：`Docs/AttackStep.md` のパート G（移動を GameInput にした）

# 回避・射撃・照準の入力を GameInput の Action に移す

前の md（AttackStep.md）で移動だけ `GameInput::GetVector2("Move")` にしました。残っていた **回避・撃つ・照準** も、InputManager でキー・ボタンを直接読むのをやめ、Action の名前で読むようにします。これで、割り当てはファイル（`Parameters/Input/InputActions.json`）で決まり、プレイヤーがキーコンフィグで変えられるようになります。

---

## 0. 決まったこと

| 話 | 決まり |
|---|---|
| 撃つ（Fire） | **左クリック・RT**（右クリックから変更）。押している間撃つ。RT の「押した・離した」のしきい値はエンジン（XInputGamepad）が持つので、PlayerShooter の `kTriggerThreshold`・`kMouseRightButton` は消す |
| ジャスト反撃 | **Fire と同じ Action** で読む（`GameInput::IsTriggered(InputActionNames::kFire)`）。反撃かどうかは入力の層ではなく JustCounter が状態と時間で決める。別の Action にすると RT が2つの Action に入り、ぶつかりの警告に出る。この md では JustCounter は触らない（まだ入力を読んでいない） |
| 回避（Dodge） | **Space・RB**（パッドを A から変更）。右の親指を照準のスティックから離さずに回避できる。LT は後で使う物のために空けておく |
| 照準 | **AimMouse**（マウスの動き）と **AimStick**（右スティック）の2つの Action に分ける。マウスは「そのフレームに動いた数」、スティックは「倒した量（時間を掛けて使う）」で単位が違うので、1つにまとめない（エンジンの資料の決まり） |
| 感度 | 今どおり **PlayerSettings** に残す。Action は「どの入力か」だけ、感度は「どれだけ速く動くか」で、受け持ちが違う |
| カーソル | 隠す（AimReticle）・閉じ込める（PlayerAim）・閉じ込めている間だけマウスで動かす、はそのまま InputManager。これは入力の割り当てではなく、OS のカーソルの状態だから |
| Action の名前 | 新しいヘッダー **InputActionNames.h** に1か所にまとめる。文字を Script に直接書くと、書き間違えても GameInput は警告を1回出して 0 を返すだけで、気づきにくい |
| パッドの照準の斜めが速い件 | AimStick に **clampLength** を付けて直す（下の解説） |

---

## パート A：InputActions.json（全部差し替え）

`project/Parameters/Input/InputActions.json` を次に差し替えます（Move は前と同じ。Dodge・Fire・AimMouse・AimStick を足す）。

エディタの Settings → Project → Input で足しても同じファイルになります。その場合は、名前・種類・割り当てを下と同じにしてください。

```json
{
    "version": 1,
    "actions": [
        {
            "name": "Move",
            "label": "移動",
            "group": "動き",
            "context": "Gameplay",
            "tooltip": "プレイヤーを歩かせる（W・スティックの上＝画面の奥）",
            "type": "Vector2",
            "clampLength": true,
            "bindings": [
                "Key.W:+Y",
                "Key.Up:+Y",
                "Key.S:-Y",
                "Key.Down:-Y",
                "Key.A:-X",
                "Key.Left:-X",
                "Key.D",
                "Key.Right",
                "Pad.LeftStickX",
                "Pad.LeftStickY:+Y"
            ]
        },
        {
            "name": "Dodge",
            "label": "回避",
            "group": "動き",
            "context": "Gameplay",
            "tooltip": "回避ジャンプ（押した瞬間）",
            "bindings": [
                "Key.Space",
                "Pad.RightShoulder"
            ]
        },
        {
            "name": "Fire",
            "label": "撃つ",
            "group": "射撃",
            "context": "Gameplay",
            "tooltip": "照準へ弾を撃つ（押している間）。ジャスト反撃も同じボタン",
            "bindings": [
                "Mouse.Left",
                "Pad.RightTrigger"
            ]
        },
        {
            "name": "AimMouse",
            "label": "照準（マウス）",
            "group": "射撃",
            "context": "Gameplay",
            "tooltip": "照準をマウスの動きで動かす（速さは設定の感度）",
            "type": "Vector2",
            "accepts": [
                "MouseMove"
            ],
            "bindings": [
                "Mouse.MoveX",
                "Mouse.MoveY:-Y"
            ]
        },
        {
            "name": "AimStick",
            "label": "照準（スティック）",
            "group": "射撃",
            "context": "Gameplay",
            "tooltip": "照準をスティックで動かす（速さは設定の感度）",
            "type": "Vector2",
            "clampLength": true,
            "accepts": [
                "PadAxis"
            ],
            "bindings": [
                "Pad.RightStickX",
                "Pad.RightStickY:+Y"
            ]
        }
    ]
}
```

### 解説：書き方の決まり

| 書き方 | 意味 |
|---|---|
| `"type"` が無い | Button（押す・離す）。Dodge と Fire |
| `"Pad.RightTrigger"` | RT を**ボタンとして**読む（押す・離すのしきい値つき）。量で読む `"Pad.RightTriggerAmount"` とは別 |
| `"Pad.RightShoulder"` | RB |
| `"Mouse.MoveY:-Y"` | マウスの縦の動きを、Vector2 の y に**向きを逆にして**足す。マウスは下が＋なので、これで上が＋になる（前のコードの `pixelMove.y -= ...` の「−」がここに移った） |
| `"Pad.RightStickY:+Y"` | 右スティックの縦を y に足す（上が＋のまま） |
| `"accepts"` | キーコンフィグで割り当てられる入力の種類。AimMouse はマウスの動きだけ、AimStick はスティック・トリガーの量だけにして、単位の違う物が混ざらないようにする |
| `"clampLength": true` | 足した後の長さが 1 を超えたら 1 に縮める。AimMouse には付けない（動いた数を 1 までにすると、速く動かしても照準が遅くなる） |

### 解説：パッドの照準の斜めが速かった理由と、直る理由

エンジンはスティックの横と縦を**別々に** -1〜1 にして返します（遊び（デッドゾーン）も軸ごとに切るだけ）。多くのパッドは、斜めに倒しきると横も縦も 0.8〜1 近くを返すので、長さが 1 を超えます（最大で √2＝約 1.41）。前のコードはこれをそのまま速さに掛けていたので、斜めだけ速くなっていました。

AimStick の `clampLength` は、エンジンの `InputActionMap::Update` で「割り当てを全部足した後、長さが 1 より大きければ Normalize」します。斜めでも長さは 1 までになり、横・縦と同じ速さになります。少しだけ倒したとき（長さが 1 より小さいとき）はそのままなので、細かく狙う動きは変わりません。

---

## パート B：InputActionNames.h【新しいファイル】

`project/Source/Scripts/Settings/InputActionNames.h` を作ります。

```cpp
#pragma once
#include <string_view>

//=============================================================================
// Action の名前（Parameters/Input/InputActions.json の "name" と同じ文字）
//=============================================================================
// Script から GameInput で読むときは、文字を直接書かずにここの名前を使う
// （書き間違えると GameInput は警告を1回出して 0 を返すだけなので、気づきにくい。名前を1か所にまとめて防ぐ）
// どのキー・ボタンかは json で決める（エディタの Settings → Project → Input で直す。プレイヤーはキーコンフィグで変えられる）
namespace InputActionNames {
inline constexpr std::string_view kMove = "Move";         // 移動（Vector2。WASD・矢印・左スティック。長さ 1 まで）
inline constexpr std::string_view kDodge = "Dodge";       // 回避ジャンプ（Button。Space・RB）
inline constexpr std::string_view kFire = "Fire";         // 撃つ・ジャスト反撃（Button。左クリック・RT）
inline constexpr std::string_view kAimMouse = "AimMouse"; // 照準をマウスで動かす（Vector2。そのフレームにマウスが動いた数。右と上が＋）
inline constexpr std::string_view kAimStick = "AimStick"; // 照準を右スティックで動かす（Vector2。倒した量。長さ 1 まで）
} // namespace InputActionNames
```

### 解説：`inline constexpr std::string_view`

- `std::string_view` は「文字列を持たずに、どこかにある文字を指すだけ」の型です。GameInput の関数が `std::string_view` で受けるので、そのまま渡せます（`std::string` のように文字を写さない）。
- ヘッダーに書く定数に `inline` を付けると、いくつの cpp から include しても**1つの物**になります（C++17 から）。`constexpr` だけでも動きますが、cpp ごとに別の物ができます。
- 置き場所を Settings にしたのは、json（`Parameters/Input`）と同じく「ゲーム全体の設定」で、Player だけの物ではないからです（後でメニューの Action を足すときもここに足す）。

---

## パート C：PlayerController.cpp（前/後）

### C-1. include

前：
```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Math/Easing.h>
```
```cpp
#include "JustCounter.h"
```

後（InputManager はもう使わないので消す。GameInput は Script.h から入っている）：
```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/Easing.h>
```
```cpp
#include "JustCounter.h"
#include "Source/Scripts/Settings/InputActionNames.h"
```

### C-2. 回避（UpdateMove の中）

前：
```cpp
	const bool isPressed = InputManager::IsKeyTriggered(DIK_SPACE) || InputManager::IsButtonTriggered(GamepadButton::A);
```

後：
```cpp
	const bool isPressed = GameInput::IsTriggered(InputActionNames::kDodge); // 押した瞬間（Space・RB。割り当ては Parameters/Input/InputActions.json）
```

### C-3. 移動（名前をヘッダーの物にする）

前：
```cpp
	const Vector2 input = GameInput::GetVector2("Move");
```

後（行の右のコメントはそのまま）：
```cpp
	const Vector2 input = GameInput::GetVector2(InputActionNames::kMove);
```

---

## パート D：PlayerShooter.cpp（前/後）

### D-1. include と定数

前：
```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Input/InputManager.h>

#include "PlayerAim.h"
#include "PlayerController.h"
#include "Source/Scripts/Combat/HomingArc.h"
#include "Source/Scripts/Combat/Projectile.h"

SCRIPT(PlayerShooter, "Player");

namespace {
constexpr float kTriggerThreshold = 0.5f;             // RT をこれより深く引いたら「押している」
constexpr int kMouseRightButton = 1;                  // 右クリック（0 が左、1 が右）
constexpr float kMaxRollAngle = 180.0f;               // …（ここから下はそのまま）
```

後：
```cpp
#include <HTTEngine/Diagnostics/LogManager.h>

#include "PlayerAim.h"
#include "PlayerController.h"
#include "Source/Scripts/Combat/HomingArc.h"
#include "Source/Scripts/Combat/Projectile.h"
#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(PlayerShooter, "Player");

namespace {
constexpr float kMaxRollAngle = 180.0f;               // …（ここから下はそのまま）
```

### D-2. 撃つボタン

前：
```cpp
bool PlayerShooter::IsFirePressed() { return InputManager::GetRightTrigger() > kTriggerThreshold || InputManager::IsMouseButtonPressed(kMouseRightButton); }
```

後：
```cpp
bool PlayerShooter::IsFirePressed() { return GameInput::IsPressed(InputActionNames::kFire); } // 押している間（左クリック・RT。RT の押す・離すのしきい値はエンジンが持つ）
```

PlayerShooter.h は変えません（`IsFirePressed` はそのまま）。

---

## パート E：PlayerAim.cpp（前/後）

### E-1. include

前：
```cpp
#include "Source/Scripts/Combat/AimTarget.h"
#include "Source/Scripts/Settings/PlayerSettings.h"
```

後（InputManager の include は、カーソルを閉じ込めるのに使うので残す）：
```cpp
#include "Source/Scripts/Combat/AimTarget.h"
#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/Settings/PlayerSettings.h"
```

### E-2. UpdateScreenPosition の中

前：
```cpp
	if (InputManager::IsCursorConfineActive()) {
		const float pixelsPerCount = PlayerSettings::GetSensitivity(AimInput::Mouse);
		pixelMove.x += static_cast<float>(InputManager::GetMouseDeltaX()) * pixelsPerCount;
		pixelMove.y -= static_cast<float>(InputManager::GetMouseDeltaY()) * pixelsPerCount; // マウスは下が＋、画面は上が＋
	}

	// --- 右スティック：倒した量 × 感度（スローの間も同じ速さで動かせるように、止めない時間で）---
	const Vector2 stick = {InputManager::GetRightStickX(), InputManager::GetRightStickY()}; // 遊び（デッドゾーン）は InputManager が引いた後
```

後（`if` の上の「--- マウス：… ---」のコメントと、`padSpeed` から下はそのまま）：
```cpp
	if (InputManager::IsCursorConfineActive()) {
		const Vector2 mouse = GameInput::GetVector2(InputActionNames::kAimMouse); // そのフレームに動いた数（右と上が＋。マウスは下が＋なので、割り当ての :-Y で上を＋にしてある）
		const float pixelsPerCount = PlayerSettings::GetSensitivity(AimInput::Mouse);
		pixelMove.x += mouse.x * pixelsPerCount;
		pixelMove.y += mouse.y * pixelsPerCount;
	}

	// --- スティック：倒した量 × 感度（スローの間も同じ速さで動かせるように、止めない時間で）---
	const Vector2 stick = GameInput::GetVector2(InputActionNames::kAimStick); // 遊び（デッドゾーン）を引いた後。長さ 1 まで（斜めも横・縦と同じ速さ）
```

### 解説：`IsCursorConfineActive` の確かめを残す理由

GameInput の AimMouse は、カーソルを閉じ込めているかどうかに関係なく、マウスの動いた数を返します。エディタで Shift+F1 でカーソルを放している間（Inspector を触っている間など）に照準が動かないように、閉じ込めている間だけ足す決まりは PlayerAim に残します。

---

## パート F：VS のプロジェクト

1. `Source/Scripts/Settings/` に `InputActionNames.h` を作り（パート B）、ソリューションエクスプローラーで PlayerSettings.h と同じ所に「既存の項目を追加」で入れる。
2. ビルドして、エラー・新しい警告が無いことを見る。

---

## パート G：遊んで確かめること

| 何を | どうなればよいか |
|---|---|
| 左クリックを押している間 | 弾が出続ける（右クリックでは出ない） |
| RT を引いている間 | 弾が出続ける |
| Space・RB | 回避ジャンプ（A では跳ばない） |
| マウスを動かす | 前と同じ向き・速さで照準が動く（上に動かすと照準も上） |
| 右スティックを斜めに倒しきる | 横・縦に倒しきったときと同じ速さ（前は斜めだけ速かった） |
| Game ビューを押してカーソルを閉じ込め直す | そのクリックで弾が出ない（エンジンがクリックを飲む） |
| Settings → Project → Input | Dodge・Fire・AimMouse・AimStick が出て、ぶつかりの警告が出ない |

---

## 確かめたこと

- 作業用コピーで、パート A〜F を入れて Debug・Development・Release のビルドが通った（新しい警告は無い。PlayerSettings.cpp の C4244 は前からある物）。
- Release を起動して、ログに `Action: 5 個（Parameters/Input/InputActions.json）` が出て、Action の読み込みの警告（知らない入力の種類・割り当て）が出ないこと。

## 確かめていないこと

- 実際にマウス・パッドで動かすこと（作業用コピーではマウス・パッドを動かせない）。パート G をお願いします。

## 後で

- ジャスト反撃（Docs/JustCounter.md）は `GameInput::IsTriggered(InputActionNames::kFire)` で読む。
- 回避の RB は遊んでから変えてよい（json の Dodge の割り当てを変えるだけで、コードは変えない）。
