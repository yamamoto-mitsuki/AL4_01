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
	float towardCamera = 0.0f; // 当たった所からカメラの方へこの距離（m）だけ手前に出す（当たった所は相手の当たり判定の芯＝体の中なので、そのままだと体に隠れる）
};

// ===== entityのImpactEffectのPrefabをpointに出し、音を鳴らす =====
void SpawnImpactEffect(Handle<Entity> entity, const Vector3& point);