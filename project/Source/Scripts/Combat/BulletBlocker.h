#pragma once
#include <HTTEngine/ECS/GameComponent.h>
#include <HTTEngine/Systems/Physics/CollisionSystem.h>

//=============================================================================
// 弾を止める物の印
//=============================================================================

// ===== 球を止める物の印 =====
struct BulletBlocker {
	bool enabled = true; // false の間は、弾が通り抜ける
};

// ===== 道具 =====
// fromからtoまでの線で、一番近い弾を止める物を探す
bool RaycastBulletBlocker(const Vector3& from, const Vector3& to, RaycastHit& hit);