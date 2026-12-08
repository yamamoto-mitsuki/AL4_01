#include "PlayerController.h"

#include <cmath>
#include <format>
#include <string_view>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Curve/Curve.h>
#include <HTTEngine/Curve/CurveManager.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Graphics/Animation/AnimationPlayer.h>
#include <HTTEngine/Math/Easing.h>
#include <HTTEngine/Systems/Animation/AnimationSystem.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>
#include <HTTEngine/Systems/Physics/PhysicsSystem.h>

#include "JustCounter.h"
#include "Source/Scripts/Audio/GameSound.h"
#include "Source/Scripts/Combat/Effect/EventEffect.h"
#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(PlayerController, "Player");

namespace {
// ===== アニメの名前（Player.gltf の中の名前。Blender のアクションの名前）=====
constexpr std::string_view kClipIdle = "Idle";           // 待機
constexpr std::string_view kClipRun = "Run";             // 走り
constexpr std::string_view kClipHit = "Hit";             // のけぞり
constexpr std::string_view kClipDown = "Down";           // 倒れる
constexpr std::string_view kClipDodgeJump = "DodgeJump"; // 回避
constexpr std::string_view kClipCounter = "Counter";     // ジャスト反撃（構え → 放つ）

// ===== 演出の Timeline のイベント =====
constexpr std::string_view kEventAnimation = "Animation";         // Value のアニメを1回流す（"名前" か "名前 速さ"）
constexpr std::string_view kEventAnimationLoop = "AnimationLoop"; // Value のアニメを繰り返す
constexpr std::string_view kEventEffect = "Effect";               // Value の Prefab を足元に出す（"パス" か "パス 大きさ"）
constexpr std::string_view kEventSound = "Sound";                 // Value の音を1回鳴らす
constexpr float kEventBlendTime = 0.15f;                          // イベントでアニメを変えるときの混ぜる秒

// ===== 入力 =====
constexpr float kMoveInputDeadzone = 0.1f; // これより小さい入力は「止まっている」扱い（スティックを離したときの小さな揺れ）
constexpr float kRunAnimMinSpeed = 0.5f;   // スティックを少しだけ倒したときの走りのアニメの速さ（倒しきると 1）
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 初期化 =====
void PlayerController::Start() { 
	facingYaw_ = GetEulerAngles(transform).y;  // 置いたときの向きから始める
	AnimationSystem::Play(gameObject.handle, kClipIdle, true, 1.0f);
}

// ===== 更新 =====
void PlayerController::Update() { 
	const float dt = Time::GetDeltaTime();

	// --- 早期リターン ---
	if (dt <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}
	CharacterControllerComponent* controller = GetComponent<CharacterControllerComponent>();
	if (controller == nullptr) {
		return; // CharacterController を付け忘れている
	}

	// --- 共通処理 ---
	dodgeCooldownTimer_ = (std::max)(0.0f, dodgeCooldownTimer_ - dt); // 回避のクールダウンを減らす
	dodgeBufferTimer_ = (std::max)(0.0f, dodgeBufferTimer_ - dt);     // 先に押した回避を覚えておく残りの秒を減らす

	// --- 状態ごとの処理 ---
	const Vector3 moveDirection = CalcMoveDirection();
	switch (state_) { 
	case PlayerState::Move:
		UpdateMove(*controller, moveDirection, dt);
		break;
	case PlayerState::Dodge:
		UpdateDodge(*controller, dt);
		break;
	case PlayerState::Counter:
		UpdateCounter(*controller, dt);
		break;
	case PlayerState::Hit:
		UpdateHit(*controller, dt);
		break;
	case PlayerState::Down:
		DampHorizontalVelocity(*controller, {0.0f, 0.0f, 0.0f}, dt); // 倒れた所で止まる（押し戻しの勢いだけ消していく）
		break;
	}
	UpdateFacing(moveDirection, dt); // 向き
	UpdateAnimation(moveDirection);  // 歩きと待機のアニメーション
	SyncInvincible();                // IsInvincible() を HealthのInvincible と同期する
}


//=============================================================================
// 状態ごとの処理
//=============================================================================
// ===== 歩く =====
void PlayerController::UpdateMove(CharacterControllerComponent& controller, const Vector3& moveDirection, float deltaTime) {
	// --- 横の速さ ---
	DampHorizontalVelocity(controller, moveDirection * moveSpeed_, deltaTime);

	// --- 回避 ---
	// 押した瞬間（Space・A。割り当ては Parameters/Input/InputActions.json）か、着地の少し前に押して覚えている
	const bool isPressed = GameInput::IsTriggered(InputActionNames::kDodge) || dodgeBufferTimer_ > 0.0f;
	if (isPressed && CanDodge()) {
		dodgeBufferTimer_ = 0.0f; // 使った
		StartDodge(controller, moveDirection, deltaTime);
	}
}

// ==== 回避（Start）=====
void PlayerController::StartDodge(CharacterControllerComponent& controller, const Vector3& moveDirection, float deltaTime) { 
	const float gravity = GetCalcGravity(controller);
	// --- 早期リターン ---
	if (gravity <= 0.0f || dodgeHeight_ <= 0.0f) {
		return; // 重力なし・高さ0
	}

	// --- 共通処理 ---
	const float upSpeed = std::sqrtf(2.0f * gravity * dodgeHeight_); // 上に上がる速さ（v^2 = 2gh）
	dodgeAirTime_ = 2.0f * upSpeed / gravity;
	state_ = PlayerState::Dodge; // 回避状態に
	dodgeElapsedTime_ = 0.0f;    // 経過時間リセット
	++dodgeCount_;               // 回数
	dodgeDirection_ = (LengthSq(moveDirection) > 0.0f) ? Normalize(moveDirection) : GetFacingDirection(); // 入力の向きを反映
	controller.velocity = dodgeDirection_ * GetCalcDodgeHorizontalSpeed(0.0f, deltaTime) + Vector3{0.0f, upSpeed, 0.0f}; // 上の速さは最初のみ
	GameSound::Play(dodgeSound_);

	// --- アニメーション ---
	const float animSpeed = AnimationSystem::CalcSpeedToFit(gameObject.handle, kClipDodgeJump, dodgeAirTime_); // 着地するまでの時間に合わせる
	AnimationSystem::Play(gameObject.handle, kClipDodgeJump, false, animSpeed);
	AnimationSystem::Restart(gameObject.handle);

	// --- ジャスト回避：JustCounter が反撃を始めたら、体も反撃に切り替える ---
	JustCandidate just;
	if (HitSystem::TryConsumeJust(gameObject.handle, just)) {
		JustCounter* counter = GetComponent<JustCounter>();
		if (counter == nullptr) {
			LogManager::Warning("ジャスト回避したが、JustCounter が付いていない（プレイヤーの Entity に足してください）");
		} else if (counter->Begin(just) && counter->IsActive()) {
			StartCounter(upSpeed / gravity); // 手動の反撃だけ、体も反撃に（頂点に着くまでの秒 v = gt）。自動ならもう撃ち終わっているので、普通の回避のまま
		}
	}
}

// ===== 回避（Update）=====
void PlayerController::UpdateDodge(CharacterControllerComponent& controller, float deltaTime) {
	// --- 空中で押した回避を覚える（着地した瞬間に出す）---
	if (GameInput::IsTriggered(InputActionNames::kDodge)) {
		dodgeBufferTimer_ = dodgeBufferTime_;
	}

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
	GameSound::Play(landSound_);
}

// ===== のけぞり（Start）=====
void PlayerController::StartHit(const HitInfo& hit) { 
	state_ = PlayerState::Hit; // 状態変更
	hitElapsedTime_ = 0.0f;    // 経過時間リセット

	// --- 押し戻しの向き ---
	const Vector3 direction = {hit.direction.x, 0.0f, hit.direction.z};
	knockbackDirection_ = (LengthSq(direction) > 0.0001f) ? Normalize(direction) : GetFacingDirection() * -1.0f; // 真上・真下からの攻撃は向きが決まらないので、後ろへ

	// --- アニメーション ---
	const float animSpeed = AnimationSystem::CalcSpeedToFit(gameObject.handle, kClipHit, hitStunTime_); // のけぞりの時間に合わせる
	AnimationSystem::Play(gameObject.handle, kClipHit, false, animSpeed);
	AnimationSystem::Restart(gameObject.handle);
}

// ===== のけぞり（Update）=====
void PlayerController::UpdateHit(CharacterControllerComponent& controller, float deltaTime) {
	// --- のけぞりの横の速さ ---
	const Vector3 horizontal = knockbackDirection_ * GetCalcKnockbackSpeed(hitElapsedTime_, deltaTime);
	controller.velocity.x = horizontal.x;
	controller.velocity.z = horizontal.z;
	hitElapsedTime_ += deltaTime;
	if (hitElapsedTime_ >= hitStunTime_) {
		state_ = PlayerState::Move;
	}
}

// ===== 倒れる（Start）=====
void PlayerController::StartDown() {
	state_ = PlayerState::Down;
	AnimationSystem::Play(gameObject.handle, kClipDown, false, 1.0f);
	AnimationSystem::Restart(gameObject.handle);
}


//=============================================================================
// 攻撃を受けたとき
//=============================================================================
void PlayerController::OnHitTaken(const HitInfo& hit) {
	if (state_ == PlayerState::Down) {
		return; // 既に負け
	}
	LogManager::Log(std::format("被弾：{}（{} 減って、残り {}）", GameObject{hit.hitbox}.GetName(), hit.damage, hit.healthAfter));
	GameSound::Play(hurtSound_);
	if (hitEffectPrefab_ != 0) {
		GameObject::Instantiate(hitEffectPrefab_, hit.point); // 当たった所（Hurtbox の芯の、攻撃に一番近い点）
	}
	if (hit.isDefeated) {
		StartDown(); // HP0
	} else {
		StartHit(hit);
	}
}


//=============================================================================
// 演出（Timeline のイベント・置き直し）
//=============================================================================
// ===== イベントの名前で、アニメ・エフェクト・音を出す =====
// Animation・AnimationLoop：Value は「アニメの名前」か「アニメの名前 速さ」（例："Counter 0.3"）。流した後は歩き・待機のアニメに戻さない
// Effect：Value は「Prefab のパス」か「パス 大きさ」。足元に出す / Sound：Value は音のパス
// いつ・どれにするかは .timeline に書く（ここは「言われた物にする」だけ。操作を止めている演出の間に使う）
void PlayerController::OnTimelineEvent(const TimelineEvent& event) {
	if (event.name == kEventAnimation || event.name == kEventAnimationLoop) {
		float speed = 1.0f;
		const std::string clip(EventEffect::SplitNumber(event.value, speed));
		if (!AnimationSystem::Play(gameObject.handle, clip, event.name == kEventAnimationLoop, speed, kEventBlendTime)) {
			LogManager::Warning(std::format("PlayerController：アニメを流せません: {}", event.value));
			return;
		}
		AnimationSystem::Restart(gameObject.handle, kEventBlendTime); // 同じアニメでも最初から
		isAnimationScripted_ = true;
		return;
	}
	if (event.name == kEventEffect) {
		EventEffect::Spawn(event.value, GetWorldPosition(transform));
		return;
	}
	if (event.name == kEventSound) {
		EventEffect::PlayEventSound(event.value);
	}
}

// ===== 向きをすぐ変える（Update が毎フレーム facingYaw_ で向きを書くので、Transform だけでなくこちらも変える）=====
void PlayerController::SetFacingYaw(float yaw) {
	facingYaw_ = yaw;
	SetEulerAngles(transform, {0.0f, facingYaw_, 0.0f});
}


//=============================================================================
// 毎フレーム（状態によらない）
//=============================================================================
// ===== 入力をカメラから見た向きに直す =====
Vector3 PlayerController::CalcMoveDirection() const { 
	if (!isControlEnabled_) {
		return {0.0f, 0.0f, 0.0f}; // 操作を止めている（勝ち負けが決まった後）。歩く入力は無いものとして、その場で止まる
	}
	const Vector2 input = GameInput::GetVector2(InputActionNames::kMove); // WASD・矢印キー・左スティック（割り当ては Parameters/Input/InputActions.json）
	// --- 早期リターン ---
	if (Length(input) < kMoveInputDeadzone) {
		return {0.0f, 0.0f, 0.0f}; // 入力なし
	}

	// --- カメラの前を地面に平らにした向き ---
	Vector3 forward = {0.0f, 0.0f, 1.0f};
	if (const Camera* camera = CameraSystem::GetMainCamera()) {
		const Matrix4x4& view = camera->GetViewMatrix();
		const Vector3 flatForward = {view.m[0][2], 0.0f, view.m[2][2]};
		// 真下を向いてるとき
		if (LengthSq(flatForward) > 0.0001f) {
			forward = Normalize(flatForward);
		}
	}
	const Vector3 right = {forward.z, 0.0f, -forward.x};
	return right * input.x + forward * input.y;
}

// ===== 向き =====
void PlayerController::UpdateFacing(const Vector3& moveDirection, float deltaTime) { 
	Vector3 target = {0.0f, 0.0f, 0.0f};
	if (state_ == PlayerState::Move) {
		target = moveDirection;
	} else if (state_ == PlayerState::Dodge) {
		target = dodgeDirection_;
	} else if (state_ == PlayerState::Counter) {
		target = CalcCounterFacing(); // 相手の方へ（Turn Smooth Time でなめらかに）
	}
	// --- 今の角度から一番近い回り方で ---
	if (Length(target) > 0.0f) {
		const float targetYaw = MathUtility::DirectionToYaw(target);
		const float rate = IsDodging() ? 1.0f : MathUtility::CalcSmoothRate(deltaTime, turnSmoothTime_);
		facingYaw_ = std::remainder(facingYaw_ + MathUtility::DeltaAngle(facingYaw_, targetYaw) * rate, 360.0f);
	}
	SetEulerAngles(transform, {0.0f, facingYaw_, 0.0f});
}

// ===== 歩きと待機のアニメーション =====
void PlayerController::UpdateAnimation(const Vector3& moveDirection) { 
	// --- 早期リターン ---
	if (state_ != PlayerState::Move || isAnimationScripted_) {
		return; // 歩き状態のみ（演出のイベントでアニメを流した後は、そのまま）
	}
	
	// --- 倒し具合で再生速度を調整 ---
	const float moveAmount = Length(moveDirection); // スティックの倒し具合
	if (moveAmount > 0.0f) {
		AnimationSystem::Play(gameObject.handle, kClipRun, true, std::lerp(kRunAnimMinSpeed, 1.0f, moveAmount));
	} else {
		AnimationSystem::Play(gameObject.handle, kClipIdle, true, 1.0f);
	}
}

// ===== 無敵をHealthに写す =====
void PlayerController::SyncInvincible() {
	if (HealthComponent* health = GetComponent<HealthComponent>()) {
		health->invincible = IsInvincible();
	}
}


//=============================================================================
// 道具
//=============================================================================
// ===== 重力の強さ =====
float PlayerController::GetCalcGravity(const CharacterControllerComponent& controller) {
	if (!controller.useGravity) {
		return 0.0f;
	}
	return Length(PhysicsSystem::GetGravity()) * controller.gravityScale;
}

// ===== 回避で、 elapsed 秒から deltaTime 秒の間に横へ進む速さ =====
float PlayerController::GetCalcDodgeHorizontalSpeed(float elapsed, float deltaTime) const {
	// --- 早期リターン ---
	if (dodgeAirTime_ <= 0.0f || deltaTime <= 0.0f) {
		return 0.0f;
	}
	const Curve& curve = GetDodgeMoveCurve();
	const float from = curve.Evaluate(elapsed / dodgeAirTime_);
	const float to = curve.Evaluate((elapsed + deltaTime) / dodgeAirTime_);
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

// ===== 回避の横の進み方のカーブ =====
const Curve& PlayerController::GetDodgeMoveCurve() const {
	if (const Curve* curve = CurveManager::Get(dodgeMoveCurve_)) {
		return *curve;
	}
	// 未選択
	static const Curve kDefaultCurve = Curve::FromEase(Ease::Type::InOutSine);
	return kDefaultCurve;
}

// ===== のけぞりで、elapsed 秒から deltaTime 秒の間に押される速さ =====
float PlayerController::GetCalcKnockbackSpeed(float elapsed, float deltaTime) const {
	if (hitStunTime_ <= 0.0f || deltaTime <= 0.0f) {
		return 0.0f; // スタン終了
	}
	const auto progress = [this](float time) { return Ease::Apply((std::min)(time / hitStunTime_, 1.0f), Ease::Type::OutQuad); };
	return hitKnockbackDistance_ * (progress(elapsed + deltaTime) - progress(elapsed)) / deltaTime;
}

// ===== 横の速さをtargetへ滑らかに近づける =====
void PlayerController::DampHorizontalVelocity(CharacterControllerComponent& controller, const Vector3& target, float deltaTime) const {
	const Vector3 current = {controller.velocity.x, 0.0f, controller.velocity.z};
	const Vector3 next = Lerp(current, {target.x, 0.0f, target.z}, MathUtility::CalcSmoothRate(deltaTime, moveSmoothTime_));
	controller.velocity.x = next.x;
	controller.velocity.z = next.z;
}


//=============================================================================
// ほかの Script から読む
//=============================================================================
// ===== 攻撃が当たらない =====
bool PlayerController::IsInvincible() const {
	if (!isControlEnabled_) {
		return true; // 操作を止めている間（登場・本気になる演出の間）は、飛んでいる弾に当たらない
	}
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

// ===== 向いている向き =====
Vector3 PlayerController::GetFacingDirection() const { return MathUtility::YawToDirection(facingYaw_); }

// ===== 今、回避ジャンプを始められる =====
bool PlayerController::CanDodge() const {
	const CharacterControllerComponent* controller = GetComponent<CharacterControllerComponent>();
	return state_ == PlayerState::Move && isControlEnabled_ && controller != nullptr && controller->IsGrounded() && dodgeCooldownTimer_ <= 0.0f;
}

// ===== 照準を出すか =====
// 回避・のけぞりの間は出したまま（一瞬ずつ消えると、かえって見づらい）
// 反撃の間は輪が照準の代わり、倒れた後・操作を止めた後は狙うことが無いので出さない
bool PlayerController::CanAim() const { return isControlEnabled_ && state_ != PlayerState::Counter && state_ != PlayerState::Down; }

// ===== 回避の待ち時間の残りの割合 =====
float PlayerController::GetDodgeCooldownRatio() const { return (dodgeCooldown_ > 0.0f) ? dodgeCooldownTimer_ / dodgeCooldown_ : 0.0f; }


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerController::Fields(ComponentUI& ui) {
	// --- State: Move ---
	ui.Field("Move Speed", moveSpeed_, AtLeast(0.0f).Tip("移動速度"));
	ui.Field("Move Smooth Time", moveSmoothTime_, AtLeast(0.0f).Tip("速さが入力に追いつくまでの時間"));
	ui.Field("Turn Smooth Time", turnSmoothTime_, AtLeast(0.0f).Tip("向きが入力に追いつくまでの時間"));
	// --- State: Dodge ---
	ui.Field("Dodge Distance", dodgeDistance_, AtLeast(0.0f).Tip("回避で横に進む距離"));
	ui.Field("Dodge Height", dodgeHeight_, AtLeast(0.0f).Tip("回避で上に上がる高さ"));
	ui.Field("Dodge Cooldown", dodgeCooldown_, AtLeast(0.0f).Tip("着地してから次の回避ができるまでの秒（0 で着地した瞬間に使える）"));
	ui.Field("Dodge Buffer Time", dodgeBufferTime_, AtLeast(0.0f).Tip("着地の前この秒以内に押した回避は、着地した瞬間に出す（少し早く押しても次の回避が出る。0 で覚えない）"));
	ui.AssetField("Dodge Move Curve", dodgeMoveCurve_, AssetType::Curve, Tip("回避の進み方の.curveの番号"));
	ui.Field("Dodge Invincible Time", dodgeInvincibleTime_, AtLeast(0.0f).Tip("回避の無敵時間"));
	// --- State: Counter ---
	ui.Field("Counter Release Time", counterReleaseTime_, AtLeast(0.0f).Tip("Counter のアニメの「放つ」秒（アニメの中の秒。頂点でここに着くように流し、ここで止めて待つ）"));
	// --- State: Hit ---
	ui.Field("Hit Stun Time", hitStunTime_, AtLeast(0.0f).Tip("スタンの時間"));
	ui.Field("Hit Knockback Distance", hitKnockbackDistance_, AtLeast(0.0f).Tip("ノックバックの距離"));
	ui.AssetField("Hit Effect Prefab###hitEffectPrefab", hitEffectPrefab_, AssetType::Prefab, Tip("攻撃を受けた所に出す Prefab（火花・斜めの線。倒れた時も）"));
	// --- Sounds ---
	ui.Separator("Sounds");
	GameSound::CueField(ui, "Dodge Sound", "dodgeSound", dodgeSound_, "回避ジャンプで跳んだ時の音");
	GameSound::CueField(ui, "Land Sound", "landSound", landSound_, "回避ジャンプ・ジャスト反撃の後に着地した時の音");
	GameSound::CueField(ui, "Hurt Sound", "hurtSound", hurtSound_, "攻撃を受けた時の音（倒れた時も）");
}