#include "StraightMove.h"

#include "Projectile.h"


//=============================================================================
// 見せ方（撃つ側が作るので、Inspector では様子を見るだけ）
//=============================================================================
COMPONENT(StraightMove, "Combat") {
	ui.Field("Velocity###velocity", value.velocity, Tip("1秒に進む量（向き × 速さ。ワールド）"));
}


//=============================================================================
// 毎フレーム
//=============================================================================
void StraightMoveUpdate(Handle<Entity> entity, StraightMove& move, Projectile& projectile, TransformComponent& transform, float deltaTime) {
	// --- 早期リターン ---
	if (deltaTime <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}

	// --- 動かす（壁に当たったら、そこで消える。弾は親を持たないので translation がワールドの位置）---
	MoveProjectile(entity, transform, projectile, transform.translation + move.velocity * deltaTime);
}
SYSTEM(StraightMoveUpdate);
