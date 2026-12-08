#pragma once
#include <cstdint>

#include <HTTEngine/ECS/GameComponent.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// 弾が当たった所に出す物
//=============================================================================

// ===== 弾が当たったら出す物 =====
struct ImpactEffect {
	uint32_t prefab = 0; // 当たったところに出す Prefab
	SoundCue sound;      // 当たった時に鳴らす音（壁・床に当たったときも）
};

// ===== entityのImpactEffectのPrefabをpointに出し、音を鳴らす =====
void SpawnImpactEffect(Handle<Entity> entity, const Vector3& point);