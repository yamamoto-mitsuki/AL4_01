#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 倒れない（HP が Min Health より下がらない）
//=============================================================================

/// <summary>
/// 受けたダメージを、HP が Min Health で止まる量まで減らす。Health と同じ Entity に付ける
/// <para>チュートリアルで、プレイヤーとボスが倒れないようにする（当たった・怯んだ・光るなどの知らせはそのまま出る）</para>
/// <para>HP を減らす前（OnBeforeHitTaken）に量を書き換えるので、倒れた知らせ（isDefeated）も出ない</para>
/// </summary>
class NonLethal : public Script {
public:
	void OnBeforeHitTaken(HitInfo& hit) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== Inspector で変える値 =====
	float minHealth_ = 1.0f; // HP はこれより下がらない（0 より大きくする。0 だと倒れる）
};
