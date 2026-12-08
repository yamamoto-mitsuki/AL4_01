#include <algorithm>

#include <HTTEngine/Math/MathUtility.h>

#include "GroundAttackPart.h"
#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 相手を突き抜けて、まっすぐ走り抜ける（猫の運動会。Runs In は走るステップに置く）
/// <para>ステップに入った瞬間の相手の方へ向きを決め、相手の先 Overshoot まで走る。曲がらないので、横へよければかわせる</para>
/// <para>走りきる・壁に止められると FinishStep で次のステップへ（ステップの Seconds は上限）</para>
/// <para>当たりは HitboxWindow（ボスの子の当たり）、アニメは PlayAnimation を同じステップに置く。走るステップを並べれば何往復もする</para>
/// </summary>
class Dash : public GroundAttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void OnUpdate(const AttackPartContext& context) override;
	void OnEnd(const AttackPartContext& context, AttackPartEnd reason) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 攻撃表に出す値 =====
	float speed_ = 22.0f;         // 走る速さ（m/s）
	float overshoot_ = 8.0f;      // 相手の位置から、さらにこれだけ先まで走る
	float maxDistance_ = 30.0f;   // 1回に走る距離の上限
	float stuckSpeedRate_ = 0.2f; // 1フレームに進んだ量が、思った量のこの割合より少なければ、壁に止められたとみなす
	SoundCue wallSound_;          // 壁にぶつかった時の音

	// ===== 実行中だけの値 =====
	Vector3 direction_ = {0.0f, 0.0f, 1.0f}; // 走る向き（ステップの始めに決めて、変えない）
	Vector3 lastPosition_ = {0.0f, 0.0f, 0.0f}; // 前のフレームの位置（壁に止められたかを見る）
	float distance_ = 0.0f;                  // 走る距離
	float traveled_ = 0.0f;                  // もう走った距離
	bool isFinished_ = false;                // 走り終えたか（FinishStep を2回呼ばない）
};
ATTACK_PART(Dash, "相手を突き抜けてまっすぐ走る（Runs In は走るステップ）。走りきるか壁に止められたら次のステップへ");


//=============================================================================
// 始め・毎フレーム・終わり
//=============================================================================
// ===== 始め（ステップの始め）：向きと距離を決める =====
void Dash::OnBegin(const AttackPartContext& context) {
	direction_ = MathUtility::YawToDirection(GetEulerAngles(context.self.transform).y); // 相手が居ないときは前へ
	float distance = 0.0f;
	CalcToTarget(context, direction_, distance);
	distance_ = (std::min)(distance + overshoot_, maxDistance_);
	traveled_ = 0.0f;
	isFinished_ = false;
	lastPosition_ = GetWorldPosition(context.self.transform);
	SetEulerAngles(context.self.transform, {0.0f, MathUtility::DirectionToYaw(direction_), 0.0f}); // 走る向きへぴったり向く
}

// ===== 毎フレーム =====
void Dash::OnUpdate(const AttackPartContext& context) {
	// --- 早期リターン ---
	if (isFinished_) {
		SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
		return;
	}
	if (context.deltaTime <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}

	// --- 前のフレームから進んだ量（Character Controller が壁で止めた分は進んでいない）---
	const Vector3 position = GetWorldPosition(context.self.transform);
	Vector3 moved = position - lastPosition_;
	moved.y = 0.0f;
	const float movedLength = Length(moved);
	lastPosition_ = position;
	traveled_ += movedLength;

	// --- 壁に止められた（走り出した最初のフレームは、まだ動いていないので見ない）---
	const bool isStarted = context.stepTime > context.deltaTime * 1.5f;
	if (isStarted && movedLength < speed_ * context.deltaTime * stuckSpeedRate_) {
		GameSound::Play(wallSound_);
		isFinished_ = true;
		SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
		FinishStep();
		return;
	}

	// --- 走りきった ---
	if (traveled_ >= distance_) {
		isFinished_ = true;
		SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
		FinishStep();
		return;
	}

	// --- 走る（最後のフレームは、残りの距離ぶんだけ）---
	const float remaining = distance_ - traveled_;
	const float speed = (std::min)(speed_, remaining / context.deltaTime);
	SetHorizontalVelocity(context, direction_ * speed);
}

// ===== 終わり =====
void Dash::OnEnd(const AttackPartContext& context, AttackPartEnd /*reason*/) { SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); }


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void Dash::Fields(ComponentUI& ui) {
	ui.Field("Speed###speed", speed_, AtLeast(0.0f).Tip("走る速さ（m/s）"));
	ui.Field("Overshoot###overshoot", overshoot_, AtLeast(0.0f).Tip("相手の位置から、さらにこれだけ先まで走る（大きいほど壁まで走り抜ける）"));
	ui.Field("Max Distance###maxDistance", maxDistance_, AtLeast(0.0f).Tip("1回に走る距離の上限"));
	ui.Field("Stuck Speed Rate###stuckSpeedRate", stuckSpeedRate_, Range(0.0f, 1.0f).Tip("1フレームに進んだ量が、思った量のこの割合より少なければ、壁に止められたとみなして次のステップへ"));
	GameSound::CueField(ui, "Wall Sound", "wallSound", wallSound_, "壁にぶつかった時の音");
}
