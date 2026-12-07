#include "NonLethal.h"

#include <algorithm>

#include <HTTEngine/Combat/HitInfo.h>
#include <HTTEngine/Components/Combat/HealthComponent.h>

SCRIPT(NonLethal, "Combat");


//=============================================================================
// 当たり
//=============================================================================
// ===== HP を減らす前：Min Health より下がらない量にする =====
void NonLethal::OnBeforeHitTaken(HitInfo& hit) {
	const HealthComponent* health = GetComponent<HealthComponent>();
	if (health == nullptr) {
		return; // Health が無い（減る HP が無い）
	}
	const float room = (std::max)(health->health - minHealth_, 0.0f); // まだ減らせる量（もう Min Health 以下なら 0）
	hit.damage = (std::min)(hit.damage, room);
}


//=============================================================================
// Inspector
//=============================================================================
void NonLethal::Fields(ComponentUI& ui) {
	ui.Field("Min Health###minHealth", minHealth_, AtLeast(0.0f).Tip("HP はこれより下がらない（0 より大きくする。0 だと倒れる）"));
}
