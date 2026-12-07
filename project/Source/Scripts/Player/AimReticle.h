#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 照準の UI
//=============================================================================

/// <summary>
/// 照準の UI を、PlayerAim の画面の点に置く
/// <para>PlayerController の CanAim が false の間（反撃の間・倒れた後・勝ち負けが決まった後）は、同じ Entity の Vector Shape を消す</para>
/// </summary>
class AimReticle : public Script {
public:
	void OnEnable() override;
	void OnDisable() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== Inspector で変える値 =====
	GameObject player_; // 照準を持つプレイヤー（PlayerAim を付けた Entity）
};