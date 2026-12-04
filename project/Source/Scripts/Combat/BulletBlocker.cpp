#include "BulletBlocker.h"

namespace {
constexpr float kMinRayLength = 0.0001f; // これより短い動きは調べない（動いていない）
} // namespace


//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(BulletBlocker, "Combat") { ui.Field("Enabled###enabled", value.enabled, Tip("falseの間は、弾が通り抜ける")); }

//=============================================================================
// 道具
//=============================================================================
// ===== 弾を止める物を探す =====
bool RaycastBulletBlocker(const Vector3& from, const Vector3& to, RaycastHit& hit) {
	// --- 早期リターン ---
	const Vector3 move = to - from;
	const float length = Length(move);
	if (length < kMinRayLength) {
		return false;
	}

	// --- 有効な BulletBlocker を持つ物だけを調べる ---
	const CollisionFilter filter = [](Handle<Entity> entity) {
		const BulletBlocker* blocker = EntityManager::Get<BulletBlocker>(entity);
		return blocker != nullptr && blocker->enabled;
	};
	return CollisionSystem::Raycast(Ray{from, move}, length, hit, filter);
}