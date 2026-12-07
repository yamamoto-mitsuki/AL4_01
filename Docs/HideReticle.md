# 照準を消す（反撃の間・倒れた後・勝ち負けが決まった後）と、勝ち負けの後に操作を止める（写経用・2026-12-07）

参考：
- エンジン：`HTTEngine/project/HTTEngine/Components/UI/VectorShapeComponent.h`（`enabled`：false の間は描かない）・`Scene/SceneManager.cpp`（ポーズ中は、開いている画面の中の Script だけ呼ぶ）
- 前の段階：[BattleEnd.md](BattleEnd.md)（BattleDirector）・[JustCounter.md](JustCounter.md)（「後で」の「照準の UI を隠す」）

---

## 0. 決めたこと

| 何 | 決めたこと | なぜ |
|---|---|---|
| 照準を消す時 | **反撃の間（Counter）・倒れた後（Down）・勝ち負けが決まった後** | 反撃の間は輪が照準の代わり。倒れた後・決まった後は狙うことが無い |
| 回避・のけぞりの間 | 出したまま | 一瞬ずつ消えたり出たりすると、かえって見づらい |
| ポーズ画面の間 | そのまま（暗い幕の下に見える） | よくある見え方。ポーズ中は照準の Script が呼ばれないので、ゲームの Script では消せない（全部の UI をまとめて隠すならエンジンの仕事） |
| 勝ち負けの後 | **プレイヤーの操作（歩く・回避・撃つ・照準）を止める** | ボスを倒した後のスローの間に撃てるのは変。照準もこれで消える |

責務（どこに何を書くか）：

| 誰 | 何をする | 何をしない |
|---|---|---|
| `PlayerController`（変） | 照準を出すかを決める（`CanAim`）。操作を止めている間は、入力を無いものとして扱う（`SetControlEnabled`） | 照準の見た目 |
| `AimReticle`（変） | `CanAim` を毎フレーム見て、同じ Entity の Vector Shape を出す・消す | いつ消すかを決める |
| `BattleDirector`（変） | 勝ち負けが決まったら、プレイヤーの操作を止める | 体の動き（倒れるアニメ・着地は PlayerController のまま） |

**エンジンは変えない。** シーン・Prefab も変えない（照準の Entity の作りはそのまま）。

### 気をつけたこと

- **Script は止めない**：AimReticle の Script ごと無効にすると、OnDisable でカーソルを出してしまう。消すのは Vector Shape の `enabled` だけ。
- **操作を止めても、体は動く**：`SetControlEnabled(false)` は入力を読む所（歩く向き・回避・撃つ）だけ止める。反撃で落ちている途中にボスを倒しても、そのまま着地して Move に戻り、その場で立つ。
- **PlayerAim は変えない**：照準の点は動き続けるが、撃てない・見えないので困らない。

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Source/Scripts/Player/PlayerController.h` | 変 | `CanAim`・`SetControlEnabled`・`IsControlEnabled`・`isControlEnabled_` を足す。`CanShoot` を直す |
| B | `Source/Scripts/Player/PlayerController.cpp` | 変 | 歩く向き・回避で `isControlEnabled_` を見る。`CanAim` を書く |
| C | `Source/Scripts/Player/AimReticle.h / .cpp` | 変 | `CanAim` で Vector Shape を出す・消す |
| D | `Source/Scripts/Battle/BattleDirector.h / .cpp` | 変 | 勝ち負けが決まったら、プレイヤーの操作を止める |

**写す順番**：A → B → C → D → ビルド。新しいファイルは無い（VS のプロジェクトはそのまま）。

---

## パート A：`Source/Scripts/Player/PlayerController.h`

### 1. ゲッターの所

前：

```cpp
	bool CanDodge() const;                                          // 回避を始められるか
	bool CanShoot() const { return state_ == PlayerState::Move; }   // 弾を撃てるか
	bool IsCounterHolding() const;                                  // ジャスト反撃で、頂点で止まって待っているか

	// ===== JustCounter から呼ぶ =====
```

後：

```cpp
	bool CanDodge() const;                                          // 回避を始められるか
	bool CanShoot() const { return state_ == PlayerState::Move && isControlEnabled_; } // 弾を撃てるか（操作を止めている間は撃てない）
	bool CanAim() const;                                            // 照準を出すか（反撃の間・倒れた後・操作を止めている間は出さない）
	bool IsCounterHolding() const;                                  // ジャスト反撃で、頂点で止まって待っているか
	bool IsControlEnabled() const { return isControlEnabled_; }     // 操作を受けているか

	// ===== BattleDirector から呼ぶ =====
	void SetControlEnabled(bool isEnabled) { isControlEnabled_ = isEnabled; } // 操作（歩く・回避・撃つ・照準）を受けるか。勝ち負けが決まったら false

	// ===== JustCounter から呼ぶ =====
```

### 2. 一番下の「実行中のみ使用」

前：

```cpp
	PlayerState state_ = PlayerState::Move;       // 状態
};
```

後：

```cpp
	PlayerState state_ = PlayerState::Move;       // 状態
	bool isControlEnabled_ = true;                // 操作を受けるか（false の間は、入力を無いものとして扱う。体の動き・アニメはそのまま）
};
```

---

## パート B：`Source/Scripts/Player/PlayerController.cpp`

### 1. `CalcMoveDirection` の頭（歩く入力）

前：

```cpp
Vector3 PlayerController::CalcMoveDirection() const { 
	const Vector2 input = GameInput::GetVector2(InputActionNames::kMove); // WASD・矢印キー・左スティック（割り当ては Parameters/Input/InputActions.json）
```

後：

```cpp
Vector3 PlayerController::CalcMoveDirection() const { 
	if (!isControlEnabled_) {
		return {0.0f, 0.0f, 0.0f}; // 操作を止めている（勝ち負けが決まった後）。歩く入力は無いものとして、その場で止まる
	}
	const Vector2 input = GameInput::GetVector2(InputActionNames::kMove); // WASD・矢印キー・左スティック（割り当ては Parameters/Input/InputActions.json）
```

### 2. `CanDodge` と、その下に `CanAim` を足す

前：

```cpp
bool PlayerController::CanDodge() const {
	const CharacterControllerComponent* controller = GetComponent<CharacterControllerComponent>();
	return state_ == PlayerState::Move && controller != nullptr && controller->IsGrounded() && dodgeCooldownTimer_ <= 0.0f;
}
```

後：

```cpp
bool PlayerController::CanDodge() const {
	const CharacterControllerComponent* controller = GetComponent<CharacterControllerComponent>();
	return state_ == PlayerState::Move && isControlEnabled_ && controller != nullptr && controller->IsGrounded() && dodgeCooldownTimer_ <= 0.0f;
}

// ===== 照準を出すか =====
// 回避・のけぞりの間は出したまま（一瞬ずつ消えると、かえって見づらい）
// 反撃の間は輪が照準の代わり、倒れた後・操作を止めた後は狙うことが無いので出さない
bool PlayerController::CanAim() const { return isControlEnabled_ && state_ != PlayerState::Counter && state_ != PlayerState::Down; }
```

---

## パート C：`Source/Scripts/Player/AimReticle.h / .cpp`

### `AimReticle.h`（コメントを1行足す）

前：

```cpp
/// <summary>
/// 照準の UI を、PlayerAim の画面の点に置く
/// </summary>
```

後：

```cpp
/// <summary>
/// 照準の UI を、PlayerAim の画面の点に置く
/// <para>PlayerController の CanAim が false の間（反撃の間・倒れた後・勝ち負けが決まった後）は、同じ Entity の Vector Shape を消す</para>
/// </summary>
```

### `AimReticle.cpp`

1. include を2行足す。

前：

```cpp
#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Input/InputManager.h>

#include "Source/Scripts/Player/PlayerAim.h"
```

後：

```cpp
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Input/InputManager.h>

#include "Source/Scripts/Player/PlayerAim.h"
#include "Source/Scripts/Player/PlayerController.h"
```

2. `LateUpdate` の、早期リターンの後に足す。

前：

```cpp
	const PlayerAim* aim = player_.GetComponent<PlayerAim>();
	if (aim == nullptr) {
		return;
	}

	// --- 画面の位置（真ん中 0・端 ±1）を、UI のピクセル（真ん中が 0、上が＋）に直して置く ---
```

後：

```cpp
	const PlayerAim* aim = player_.GetComponent<PlayerAim>();
	if (aim == nullptr) {
		return;
	}

	// --- 出すか（反撃の間・倒れた後・操作を止めた後は消す。決めるのは PlayerController）---
	const PlayerController* controller = player_.GetComponent<PlayerController>();
	const bool isVisible = (controller == nullptr) || controller->CanAim(); // PlayerController が無ければ、いつも出す
	if (VectorShapeComponent* shape = GetComponent<VectorShapeComponent>()) {
		shape->enabled = isVisible;
	}

	// --- 画面の位置（真ん中 0・端 ±1）を、UI のピクセル（真ん中が 0、上が＋）に直して置く ---
```

---

## パート D：`Source/Scripts/Battle/BattleDirector.h / .cpp`

### `BattleDirector.h`（コメント1行）

前：

```cpp
/// <para>決まったら：ポーズを止める → スロー → 普通の速さに戻して倒れるアニメを見せる → 結果の画面（UI Screen）を出す</para>
```

後：

```cpp
/// <para>決まったら：ポーズとプレイヤーの操作を止める → スロー → 普通の速さに戻して倒れるアニメを見せる → 結果の画面（UI Screen）を出す</para>
```

### `BattleDirector.cpp`

1. include を1行足す。

前：

```cpp
#include "Source/Scripts/UI/PauseInput.h"
```

後：

```cpp
#include "Source/Scripts/Player/PlayerController.h"
#include "Source/Scripts/UI/PauseInput.h"
```

2. `Finish` の、ポーズを止める所の下に足す。

前：

```cpp
	// --- スロー（前の速さは覚えておき、戻すときに使う）---
	savedTimeScale_ = Time::GetGameTimeScale();
```

後：

```cpp
	// --- プレイヤーの操作を止める（倒した後に撃つ・回避しない。照準も消える。倒れるアニメ・着地などの体の動きはそのまま）---
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(false);
	}

	// --- スロー（前の速さは覚えておき、戻すときに使う）---
	savedTimeScale_ = Time::GetGameTimeScale();
```

---

## 確かめたこと（作業用コピー）

- Debug・Release・Development のビルド（このファイルのコードと同じ物。足した所に警告なし。PlayerSettings.cpp の C4244 は前から）。
- Release の GameScene で、仮のコード（この md には入れていない）で6秒後にクリアにした：
  - 決まる前：照準の輪が出ている。
  - 決まった直後（スローの間）：照準の輪が消え、プレイヤーはその場で立っている。
  - CLEAR の画面：後ろに照準の輪が見えない。

## 確かめていないこと

- 本物の反撃（ジャスト回避 → 輪の間に照準が消え、着地したら戻る）。`CanAim` が Counter で false になるだけなので、遊んで見てください。
- 本物の被弾で倒れたとき（Down で照準が消える）。

## 後で

- ポーズ画面の間も照準などの UI をまとめて隠したくなったら、エンジンに「画面が開いている間は隠す」しくみを足す（エンジンのチャットで）。
- 戦いの記録（クリアタイム・ジャストの回数）を BattleDirector に足して、クリアの画面に出す。
