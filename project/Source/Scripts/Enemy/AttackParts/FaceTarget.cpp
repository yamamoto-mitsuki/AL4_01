#include "GroundAttackPart.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 相手の方をなめらかに向く
/// <para>Runs In で選んだステップの間だけ向き続ける（飛びかかりのかがむ間など）。Whole Attack なら攻撃の間ずっと</para>
/// </summary>
class FaceTarget : public GroundAttackPart {
public:
	void OnUpdate(const AttackPartContext& context) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 攻撃表に出す値 =====
	float turnSmoothTime_ = 0.15f; // 相手の方へ向く速さ
};
ATTACK_PART(FaceTarget, "相手の方をなめらかに向く（Runs In のステップの間だけ）");


//=============================================================================
// 毎フレーム
//=============================================================================
void FaceTarget::OnUpdate(const AttackPartContext& context) {
	Vector3 direction = {0.0f, 0.0f, 0.0f};
	float distance = 0.0f;
	if (CalcToTarget(context, direction, distance)) {
		TurnToward(context, direction, turnSmoothTime_);
	}
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void FaceTarget::Fields(ComponentUI& ui) {
	ui.Field("Turn Smooth Time###turnSmoothTime", turnSmoothTime_, AtLeast(0.0f).Tip("相手の方へ向く速さ（秒。残りの差が約 37% になるまで。0 ならすぐ向く）"));
}