#pragma once
#include <cstdint>

#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 弾が当たった所に出す物
//=============================================================================

// ===== 弾が当たったら出す物 =====
struct ImpactEffect {
	uint32_t prefab = 0; // 当たったところに出す Prefab
};

// ===== entityのImpactEffectのPrefabをpointに出す =====
void SpawnImpactEffect(Handle<Entity> entity, const Vector3& point);