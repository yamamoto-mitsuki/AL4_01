#include "AimTarget.h"

//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(AimTarget, "Combat") {
	ui.Field("Enabled###enabled", value.enabled, Tip("false の間は、照準が高さを合わせない"));
	ui.Field("Point Offset###pointOffset", value.pointOffset, Tip("狙う点（この Entity の位置からのずれ）"));
}

//=============================================================================
// 道具
//=============================================================================
// ===== 持ち主を探す =====
Handle<Entity> FindAimTargetOwner(Handle<Entity> entity) {
	// 自分から親へ辿る
	for (Handle<Entity> current = entity; EntityManager::IsAlive(current);) {
		const AimTarget* target = EntityManager::Get<AimTarget>(current);
		if (target != nullptr && target->enabled) {
			return current;
		}
		const Entity* data = EntityManager::Get(current);
		if (data == nullptr) {
			break;
		}
		current = data->parent;
	}
	return {};
}

// ===== 狙う点 =====
bool TryGetAimPoint(Handle<Entity> entity, Vector3& out) { 
	const AimTarget* target = EntityManager::Get<AimTarget>(entity);
	const TransformComponent* transform = EntityManager::Get<TransformComponent>(entity);
	if (target == nullptr || !target->enabled || transform == nullptr) {
		return false;
	}
	out = TransformPoint(target->pointOffset, transform->worldMatrix);
	return true;
}