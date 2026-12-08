#pragma once
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/ECS/Script.h>

#include "Source/Scripts/Audio/GameSound.h"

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
	void OnTimelineEvent(const TimelineEvent& event) override; // 演出のイベント（Animation・AnimationLoop・Effect・Sound）
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター =====
	PlayerState GetState() const { return state_; }                 // 現在の状態
	Vector3 GetFacingDirection() const;                             // 向いている向き
	float GetDodgeCooldownRatio() const;                            // 回避の残りクールタイムの割合
	bool IsDodging() const { return state_ == PlayerState::Dodge; } // 回避中か
	bool IsInvincible() const;                                      // 無敵中か
	bool CanDodge() const;                                          // 回避を始められるか
	bool CanShoot() const { return state_ == PlayerState::Move && isControlEnabled_; } // 弾を撃てるか（操作を止めている間は撃てない）
	bool CanAim() const;                                            // 照準を出すか（反撃の間・倒れた後・操作を止めている間は出さない）
	bool IsCounterHolding() const;                                  // ジャスト反撃で、頂点で止まって待っているか
	bool IsControlEnabled() const { return isControlEnabled_; }     // 操作を受けているか
	int GetDodgeCount() const { return dodgeCount_; }               // 回避ジャンプした回数（シーンの始めから。ジャスト回避も入る）

	// ===== BattleDirector から呼ぶ =====
	void SetControlEnabled(bool isEnabled) { isControlEnabled_ = isEnabled; } // 操作（歩く・回避・撃つ・照準）を受けるか。勝ち負けが決まったら false
	void SetFacingYaw(float yaw);                                             // 向きをすぐ変える（演出で置き直したとき。度。0 で ＋Z）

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
	float dodgeCooldown_ = 0.0f;        // 着地してから次の回避ができるまでの秒（0 で着地した瞬間に使える）
	float dodgeBufferTime_ = 0.15f;     // 着地の前この秒以内に押した回避は、着地した瞬間に出す
	uint32_t dodgeMoveCurve_ = 0;       // 回避の進み方の.curveの番号
	float dodgeInvincibleTime_ = 0.35f; // 回避の無敵時間
	// --- State: Counter ---
	float counterReleaseTime_ = 0.25f;  // Counter のアニメの「放つ」秒（アニメの中の秒。頂点でここに着くように流し、ここで止めて待つ）
	// --- State: Hit ---
	float hitStunTime_ = 0.4f;          // スタンの時間
	float hitKnockbackDistance_ = 1.0f; // ノックバックの距離
	uint32_t hitEffectPrefab_ = 0;      // 攻撃を受けた所に出す Prefab（火花・斜めの線。倒れた時も）
	// --- Sounds ---
	SoundCue dodgeSound_;               // 回避ジャンプで跳んだ時の音
	SoundCue landSound_;                // 回避ジャンプ・ジャスト反撃の後に着地した時の音
	SoundCue hurtSound_;                // 攻撃を受けた時の音（倒れた時も）

	// ===== 実行中のみ使用 =====
	float facingYaw_ = 0.0f;                      // 向きの角度（度。0のとき ＋Z, 90で ＋X）
	Vector3 dodgeDirection_ = {0.0f, 0.0f, 0.0f}; // 回避の向き
	float dodgeElapsedTime_ = 0.0f;               // 回避を始めてからの時間（反撃の間も数える）
	float dodgeAirTime_ = 0.0f;                   // 平らな地面で着地するまでの時間
	float dodgeCooldownTimer_ = 0.0f;             // 次の回避ジャンプができるまでの残りの時間
	float dodgeBufferTimer_ = 0.0f;               // 空中で押した回避を、あと何秒覚えておくか（0 なら覚えていない）
	int dodgeCount_ = 0;                          // 回避ジャンプした回数
	CounterPhase counterPhase_ = CounterPhase::Rising; // ジャスト反撃の体の段階（state_ が Counter の間だけ使う）
	bool savedUseGravity_ = true;                 // 頂点で止まる前の Character Controller の Use Gravity（落ちるときに戻す）
	float hitElapsedTime_ = 0.0f;                 // のけぞりを始めてからの時間
	Vector3 knockbackDirection_ = {0.0f, 0.0f, -1.0f}; // のけぞりのときの押される向き
	PlayerState state_ = PlayerState::Move;       // 状態
	bool isControlEnabled_ = true;                // 操作を受けるか（false の間は、入力を無いものとして扱う。体の動き・アニメはそのまま）
	bool isAnimationScripted_ = false;            // 演出の Animation イベントでアニメを流した（歩き・待機のアニメに戻さない）
};