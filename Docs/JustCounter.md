参考：
- ベヨネッタのウィッチタイム（ジャスト回避のたびに反撃に入る形）：https://bayonetta.fandom.com/wiki/Witch_Time
- エンジンの `HTTEngine/Docs/Reference/10-Camera.md`（Camera Orbit の「相手を見ながら追う物の後ろに付く（ロックオン）」・Camera Look At の Screen Position・Camera Volume の Saturation）
- エンジンの `HTTEngine/Docs/Reference/13-Time.md`（`SetGameTimeScale`・`GetRealDeltaTime`）・`20-UI.md`（Vector Shape・Text・UI World Follow）・`25-HitDamage.md`（ジャスト判定・Damage Type・`AttackTableSystem::Stagger`）
- 前の md：`Docs/BossAttack.md`（ジャスト回避の入口）・`Docs/AimShoot.md`（PlayerShooter・Aim Point）・`Docs/InputActions.md`（反撃も Fire で読む）

# ジャスト反撃（ジャスト回避 → 頂点で止まる → 輪に合わせて Fire → 撃つ）

今は、ジャスト回避すると `JustCounter::Begin` が「じゃすとー！」とログを出すだけです。ここで反撃の中身を全部入れます。

ジャスト回避で跳ぶと、ジャンプの頂点で止まって待ちます。止まったらスローになり、カメラは背中越しに切り替わり、UI 以外がグレーになります。縮む輪に合わせて Fire（左クリック・RT）を押すと、判定（Just・Great・Good・Miss）ごとの数と倍率で専用の弾を撃ちます。当たったボスは、どの判定でも怯みます。

**エンジンは変えません。** 11/9 に足りなかった3つ（押した瞬間・彩度・Look At の画面の位置）は、今のエンジン（821fedd）に全部あります。

---

## 0. 決まったこと

11/9 に1つずつ決めた形です。★は、今回書くときに決めたことです。

| 話 | 決まり |
|---|---|
| 反撃の入力 | **Fire**（左クリック・RT）を、縮む輪に合わせて押す（`GameInput::IsTriggered("Fire")`） |
| 判定と倍率 | Just ±0.05 秒 ×3・Great ±0.1 秒 ×2・Good ±0.2 秒 ×1.5・Miss ×0.5。早すぎ・押さないは Miss。押さないまま Good の終わりを過ぎたら、自動で Miss |
| 体 | ジャンプの**頂点で止まって**待つ（`PlayerState::Counter`） |
| スロー | **頂点に着いてから**かける。ジャストは跳んだ瞬間に記録し、ジャンプは普通の速さで頂点まで上がる。Character Controller・Animator に Time Mode は足さない |
| ★ 輪と判定の時間 | **止めない時間**（`Time::GetRealDeltaTime`）で進める。スローの速さを変えても、押す人が感じる輪の長さと判定の幅（±0.05 秒など）は変わらない。設計書の秒をそのまま使える |
| カメラ | 背中越し（三分割）に切り替え、UI 以外をグレーにする。反撃用のカメラを有効にする形 |
| ★ 反撃用のカメラの作り | 「プレイヤーの子」ではなく、**Camera Orbit（Target＝Player・Heading＝LookAt）＋ Camera Look At（Target＝Counter Point）** にする。子にするとカメラがプレイヤーの向きと一緒に回り、相手の方を向く保証が無い。エンジンの Reference に、ロックオンのカメラとしてこの組み合わせが書いてある |
| 弾 | 専用の Prefab **CounterBullet**（Damage Type「Counter」）を、判定ごとの表（弾の数・倍率）で撃つ |
| ★ 撃つ所 | `PlayerShooter::Fire` に**弾の Prefab を渡す**引数を足す。普通の弾も反撃の弾も、同じ Fire（弧の形・寿命・高さの上限）で撃つ |
| 狙う点 | 見えない Entity **Counter Point**。相手の AimTarget の点で、高さは杖の先＋Max Aim Height まで（照準と同じ決まり） |
| 怯み | どの判定でも怯む。BossCat の `OnHitTaken` で、Damage Type が決めた種類なら `AttackTableSystem::Stagger` |
| ★ 怯む種類の選び方 | BossCat に **Stagger Damage Type**（Damage Types の一覧から選ぶ）を持たせる。名前の文字をコードに書かない |
| アニメ | 跳んだ瞬間から **Counter** を流し、頂点で「放つ秒」に届く速さにする。構えで止め、撃つと続きを流す |
| 無敵 | 上がる・止まる間はずっと。撃って落ちる間は、回避と同じ決まり（跳んでからの秒 < Dodge Invincible Time） |
| 受け持ち | **PlayerController**＝跳ぶ・止まる・向く・アニメ・無敵。**JustCounter**＝スロー・カメラ・判定・撃つ。**JustCounterView**（`Scripts/UI`）＝輪・Just!・Push!・判定の文字 |
| 後でやる | 必殺ゲージ・ボスの弾を止める・照準の UI を隠す |

---

## 1. 流れ

```
回避ジャンプを押す
 └ PlayerController::StartDodge
     └ HitSystem::TryConsumeJust → ジャストなら JustCounter::Begin（相手を決める・反撃用のカメラを有効に）
         └ true なら PlayerController::StartCounter（Counter のアニメを「放つ秒」に頂点で届く速さで流す）

[Rising]  普通の速さで頂点へ上がる（回避ジャンプと同じ横の動き）。無敵。カメラは Blend Time で切り替わる。「JUST DODGE!」
   │ 上へ進まなくなった（velocity.y <= 0）
   ▼
[Holding] PlayerController：重力を切って止まる・アニメを放つ秒で止める
[Ring]    JustCounter：スロー（Slow Time Scale）・輪が縮む（止めない時間で Ring Seconds）。「PUSH!」
   │ Fire を押した（または Good の終わりを過ぎた）
   ▼
JustCounter::Finish
 ├ スローを戻す → 判定ごとの数・倍率で CounterBullet を撃つ
 ├ 反撃用のカメラを無効に（Main Camera の Blend で戻る）
 └ PlayerController::ReleaseCounterHold（重力を戻す・アニメの続き）

[Falling] 真下へ落ちる → 着地で Move（回避のクールダウン）
弾が当たる → BossCat::OnHitTaken → Damage Type が Counter なら Stagger
```

---

## この段階でやること

| パート | ファイル | 新／変 | 中身 |
|---|---|---|---|
| A | `Source/Scripts/Player/PlayerController.h` | 変（全部差し替え） | `PlayerState::Counter`・`CounterPhase`・反撃の関数と値 |
| B | `Source/Scripts/Player/PlayerController.cpp` | 変（前/後） | 上がる・止まる・落ちる・向く・無敵 |
| C | `Source/Scripts/Player/JustCounter.h / .cpp` | 変（全部差し替え） | 流れの中身 |
| D | `Source/Scripts/Player/PlayerShooter.h / .cpp` | 変（前/後） | Fire に弾の Prefab を渡す |
| E | `Source/Scripts/Enemy/BossCat.h / .cpp` | 変（前/後） | 決めた種類の攻撃で怯む |
| F | `Source/Scripts/UI/JustCounterView.h / .cpp` | 新 | 輪と文字 |
| G | VS のプロジェクト | — | F を入れる |
| H | エディタ | — | Damage Type・Prefab・Counter Point・カメラ・UI・値 |

**写す順番**：A → B → C → D → E → F → G（ビルド）→ H。

---

## パート A：`PlayerController.h`（全部差し替え）

```cpp
#pragma once
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// プレイヤーの操作（歩く・振り向く・回避・ジャスト反撃の体・被弾・倒れる・アニメーションの切り替え）
//=============================================================================

// 前方宣言
class Curve;

// ===== プレイヤーの状態 =====
enum class PlayerState {
	Move,    // 移動
	Dodge,   // 回避
	Counter, // ジャスト反撃（跳ぶ → 頂点で止まる → 撃った後に落ちる）
	Hit,     // ダメージを受けた
	Down,    // 倒れた
};

// ===== ジャスト反撃の体の段階 =====
enum class CounterPhase {
	Rising,  // 頂点へ上がっている
	Holding, // 頂点で止まって、撃つのを待っている
	Falling, // 撃った後、落ちている
};


/// <summary>
/// プレイヤーの操作
/// </summary>
class PlayerController : public Script {
public:
	void Start() override;
	void Update() override;
	void OnHitTaken(const HitInfo& hitInfo) override; // 攻撃を受けたとき
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター =====
	PlayerState GetState() const { return state_; }                 // 現在の状態
	Vector3 GetFacingDirection() const;                             // 向いている向き
	float GetDodgeCooldownRatio() const;                            // 回避の残りクールタイムの割合
	bool IsDodging() const { return state_ == PlayerState::Dodge; } // 回避中か
	bool IsInvincible() const;                                      // 無敵中か
	bool CanDodge() const;                                          // 回避を始められるか
	bool CanShoot() const { return state_ == PlayerState::Move; }   // 弾を撃てるか
	bool IsCounterHolding() const;                                  // ジャスト反撃で、頂点で止まって待っているか

	// ===== JustCounter から呼ぶ =====
	void ReleaseCounterHold(); // 撃ち終わった：止まるのをやめて落ちる（構えのアニメの続きを流す）

private:
	// ===== 状態ごとの処理 =====
	void StartHit(const HitInfo& hit);
	void StartDown();
	void UpdateMove(CharacterControllerComponent& controller, const Vector3& moveDirection, float deltaTime);
	void UpdateDodge(CharacterControllerComponent& controller, float deltaTime);
	void UpdateHit(CharacterControllerComponent& controller, float deltaTime);
	void StartDodge(CharacterControllerComponent& controller, const Vector3& moveDirection, float deltaTime);
	void StartCounter(float riseTime);                                             // ジャスト回避した：反撃の体を始める（riseTime は頂点に着くまでの秒）
	void UpdateCounter(CharacterControllerComponent& controller, float deltaTime); // ジャスト反撃の体
	void StartCounterHold(CharacterControllerComponent& controller);               // 頂点に着いた：止まる・構えで止める
	void Land();                                                                   // 着地した（回避・反撃の後）

	// ===== 毎フレーム =====
	void UpdateFacing(const Vector3& moveDirection, float deltaTime); // 向き
	void UpdateAnimation(const Vector3& moveDirection);               // 歩きと待機のアニメーション
	void SyncInvincible();                                            // IsInvincible() を HealthのInvincible と同期する
	Vector3 CalcMoveDirection() const;                                // 入力をカメラから見た向きに直す

	// ===== 道具 =====
	static float GetCalcGravity(const CharacterControllerComponent& controller); // 重力の強さ
	float GetCalcDodgeHorizontalSpeed(float elapsed, float deltaTime) const;     // 回避で、elapsed 秒から deltaTime 秒の間に横へ進む速さ
	void ApplyDodgeHorizontal(CharacterControllerComponent& controller, float deltaTime); // 回避ジャンプの横の速さを書いて、跳んでからの秒を進める（回避・反撃の上がる間）
	const Curve& GetDodgeMoveCurve() const;                                      // 回避ジャンプの横の進み方のカーブ
	float GetCalcKnockbackSpeed(float elapsed, float deltaTime) const;           // のけぞりで、elapsed 秒から deltaTime 秒の間に押される速さ
	void DampHorizontalVelocity(CharacterControllerComponent& controller, const Vector3& target, float deltaTime) const; // 横の速さを target へなめらかに近づける
	Vector3 CalcCounterFacing() const;                                           // 反撃の間に向く向き（相手の方。分からなければ今の向き）

	// ===== Inspectorで変える値 =====
	// --- State: Move ---
	float moveSpeed_ = 3.0f;            // 移動速度
	float moveSmoothTime_ = 0.08f;      // 速さが入力に追いつくまでの時間
	float turnSmoothTime_ = 0.06f;      // 向きが入力に追いつくまでの時間
	// --- State: Dodge ---
	float dodgeDistance_ = 4.0f;        // 回避で横に進む距離
	float dodgeHeight_ = 1.2f;          // 回避で上に上がる高さ
	float dodgeCooldown_ = 1.0f;        // 回避のクールタイム
	uint32_t dodgeMoveCurve_ = 0;       // 回避の進み方の.curveの番号
	float dodgeInvincibleTime_ = 0.35f; // 回避の無敵時間
	// --- State: Counter ---
	float counterReleaseTime_ = 0.25f;  // Counter のアニメの「放つ」秒（アニメの中の秒。頂点でここに着くように流し、ここで止めて待つ）
	// --- State: Hit ---
	float hitStunTime_ = 0.4f;          // スタンの時間
	float hitKnockbackDistance_ = 1.0f; // ノックバックの距離

	// ===== 実行中のみ使用 =====
	float facingYaw_ = 0.0f;                      // 向きの角度（度。0のとき ＋Z, 90で ＋X）
	Vector3 dodgeDirection_ = {0.0f, 0.0f, 0.0f}; // 回避の向き
	float dodgeElapsedTime_ = 0.0f;               // 回避を始めてからの時間（反撃の間も数える）
	float dodgeAirTime_ = 0.0f;                   // 平らな地面で着地するまでの時間
	float dodgeCooldownTimer_ = 0.0f;             // 次の回避ジャンプができるまでの残りの時間
	CounterPhase counterPhase_ = CounterPhase::Rising; // ジャスト反撃の体の段階（state_ が Counter の間だけ使う）
	bool savedUseGravity_ = true;                 // 頂点で止まる前の Character Controller の Use Gravity（落ちるときに戻す）
	float hitElapsedTime_ = 0.0f;                 // のけぞりを始めてからの時間
	Vector3 knockbackDirection_ = {0.0f, 0.0f, -1.0f}; // のけぞりのときの押される向き
	PlayerState state_ = PlayerState::Move;       // 状態
};
```

---

## パート B：`PlayerController.cpp`（前/後）

### B-1. include（AnimationPlayer を足す）

前：

```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/Easing.h>
```

後：

```cpp
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Graphics/Animation/AnimationPlayer.h>
#include <HTTEngine/Math/Easing.h>
```

### B-2. アニメの名前

前：

```cpp
constexpr std::string_view kClipDodgeJump = "DodgeJump"; // 回避
```

後：

```cpp
constexpr std::string_view kClipDodgeJump = "DodgeJump"; // 回避
constexpr std::string_view kClipCounter = "Counter";     // ジャスト反撃（構え → 放つ）
```

### B-3. Update の switch に Counter を足す

前：

```cpp
	case PlayerState::Dodge:
		UpdateDodge(*controller, dt);
		break;
	case PlayerState::Hit:
```

後：

```cpp
	case PlayerState::Dodge:
		UpdateDodge(*controller, dt);
		break;
	case PlayerState::Counter:
		UpdateCounter(*controller, dt);
		break;
	case PlayerState::Hit:
```

### B-4. StartDodge の最後から UpdateDodge まで（ジャストで反撃の体へ・反撃の処理を足す）

前（StartDodge の「--- ジャスト回避 ---」から、UpdateDodge の終わりまで）：

```cpp
	// --- ジャスト回避 ---
	JustCandidate just;
	if (HitSystem::TryConsumeJust(gameObject.handle, just)) {
		if (JustCounter* counter = GetComponent<JustCounter>()) {
			counter->Begin(just);
		} else {
			LogManager::Warning("ジャスト回避したが、JustCounter が付いていない（プレイヤーの Entity に足してください）");
		}
	}
}

// ===== 回避（Update）=====
void PlayerController::UpdateDodge(CharacterControllerComponent& controller, float deltaTime) {
	// --- 着地 ---
	if (controller.IsGrounded()) {
		state_ = PlayerState::Move;
		dodgeCooldownTimer_ = dodgeCooldown_; // クールダウン発生
		return;
	}

	// --- 横の速さ --
	if (dodgeElapsedTime_ < dodgeAirTime_) {
		const Vector3 horizontal = dodgeDirection_ * GetCalcDodgeHorizontalSpeed(dodgeElapsedTime_, deltaTime);
		controller.velocity.x = horizontal.x;
		controller.velocity.z = horizontal.z;
	}
	dodgeElapsedTime_ += deltaTime;
}
```

後：

```cpp
	// --- ジャスト回避：JustCounter が反撃を始めたら、体も反撃に切り替える ---
	JustCandidate just;
	if (HitSystem::TryConsumeJust(gameObject.handle, just)) {
		JustCounter* counter = GetComponent<JustCounter>();
		if (counter == nullptr) {
			LogManager::Warning("ジャスト回避したが、JustCounter が付いていない（プレイヤーの Entity に足してください）");
		} else if (counter->Begin(just)) {
			StartCounter(upSpeed / gravity); // 頂点に着くまでの秒（v = gt）
		}
	}
}

// ===== 回避（Update）=====
void PlayerController::UpdateDodge(CharacterControllerComponent& controller, float deltaTime) {
	// --- 着地 ---
	if (controller.IsGrounded()) {
		Land();
		return;
	}

	// --- 横の速さ --
	ApplyDodgeHorizontal(controller, deltaTime);
}

// ===== ジャスト反撃（Start）=====
void PlayerController::StartCounter(float riseTime) {
	state_ = PlayerState::Counter;
	counterPhase_ = CounterPhase::Rising;

	// --- アニメーション：頂点に着いたときに「放つ」秒へ届く速さで流す ---
	const float animSpeed = (riseTime > 0.0f) ? counterReleaseTime_ / riseTime : 1.0f;
	AnimationSystem::Play(gameObject.handle, kClipCounter, false, animSpeed);
	AnimationSystem::Restart(gameObject.handle);
}

// ===== ジャスト反撃（Update）=====
void PlayerController::UpdateCounter(CharacterControllerComponent& controller, float deltaTime) {
	switch (counterPhase_) {
	case CounterPhase::Rising:
		// --- 回避ジャンプと同じに上がり、上へ進まなくなったら（頂点・天井・段に乗った）止まる ---
		ApplyDodgeHorizontal(controller, deltaTime);
		if (controller.velocity.y <= 0.0f || controller.IsGrounded()) {
			StartCounterHold(controller);
		}
		break;
	case CounterPhase::Holding:
		// --- 撃つまで止まる（JustCounter が ReleaseCounterHold を呼ぶ）---
		controller.velocity = {0.0f, 0.0f, 0.0f};
		dodgeElapsedTime_ += deltaTime;
		break;
	case CounterPhase::Falling:
		// --- 真下へ落ちる ---
		if (controller.IsGrounded()) {
			Land();
			return;
		}
		dodgeElapsedTime_ += deltaTime;
		break;
	}
}

// ===== ジャスト反撃：頂点で止まる =====
void PlayerController::StartCounterHold(CharacterControllerComponent& controller) {
	counterPhase_ = CounterPhase::Holding;

	// --- 重力を切って止まる（落ちるときに戻す）---
	savedUseGravity_ = controller.useGravity;
	controller.useGravity = false;
	controller.velocity = {0.0f, 0.0f, 0.0f};

	// --- アニメーション：「放つ」秒の構えで止める（頂点に着くのが少しずれても、同じ構えになる）---
	if (AnimationPlayer* player = AnimationSystem::GetPlayer(gameObject.handle)) {
		player->SetTime(counterReleaseTime_);
		player->SetPaused(true);
	}
}

// ===== 着地 =====
void PlayerController::Land() {
	state_ = PlayerState::Move;
	dodgeCooldownTimer_ = dodgeCooldown_; // クールダウン発生
}
```

### B-5. UpdateFacing（反撃の間は相手の方を向く）

前：

```cpp
	} else if (state_ == PlayerState::Dodge) {
		target = dodgeDirection_;
	}
```

後：

```cpp
	} else if (state_ == PlayerState::Dodge) {
		target = dodgeDirection_;
	} else if (state_ == PlayerState::Counter) {
		target = CalcCounterFacing(); // 相手の方へ（Turn Smooth Time でなめらかに）
	}
```

### B-6. 道具を2つ足す（GetCalcDodgeHorizontalSpeed のすぐ下）

前：

```cpp
	return dodgeDistance_ * (to - from) / deltaTime;
}
```

後：

```cpp
	return dodgeDistance_ * (to - from) / deltaTime;
}

// ===== 回避ジャンプの横の速さを書いて、跳んでからの秒を進める =====
void PlayerController::ApplyDodgeHorizontal(CharacterControllerComponent& controller, float deltaTime) {
	if (dodgeElapsedTime_ < dodgeAirTime_) {
		const Vector3 horizontal = dodgeDirection_ * GetCalcDodgeHorizontalSpeed(dodgeElapsedTime_, deltaTime);
		controller.velocity.x = horizontal.x;
		controller.velocity.z = horizontal.z;
	}
	dodgeElapsedTime_ += deltaTime;
}

// ===== 反撃の間に向く向き =====
Vector3 PlayerController::CalcCounterFacing() const {
	const JustCounter* counter = GetComponent<JustCounter>();
	Vector3 point = {0.0f, 0.0f, 0.0f};
	if (counter == nullptr || !counter->TryGetTargetPoint(point)) {
		return GetFacingDirection(); // 相手が分からない：今の向きのまま
	}
	const Vector3 toTarget = point - GetWorldPosition(transform);
	const Vector3 flat = {toTarget.x, 0.0f, toTarget.z};
	return (LengthSq(flat) > 0.0001f) ? Normalize(flat) : GetFacingDirection(); // 真上・真下にいるときは向きが決まらない
}
```

### B-7. IsInvincible を書き直し、反撃の2つを足す

前：

```cpp
bool PlayerController::IsInvincible() const { return state_ == PlayerState::Dodge && dodgeElapsedTime_ < dodgeInvincibleTime_; }
```

後：

```cpp
bool PlayerController::IsInvincible() const {
	const bool isDodgeInvincible = dodgeElapsedTime_ < dodgeInvincibleTime_; // 跳んでから Dodge Invincible Time の間
	switch (state_) {
	case PlayerState::Dodge:
		return isDodgeInvincible;
	case PlayerState::Counter:
		return counterPhase_ != CounterPhase::Falling || isDodgeInvincible; // 上がる・止まる間はずっと。落ちる間は回避と同じ
	case PlayerState::Move:
	case PlayerState::Hit:
	case PlayerState::Down:
		break;
	}
	return false;
}

// ===== ジャスト反撃で、頂点で止まって待っている =====
bool PlayerController::IsCounterHolding() const { return state_ == PlayerState::Counter && counterPhase_ == CounterPhase::Holding; }

// ===== ジャスト反撃：撃ち終わったので落ちる =====
void PlayerController::ReleaseCounterHold() {
	// --- 早期リターン ---
	if (!IsCounterHolding()) {
		return; // 止まっていない
	}
	counterPhase_ = CounterPhase::Falling;

	// --- 重力を戻す ---
	if (CharacterControllerComponent* controller = GetComponent<CharacterControllerComponent>()) {
		controller->useGravity = savedUseGravity_;
	}

	// --- アニメーション：構えの続き（放つ）を普通の速さで流す ---
	if (AnimationPlayer* player = AnimationSystem::GetPlayer(gameObject.handle)) {
		player->SetSpeed(1.0f);
		player->SetPaused(false);
	}
}
```

### B-8. Fields

前：

```cpp
	ui.Field("Dodge Invincible Time", dodgeInvincibleTime_, AtLeast(0.0f).Tip("回避の無敵時間"));
```

後：

```cpp
	ui.Field("Dodge Invincible Time", dodgeInvincibleTime_, AtLeast(0.0f).Tip("回避の無敵時間"));
	// --- State: Counter ---
	ui.Field("Counter Release Time", counterReleaseTime_, AtLeast(0.0f).Tip("Counter のアニメの「放つ」秒（アニメの中の秒。頂点でここに着くように流し、ここで止めて待つ）"));
```

### 解説：頂点で止まる作り

- **頂点の見つけ方**：Character Controller は空中で毎フレーム `velocity.y` に重力を足します。上がっている間は `velocity.y > 0`、頂点を過ぎると 0 以下になるので、そこで止めます。天井に頭が当たった・段に乗った（`IsGrounded`）ときも同じに止めます（止まらないと、JustCounter が輪を出せずに待ち続けるため）。
- **止め方**：速さを 0 にするだけだと、次のフレームに重力がまた足されて少しずつ落ちます。そこで止まる間だけ **Use Gravity を切り**、落ちるときに元の値（`savedUseGravity_`）へ戻します。Freeze Position Y でも止まりますが、「重力で落ちない」が目的なので Use Gravity にしました。
- **アニメ**：`counterReleaseTime_ / riseTime` の速さで流すと、頂点に着く秒（`riseTime`）にちょうど「放つ秒」に届きます。頂点の見つけ方がフレーム単位なので少しずれますが、止めるときに `SetTime` で放つ秒にそろえるので、構えはいつも同じになります。
- **上がる間の横の動き**は回避ジャンプと同じ（`ApplyDodgeHorizontal` を回避と反撃で共有）。落ちる間は横の速さを書かないので、真下へ落ちます。

---

## パート C：`JustCounter.h / .cpp`（全部差し替え）

### C-1. `Source/Scripts/Player/JustCounter.h`

```cpp
#pragma once
#include <array>
#include <optional>

#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

//=============================================================================
// ジャスト反撃の流れを受け持つ（スロー・カメラ・縮む輪の判定・撃つ）
//=============================================================================
// 入口：PlayerController が回避ジャンプを始めた瞬間に HitSystem::TryConsumeJust し、ジャストなら Begin を呼ぶ
// 体（跳ぶ・頂点で止まる・向く・アニメ・無敵）は PlayerController、輪と文字の見た目は JustCounterView が受け持つ

// ===== 反撃の流れの段階 =====
enum class JustCounterPhase {
	Idle,   // 反撃していない
	Rising, // 頂点へ上がっている（普通の速さ。カメラを切り替えている途中）
	Ring,   // 頂点で止まり、スローの中で輪が縮んでいる（Fire を押すのを待つ）
};

// ===== 判定 =====
enum class CounterJudge {
	Just,  // ぴったり
	Great, // 近い
	Good,  // 少しずれた
	Miss,  // 外した・早すぎ・押さなかった
};
inline constexpr size_t kCounterJudgeCount = 4; // 判定の数（CounterJudge の数）

// ===== 判定ごとに撃つ弾 =====
struct CounterReward {
	int bulletCount = 1;      // 弾の数
	float damageScale = 1.0f; // ダメージの倍率
};


/// <summary>
/// ジャスト反撃の流れ
/// </summary>
class JustCounter : public Script {
public:
	void Update() override;
	void OnDisable() override;
	void Fields(ComponentUI& ui) override;

	// ===== PlayerController から呼ぶ =====
	/// <summary>
	/// ジャスト反撃を始める
	/// </summary>
	/// <param name="just">よけた攻撃</param>
	/// <returns>始めたか（もう反撃の途中・Inspector の入れ忘れ・相手が居ないなら false。体は普通の回避のまま）</returns>
	bool Begin(const JustCandidate& just);

	// ===== ゲッター（PlayerController・JustCounterView が読む）=====
	bool IsActive() const { return phase_ != JustCounterPhase::Idle; }    // 反撃の流れの途中か
	JustCounterPhase GetPhase() const { return phase_; }                  // 今の段階
	float GetRingProgress() const;                                        // 輪の進み（0：出た瞬間・1：押す時。その後は 1 より大きい）
	std::optional<CounterJudge> GetLastJudge() const { return lastJudge_; } // 最後の判定（まだ無い・次の反撃が始まったら無し）
	float GetTimeSinceResult() const { return timeSinceResult_; }         // 最後の判定からの秒（止めない時間）
	bool TryGetTargetPoint(Vector3& out) const;                           // 狙う点（反撃の途中だけ true）

private:
	// ===== 段階ごとの処理 =====
	void StartRing();                   // 頂点に着いた：スローにして輪を出す
	void UpdateRing(float realDeltaTime); // 輪を進めて、Fire を押したか見る
	void Finish(CounterJudge judge);    // 判定が決まった：撃つ・元に戻す
	void End();                         // 反撃を終える（スロー・カメラ・体を元に戻す。途中で無効になったときも）

	// ===== 道具 =====
	CounterJudge Judge(float offset) const; // 押した時と押す時のずれ（秒。マイナスが早い）から判定を出す
	void UpdateCounterPoint();              // Counter Point を相手の狙う点に置く
	void SetCameraActive(bool isActive);    // 反撃用のカメラを有効・無効にする

	// ===== Inspectorで変える値 =====
	GameObject counterCamera_;         // 反撃用のカメラ（無効にして置く。反撃の間だけ有効にする）
	GameObject counterPoint_;          // 弾と反撃用のカメラが狙う点を書く Entity
	uint32_t counterBulletPrefab_ = 0; // 反撃で撃つ弾の Prefab
	float slowTimeScale_ = 0.2f;       // 輪の間のスローの速さ（1 で普通）
	float ringSeconds_ = 0.8f;         // 輪が出てから押す時までの秒（止めない時間。スローの速さで変わらない）
	float justWindow_ = 0.05f;         // 押す時からこの秒のずれまで Just
	float greatWindow_ = 0.1f;         // この秒のずれまで Great
	float goodWindow_ = 0.2f;          // この秒のずれまで Good（遅れてこの秒を過ぎたら、押さなくても Miss）
	std::array<CounterReward, kCounterJudgeCount> rewards_ = {{
	    {8, 3.0f}, // Just
	    {6, 2.0f}, // Great
	    {4, 1.5f}, // Good
	    {2, 0.5f}, // Miss
	}}; // 判定ごとに撃つ弾（数・倍率）

	// ===== 実行中だけの値 =====
	JustCounterPhase phase_ = JustCounterPhase::Idle; // 今の段階
	Handle<Entity> target_;                           // 狙う相手（AimTarget の持ち主。無ければよけた攻撃を撃った本人）
	float ringElapsed_ = 0.0f;                        // 輪が出てからの秒（止めない時間）
	float savedTimeScale_ = 1.0f;                     // スローにする前のゲームの時間の速さ（戻すときに使う）
	std::optional<CounterJudge> lastJudge_;           // 最後の判定
	float timeSinceResult_ = 0.0f;                    // 最後の判定からの秒（止めない時間）
};
```

### C-2. `Source/Scripts/Player/JustCounter.cpp`

```cpp
#include "JustCounter.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>

#include "PlayerAim.h"
#include "PlayerController.h"
#include "PlayerShooter.h"
#include "Source/Scripts/Combat/AimTarget.h"
#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(JustCounter, "Player");

namespace {
// ===== 判定の名前（ログ用）=====
constexpr std::array<std::string_view, kCounterJudgeCount> kJudgeNames = {"Just", "Great", "Good", "Miss"};
} // namespace


//=============================================================================
// 開始
//=============================================================================
bool JustCounter::Begin(const JustCandidate& just) {
	// --- 早期リターン ---
	if (IsActive()) {
		return false; // もう反撃の途中
	}
	if (!counterPoint_ || counterBulletPrefab_ == 0 || GetComponent<PlayerShooter>() == nullptr) {
		LogManager::Warning("JustCounter：Counter Point・Counter Bullet Prefab・PlayerShooter のどれかが無いので、反撃しません");
		return false;
	}

	// --- 狙う相手（よけた攻撃を撃った本人か、その親の AimTarget）---
	const Handle<Entity> owner = FindAimTargetOwner(just.instigator);
	target_ = EntityManager::IsAlive(owner) ? owner : just.instigator;
	if (!EntityManager::IsAlive(target_)) {
		return false; // 撃った本人がもう居ない
	}

	// --- 始める ---
	phase_ = JustCounterPhase::Rising;
	ringElapsed_ = 0.0f;
	lastJudge_.reset(); // 前の判定の文字を消す
	UpdateCounterPoint();
	SetCameraActive(true); // 上がる間に、反撃用のカメラへ補間する
	LogManager::Log(std::format("ジャスト回避：{} の攻撃をよけた → 反撃", GameObject{target_}.GetName()));
	return true;
}


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム =====
void JustCounter::Update() {
	const float realDeltaTime = Time::GetRealDeltaTime(); // スロー・ヒットストップが掛からない時間（輪は押す人の時間で進める）
	timeSinceResult_ += realDeltaTime;

	// --- 早期リターン ---
	if (!IsActive()) {
		return;
	}
	const PlayerController* controller = GetComponent<PlayerController>();
	if (controller == nullptr || controller->GetState() != PlayerState::Counter) {
		End(); // 体が反撃をやめた（付け忘れ・別の状態へ移った）
		return;
	}

	// --- 段階ごと ---
	UpdateCounterPoint();
	switch (phase_) {
	case JustCounterPhase::Rising:
		if (controller->IsCounterHolding()) {
			StartRing(); // 頂点に着いた
		}
		break;
	case JustCounterPhase::Ring:
		UpdateRing(realDeltaTime);
		break;
	case JustCounterPhase::Idle:
		break;
	}
}

// ===== 無効になった・消える：途中なら元に戻す =====
void JustCounter::OnDisable() {
	if (IsActive()) {
		End();
	}
}


//=============================================================================
// 段階ごとの処理
//=============================================================================
// ===== 頂点に着いた：スローにして輪を出す =====
void JustCounter::StartRing() {
	phase_ = JustCounterPhase::Ring;
	ringElapsed_ = 0.0f;
	savedTimeScale_ = Time::GetGameTimeScale();
	Time::SetGameTimeScale(slowTimeScale_);
}

// ===== 輪を進めて、Fire を押したか見る =====
void JustCounter::UpdateRing(float realDeltaTime) {
	ringElapsed_ += realDeltaTime;
	const float offset = ringElapsed_ - ringSeconds_; // 押す時からのずれ（マイナスが早い）

	// --- 押した：その時のずれで判定 ---
	if (GameInput::IsTriggered(InputActionNames::kFire)) { // 押した瞬間（左クリック・RT）
		Finish(Judge(offset));
		return;
	}

	// --- 押さないまま Good の終わりを過ぎた ---
	if (offset > goodWindow_) {
		Finish(CounterJudge::Miss);
	}
}

// ===== 判定が決まった：撃つ・元に戻す =====
void JustCounter::Finish(CounterJudge judge) {
	// --- スローを戻してから撃つ（弾は普通の速さで飛ぶ）---
	const Handle<Entity> target = target_;
	End();
	lastJudge_ = judge;
	timeSinceResult_ = 0.0f;

	// --- 判定ごとの数・倍率で撃つ ---
	const CounterReward& reward = rewards_[static_cast<size_t>(judge)];
	if (PlayerShooter* shooter = GetComponent<PlayerShooter>()) {
		for (int i = 0; i < reward.bulletCount; ++i) {
			shooter->Fire(counterBulletPrefab_, counterPoint_, reward.damageScale);
		}
	}
	LogManager::Log(std::format("ジャスト反撃：{}（{} 発・×{:.1f}）→ {}", kJudgeNames[static_cast<size_t>(judge)], reward.bulletCount, reward.damageScale,
	                            GameObject{target}.GetName()));
}

// ===== 反撃を終える =====
void JustCounter::End() {
	if (phase_ == JustCounterPhase::Ring) {
		Time::SetGameTimeScale(savedTimeScale_); // スローを戻す（スローにしたのは輪の間だけ）
	}
	phase_ = JustCounterPhase::Idle;
	SetCameraActive(false);
	if (PlayerController* controller = GetComponent<PlayerController>()) {
		controller->ReleaseCounterHold(); // 止まっていれば落ちる
	}
}


//=============================================================================
// 道具
//=============================================================================
// ===== ずれから判定 =====
CounterJudge JustCounter::Judge(float offset) const {
	const float gap = std::abs(offset);
	if (gap <= justWindow_) {
		return CounterJudge::Just;
	}
	if (gap <= greatWindow_) {
		return CounterJudge::Great;
	}
	if (gap <= goodWindow_) {
		return CounterJudge::Good;
	}
	return CounterJudge::Miss; // 早すぎ
}

// ===== 輪の進み =====
float JustCounter::GetRingProgress() const { return (ringSeconds_ > 0.0f) ? ringElapsed_ / ringSeconds_ : 1.0f; }

// ===== 狙う点 =====
bool JustCounter::TryGetTargetPoint(Vector3& out) const {
	if (!IsActive() || !counterPoint_) {
		return false;
	}
	out = GetWorldPosition(counterPoint_.transform);
	return true;
}

// ===== Counter Point を相手の狙う点に置く =====
void JustCounter::UpdateCounterPoint() {
	// --- 早期リターン ---
	if (!counterPoint_ || !EntityManager::IsAlive(target_)) {
		return;
	}

	// --- 相手の狙う点（AimTarget が無ければ相手の位置）---
	Vector3 point = {0.0f, 0.0f, 0.0f};
	if (!TryGetAimPoint(target_, point)) {
		const TransformComponent* targetTransform = EntityManager::Get<TransformComponent>(target_);
		if (targetTransform == nullptr) {
			return;
		}
		point = GetWorldPosition(*targetTransform);
	}

	// --- 高さは杖の先 ＋ Max Aim Height まで（弾が当たる高さの上限と同じ。照準と同じ決まり）---
	const PlayerShooter* shooter = GetComponent<PlayerShooter>();
	const PlayerAim* aim = GetComponent<PlayerAim>();
	if (shooter != nullptr && aim != nullptr) {
		point.y = (std::min)(point.y, shooter->GetMuzzlePosition().y + aim->GetMaxAimHeight());
	}
	counterPoint_.transform.translation = point; // Counter Point は親を持たない（Translation がそのままワールドの位置）
}

// ===== 反撃用のカメラ =====
void JustCounter::SetCameraActive(bool isActive) {
	if (counterCamera_) {
		counterCamera_.SetActive(isActive); // Priority が高いので、有効な間はこちらが写る（切り替えの補間は Camera の Blend）
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void JustCounter::Fields(ComponentUI& ui) {
	// --- つなぐ物 ---
	ui.Field("Counter Camera###counterCamera", counterCamera_, Tip("反撃用のカメラ（無効にして置く。反撃の間だけ有効にする）"));
	ui.Field("Counter Point###counterPoint", counterPoint_, Tip("弾と反撃用のカメラが狙う点を書く Entity"));
	ui.AssetField("Counter Bullet Prefab###counterBulletPrefab", counterBulletPrefab_, AssetType::Prefab, Tip("反撃で撃つ弾の Prefab"));
	// --- 時間 ---
	ui.Field("Slow Time Scale###slowTimeScale", slowTimeScale_, Range(0.0f, 1.0f).Tip("輪の間のスローの速さ（1 で普通）"));
	ui.Field("Ring Seconds###ringSeconds", ringSeconds_, AtLeast(0.0f).Tip("輪が出てから押す時までの秒（止めない時間。スローの速さで変わらない）"));
	// --- 判定 ---
	ui.Field("Just Window###justWindow", justWindow_, AtLeast(0.0f).Tip("押す時からこの秒のずれまで Just"));
	ui.Field("Great Window###greatWindow", greatWindow_, AtLeast(0.0f).Tip("この秒のずれまで Great"));
	ui.Field("Good Window###goodWindow", goodWindow_, AtLeast(0.0f).Tip("この秒のずれまで Good（遅れてこの秒を過ぎたら、押さなくても Miss）"));
	// --- 判定ごとに撃つ弾 ---
	ui.Field("Just Bullets###justBullets", rewards_[0].bulletCount, AtLeast(0.0f).Tip("Just で撃つ弾の数"));
	ui.Field("Just Damage Scale###justDamageScale", rewards_[0].damageScale, AtLeast(0.0f).Tip("Just の弾のダメージの倍率"));
	ui.Field("Great Bullets###greatBullets", rewards_[1].bulletCount, AtLeast(0.0f).Tip("Great で撃つ弾の数"));
	ui.Field("Great Damage Scale###greatDamageScale", rewards_[1].damageScale, AtLeast(0.0f).Tip("Great の弾のダメージの倍率"));
	ui.Field("Good Bullets###goodBullets", rewards_[2].bulletCount, AtLeast(0.0f).Tip("Good で撃つ弾の数"));
	ui.Field("Good Damage Scale###goodDamageScale", rewards_[2].damageScale, AtLeast(0.0f).Tip("Good の弾のダメージの倍率"));
	ui.Field("Miss Bullets###missBullets", rewards_[3].bulletCount, AtLeast(0.0f).Tip("Miss で撃つ弾の数"));
	ui.Field("Miss Damage Scale###missDamageScale", rewards_[3].damageScale, AtLeast(0.0f).Tip("Miss の弾のダメージの倍率"));
}
```

### 解説：`std::optional`（あまり使っていない STL）

`std::optional<CounterJudge>` は「CounterJudge が1つ入っているか、何も入っていないか」を持つ型です（`<optional>`）。まだ一度も反撃していないときに「Miss」などの嘘の値を入れずに、**「判定がまだ無い」をそのまま書けます**。

```cpp
lastJudge_.reset();          // 空にする
lastJudge_ = CounterJudge::Just; // 入れる
if (judge.has_value()) { ... *judge ... } // 入っているか調べて、* で中身を取り出す
```

### 解説：輪を止めない時間で進める理由

スロー（`SetGameTimeScale(0.2)`）の間、`Time::GetDeltaTime()` は5分の1になります。輪をこの時間で進めると、Ring Seconds 0.8 は押す人にとって 4 秒になり、Just の幅 ±0.05 秒も ±0.25 秒に広がります。スローの速さを調整するたびに判定の手触りまで変わってしまうので、**輪と判定は `Time::GetRealDeltaTime()`（スロー・ヒットストップが掛からない時間）** で進めます。体（Character Controller・Animator）は普通の時間のままです（スローの間は頂点で止まっているので、どちらでも同じに見えます）。

### 解説：Finish の順番

`End()`（スローを戻す・カメラを戻す・体を落とす）を先に呼んでから撃ちます。スローのまま撃つと、弾がゆっくり飛び出してからスローが解けるので、弾の速さが途中で変わって見えます。

---

## パート D：`PlayerShooter.h / .cpp`（前/後）

### D-1. `PlayerShooter.h`

前：

```cpp
	// 弾を1発撃つ
	void Fire(GameObject target, float damageScale = 1.0f);
```

後：

```cpp
	// prefab の弾を1発、target へ撃つ（普通の弾は Bullet Prefab。ジャスト反撃は JustCounter が専用の弾を渡す）
	void Fire(uint32_t prefab, GameObject target, float damageScale = 1.0f);
```

### D-2. `PlayerShooter.cpp`：Update の中

前：

```cpp
	Fire(aim->GetAimPointObject());
```

後：

```cpp
	Fire(bulletPrefab_, aim->GetAimPointObject());
```

### D-3. `PlayerShooter.cpp`：Fire の頭

前：

```cpp
void PlayerShooter::Fire(GameObject target, float damageScale) {
	// --- 早期リターン ---
	if (bulletPrefab_ == 0) {
		LogManager::Warning("PlayerShooter：Bullet Prefab が選ばれていません");
		return;
	}
```

後：

```cpp
void PlayerShooter::Fire(uint32_t prefab, GameObject target, float damageScale) {
	// --- 早期リターン ---
	if (prefab == 0) {
		LogManager::Warning("PlayerShooter：撃つ弾の Prefab が選ばれていません");
		return;
	}
```

### D-4. `PlayerShooter.cpp`：弾を作る

前：

```cpp
	const GameObject bullet = GameObject::Instantiate(bulletPrefab_, muzzle);
```

後：

```cpp
	const GameObject bullet = GameObject::Instantiate(prefab, muzzle);
```

---

## パート E：`BossCat.h / .cpp`（前/後）

### E-1. `BossCat.h`：public

前：

```cpp
	void Start() override;
	void Update() override;
```

後：

```cpp
	void Start() override;
	void Update() override;
	void OnHitTaken(const HitInfo& hit) override; // 攻撃を受けた（怯む種類なら怯む）
	void Fields(ComponentUI& ui) override;
```

### E-2. `BossCat.h`：Inspector の値（「実行中だけの値」の上）

前：

```cpp
	// ===== 実行中だけの値 =====
```

後：

```cpp
	// ===== Inspector で変える値 =====
	int staggerDamageType_ = 0;   // この種類の攻撃を受けたら、どの判定でも怯む（Settings の Damage Types の番号。0 の Default なら怯まない）
	float staggerSeconds_ = 1.5f; // 怯む秒

	// ===== 実行中だけの値 =====
```

### E-3. `BossCat.cpp`：include

前：

```cpp
#include <HTTEngine/Components/Rendering3D/ModelRendererComponent.h>
```

後：

```cpp
#include <HTTEngine/Combat/DamageTypes.h>
#include <HTTEngine/Components/Rendering3D/ModelRendererComponent.h>
```

### E-4. `BossCat.cpp`：一番下（OnStateChanged の後）に足す

```cpp


//=============================================================================
// 攻撃を受けたとき
//=============================================================================
// ===== Stagger Damage Type の攻撃なら、どの判定でも怯む（ジャスト反撃の弾）=====
void BossCat::OnHitTaken(const HitInfo& hit) {
	// --- 早期リターン ---
	if (staggerDamageType_ == DamageTypes::kDefault || hit.damageType != staggerDamageType_) {
		return; // 怯む種類を選んでいない・ほかの種類の攻撃
	}
	AttackTableSystem::Stagger(gameObject.handle, staggerSeconds_); // 怯んでいる途中なら、残りの長い方になる（何発当たっても伸びすぎない）
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void BossCat::Fields(ComponentUI& ui) {
	ui.NameField("Stagger Damage Type###staggerDamageType", staggerDamageType_, DamageTypes::GetNameList(), Tip("この種類の攻撃を受けたら、どの判定でも怯む（Default なら怯まない）"));
	ui.Field("Stagger Seconds###staggerSeconds", staggerSeconds_, AtLeast(0.0f).Tip("怯む秒"));
}
```

### 解説：怯む種類を番号で持つ理由

`DamageTypes::NameToType("Counter")` と名前を書くと、Settings で名前を変えたときに黙って怯まなくなります。Damage Source の Damage Type と同じ `NameField`（Damage Types の一覧から選ぶ欄）にすれば、Inspector で選ぶだけで、名前を変えても番号はそのままです。

`AttackTableSystem::Stagger` は、もう怯んでいる間に呼ぶと「今の残り」と「今から Stagger Seconds」の長い方にします（エンジンの `StaggerNow`）。8発当たっても 8 倍にはなりません。

---

## パート F：`JustCounterView`【新しいファイル】（`Source/Scripts/UI/`）

### F-1. `Source/Scripts/UI/JustCounterView.h`

```cpp
#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// ジャスト反撃の UI（縮む輪・目印の輪・Just!・Push!・判定の文字）
//=============================================================================
// JustCounter の段階を読んで、子の UI を出す・消す・大きさを変えるだけ（判定や時間は JustCounter が持つ）
// 一番上の Entity に付け、子に次の名前の UI を置く：
//   Ring（Vector Shape の Ring。縮む輪）・Ring Target（Vector Shape の Ring。押す時の大きさの目印）
//   Just Text・Push Text・Result Text（Text）

// 前方宣言
class JustCounter;


/// <summary>
/// ジャスト反撃の UI
/// </summary>
class JustCounterView : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	void UpdateRing(const JustCounter* counter, bool isRing); // 輪の大きさ・出す消す
	void UpdateResult(const JustCounter* counter);           // 判定の文字

	// ===== Inspector で変える値 =====
	GameObject player_;             // JustCounter を付けたプレイヤー
	float ringStartSize_ = 360.0f;  // 輪が出た時の直径（ピクセル）
	float ringTargetSize_ = 120.0f; // 押す時の直径（ピクセル。目印の輪もこの大きさ）
	float resultSeconds_ = 0.8f;    // 判定の文字を出しておく秒（止めない時間）

	// ===== 実行中だけの値 =====
	GameObject ring_;       // 縮む輪
	GameObject ringTarget_; // 目印の輪
	GameObject justText_;   // 「Just!」（上がっている間）
	GameObject pushText_;   // 「Push!」（輪の間）
	GameObject resultText_; // 判定の文字
};
```

### F-2. `Source/Scripts/UI/JustCounterView.cpp`

```cpp
#include "JustCounterView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>

#include "Source/Scripts/Player/JustCounter.h"

SCRIPT(JustCounterView, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kRingName = "Ring";               // 縮む輪
constexpr const char* kRingTargetName = "Ring Target";  // 目印の輪
constexpr const char* kJustTextName = "Just Text";      // 「Just!」
constexpr const char* kPushTextName = "Push Text";      // 「Push!」
constexpr const char* kResultTextName = "Result Text";  // 判定の文字

// ===== 判定ごとの文字と色 =====
struct JudgeLook {
	const char* text; // 出す文字
	Vector4 color;    // 文字の色
};
constexpr std::array<JudgeLook, kCounterJudgeCount> kJudgeLooks = {{
    {"JUST!!", {1.0f, 0.85f, 0.2f, 1.0f}}, // Just：金
    {"GREAT!", {0.4f, 0.9f, 1.0f, 1.0f}},  // Great：水色
    {"GOOD", {0.6f, 1.0f, 0.6f, 1.0f}},    // Good：緑
    {"MISS", {0.7f, 0.7f, 0.7f, 1.0f}},    // Miss：灰色
}};

// ===== 出す・消す =====
void SetShapeVisible(const GameObject& object, bool isVisible) {
	if (VectorShapeComponent* shape = object.GetComponent<VectorShapeComponent>()) {
		shape->enabled = isVisible;
	}
}
void SetTextVisible(const GameObject& object, bool isVisible) {
	if (TextComponent* text = object.GetComponent<TextComponent>()) {
		text->enabled = isVisible;
	}
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を名前で探す =====
void JustCounterView::Start() {
	ring_ = gameObject.FindChild(kRingName);
	ringTarget_ = gameObject.FindChild(kRingTargetName);
	justText_ = gameObject.FindChild(kJustTextName);
	pushText_ = gameObject.FindChild(kPushTextName);
	resultText_ = gameObject.FindChild(kResultTextName);
	if (!ring_ || !ringTarget_ || !justText_ || !pushText_ || !resultText_) {
		LogManager::Warning("JustCounterView：子の UI（Ring・Ring Target・Just Text・Push Text・Result Text）のどれかが見つかりません");
	}
}

// ===== 毎フレーム（JustCounter が動いた後）=====
void JustCounterView::LateUpdate() {
	const JustCounter* counter = player_ ? player_.GetComponent<JustCounter>() : nullptr;
	const JustCounterPhase phase = (counter != nullptr) ? counter->GetPhase() : JustCounterPhase::Idle;

	SetTextVisible(justText_, phase == JustCounterPhase::Rising); // ジャスト回避した瞬間から、頂点に着くまで
	SetTextVisible(pushText_, phase == JustCounterPhase::Ring);   // 輪の間
	UpdateRing(counter, phase == JustCounterPhase::Ring);
	UpdateResult(counter);
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== 輪 =====
void JustCounterView::UpdateRing(const JustCounter* counter, bool isRing) {
	SetShapeVisible(ring_, isRing);
	SetShapeVisible(ringTarget_, isRing);
	// --- 早期リターン ---
	if (!isRing || counter == nullptr) {
		return;
	}

	// --- 押す時に目印の大きさ。過ぎても縮み続ける（遅れているのが見える）---
	const float size = (std::max)(0.0f, std::lerp(ringStartSize_, ringTargetSize_, counter->GetRingProgress()));
	if (VectorShapeComponent* shape = ring_.GetComponent<VectorShapeComponent>()) {
		shape->size = {size, size};
	}
	if (VectorShapeComponent* shape = ringTarget_.GetComponent<VectorShapeComponent>()) {
		shape->size = {ringTargetSize_, ringTargetSize_};
	}
}

// ===== 判定の文字 =====
void JustCounterView::UpdateResult(const JustCounter* counter) {
	const std::optional<CounterJudge> judge = (counter != nullptr) ? counter->GetLastJudge() : std::nullopt;
	const bool isVisible = judge.has_value() && counter->GetTimeSinceResult() < resultSeconds_;
	SetTextVisible(resultText_, isVisible);
	// --- 早期リターン ---
	if (!isVisible) {
		return;
	}
	if (TextComponent* text = resultText_.GetComponent<TextComponent>()) {
		const JudgeLook& look = kJudgeLooks[static_cast<size_t>(*judge)];
		text->text = look.text;
		text->color = look.color;
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void JustCounterView::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("JustCounter を付けたプレイヤー"));
	ui.Field("Ring Start Size###ringStartSize", ringStartSize_, AtLeast(0.0f).Tip("輪が出た時の直径（ピクセル）"));
	ui.Field("Ring Target Size###ringTargetSize", ringTargetSize_, AtLeast(0.0f).Tip("押す時の直径（ピクセル。目印の輪もこの大きさ）"));
	ui.Field("Result Seconds###resultSeconds", resultSeconds_, AtLeast(0.0f).Tip("判定の文字を出しておく秒（止めない時間）"));
}
```

### 解説：`std::lerp` で、押す時を過ぎても縮み続ける

`std::lerp(a, b, t)`（`<cmath>`）は `a + (b - a) * t` です。`t` が 1 を超えても止まらずに先へ伸びるので、押す時（`t = 1`）を過ぎると輪は目印より小さくなっていきます（遅れているのが見て分かる）。0 より小さくならないように `max` で止めています。

---

## パート G：VS のプロジェクト

ソリューションエクスプローラーで `Source\Scripts\UI` のフィルターを右クリック → **追加 → 既存の項目** で、`JustCounterView.h`・`JustCounterView.cpp` を入れます（入れ忘れるとリンクエラー）。

ここで **ビルド**します（Debug・Release・Development）。

---

## パート H：エディタ

### H-1. Damage Type「Counter」

**Settings → DamageTypes** の **Type 1** に `Counter` と打ちます（`Parameters/DamageTypes/DamageTypes.json` に保存されます）。

### H-2. 反撃の弾 `CounterBullet.prefab`

1. Project ウィンドウで `resources/prefabs/PlayerBullet.prefab` を複製し、名前を **CounterBullet** にします。
2. 編集モードで開き、次を変えます。

| Entity | Component | 項目 | 値 |
|---|---|---|---|
| CounterBullet | Damage Source | Damage Type | **1: Counter** |
| CounterBullet | Trail | Color | (1, 0.8, 0.3, 1)（金。普通の弾と見分ける） |
| Look | Primitive Renderer | Color | (1, 0.85, 0.4, 1) |

Damage（2）・Hitbox・ImpactEffect はそのままです（ダメージは 2 × 判定の倍率）。

### H-3. Player.prefab

| Component | 項目 | 値 |
|---|---|---|
| JustCounter | Counter Bullet Prefab | `CounterBullet.prefab` |
| PlayerController | Counter Release Time | **Counter のアニメの中で、杖を構えきった秒**（Blender で見る。アニメは 0.58 秒。仮に 0.25） |

ほかの JustCounter の値は既定のまま（Slow Time Scale 0.2・Ring Seconds 0.8・Window 0.05 / 0.1 / 0.2・弾 8/6/4/2・倍率 3/2/1.5/0.5）。

### H-4. Counter Point（GameScene）

Hierarchy の ＋ → **Create Empty**、名前 **Counter Point**。**親は付けない**（Aim Point と同じ。Translation がそのままワールドの位置）。

### H-5. 反撃用のカメラ（GameScene）

Hierarchy の ＋ → **Camera**、名前 **Counter Camera**。親は付けない。**Entity のチェックを外して無効にしておく**（JustCounter が反撃の間だけ有効にします）。

| Component | 項目 | 値 | 理由 |
|---|---|---|---|
| Camera | Field Of View | 50 | |
| Camera | Priority | **10** | Main Camera（0）より上。有効な間はこちらが写る |
| Camera | Blend Style / Time / Ease | **Ease** / 0.35 / OutCubic | 上がっている間に切り替える |
| Camera | Time Mode | **Real** | スローでも切り替え・追いかけが遅くならない |
| Camera Orbit（Add Component → Camera） | Target | Player | |
| | Pivot Offset | (0, 1.2, 0) | 胸の高さを回る中心に |
| | Distance | 5 | |
| | Pitch | 12 | |
| | Heading | **LookAt** | ボス・プレイヤー・カメラが一直線（背中越し） |
| | Yaw | **-25** | 右肩の後ろへずらす。プレイヤーが左下・ボスが右に写る（25 にすると左右が逆になり、プレイヤーがボスに重なった） |
| | Heading Smooth Time / Smooth Time | 0 / 0 | 頂点で止まっているので、遅らせなくてよい |
| Camera Look At | Target | **Counter Point** | |
| | Screen Position | **(0.333, 0.1)** | ボスを右の 1/3 の線に（三分割） |
| | Smooth Time | 0.05 | |
| Camera Volume | Color Adjust → Saturation | **チェックを入れて 0** | グレー（UI には掛からない） |

### H-6. Main Camera（GameScene）

| Component | 項目 | 値 | 理由 |
|---|---|---|---|
| Camera | Blend Style / Time | **Ease** / 0.4 | 反撃用のカメラから戻るとき、すぐ切り替わらずに戻る（戻り方は戻る先のカメラの Blend で決まる） |

### H-7. 輪と文字の UI（GameScene）

Hierarchy に次の木を作ります（全部 **Anchor は Center**。UI World Follow の決まり）。

```
Just Counter View          … Create Empty。Add Component → UI → JustCounterView・UI World Follow
 ├ Ring                    … ＋ → Vector Shape
 ├ Ring Target             … ＋ → Vector Shape
 ├ Just Text               … ＋ → Text
 ├ Push Text               … ＋ → Text
 └ Result Text             … ＋ → Text
```

| Entity | Component | 項目 | 値 |
|---|---|---|---|
| Just Counter View | JustCounterView | Player | Player |
| | | Ring Start Size / Ring Target Size / Result Seconds | 360 / 120 / 0.8 |
| | UI World Follow | Target | **Counter Point**（輪がボスに重なる） |
| | | Offscreen / Edge Margin | ClampToEdge / 120 |
| Ring | Vector Shape | Enabled | **外す**（JustCounterView が出す） |
| | | Shape / Size / Ring Thickness | Ring / (360, 360) / 6 |
| | | Color / Order | (1, 1, 1, 1) / 210 |
| Ring Target | Vector Shape | Enabled | **外す** |
| | | Shape / Size / Ring Thickness | Ring / (120, 120) / 3 |
| | | Color / Order | (1, 0.85, 0.2, 0.8) / 200 |
| Just Text | Transform | Translation | (0, 220, 0) |
| | Text | Enabled / Text | **外す** / `JUST DODGE!` |
| | | Font Size / Color / Order | 48 / (1, 0.85, 0.2, 1) / 220 |
| | | Outline Width / Outline Color | 4 / (0, 0, 0, 1) |
| Push Text | Transform | Translation | (0, -220, 0) |
| | Text | Enabled / Text | **外す** / `PUSH!` |
| | | Font Size / Color / Order | 40 / (1, 1, 1, 1) / 220 |
| | | Outline Width / Outline Color | 4 / (0, 0, 0, 1) |
| Result Text | Transform | Translation | (0, 120, 0) |
| | Text | Enabled / Text | **外す** / `JUST!!`（文字と色はコードが判定ごとに書く） |
| | | Font Size / Order | 64 / 220 |
| | | Outline Width / Outline Color | 5 / (0, 0, 0, 1) |

Result Text は、カメラが Main Camera へ戻った後の見下ろしの画面で出ます。220 だと画面の上で切れたので 120 にしています。

### H-8. シーンの Player（Prefab の上書き）

| Component | 項目 | 値 |
|---|---|---|
| JustCounter | Counter Camera | **Counter Camera** |
| JustCounter | Counter Point | **Counter Point** |

（シーンの Entity への参照なので、Prefab ではなくシーンの Player に入れます。PlayerAim の Aim Point と同じです）

### H-9. Boss

| Component | 項目 | 値 |
|---|---|---|
| BossCat | Stagger Damage Type | **1: Counter** |
| BossCat | Stagger Seconds | 1.5 |

---

## 確かめたこと（作業用コピー）

- Debug・Release・Development のビルド（このファイルのコードと同じ物。足したファイルに警告なし）。
- Release の GameScene で、**ボスの攻撃の Just の範囲に入った瞬間に自動で横へ回避し、押す時ぴったりで自動で押す**仮のコードを入れて動かした（仮のコードはこの md に入れていない）：
  - ジャスト回避 → 頂点で止まる → グレー・背中越し（プレイヤー左下・ボス右 1/3）・縮む輪と目印・PUSH! → Just → CounterBullet 8発（ダメージ 2×3＝6 ずつ、HP 100→52）→ 当たるたびに Stagger が true → カメラ・色が戻り JUST!! が出る、を3回続けて確かめた。
  - 押さないとき：Ring Seconds 0.8 の後 Good の 0.2 秒を過ぎて自動で Miss（2発・×0.5）、Miss でも怯む。
- 仮の回避を「ボスの方へ」跳ばせたときは、頂点でプレイヤーがボスの頭の中に入り、背中越しのカメラから見えなくなった（ボスの飛びかかりの着地点の真上で止まるため）。横へ跳ぶと起きない。

## 確かめていないこと

- 本物の左クリック・RT で押したときの手触り（Ring Seconds・Window の秒）。
- **Counter Release Time** の 0.25 が、Counter のアニメの構えの秒に合っているか（Blender で見て直す）。
- ボスの方へジャスト回避したとき、頂点がボスの体の中になること（上の確かめたことの3つ目）。直すなら、反撃の上がる向きを「ボスから離れる向き」に寄せる・Collider で押し出すなどの相談が要ります。
- Just 1回で HP の約半分（48）減る。倍率・弾の数は遊んで調整してください。

## 後で

- 必殺ゲージ・ボスの弾を止める・照準の UI（Aim Reticle）を反撃の間だけ隠す（11/9 に「後で」と決めた分）。
