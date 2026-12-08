#include "Projectile.h"

#include <algorithm>
#include <span>

#include <HTTEngine/Combat/HitInfo.h>
#include <HTTEngine/Components/Combat/DamageSourceComponent.h>
#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "BulletBlocker.h"
#include "Effect/ImpactEffect.h"

namespace {
// ===== 当たった所に出す物を出して、消す（消すと決めた弾は、もう出さない）=====
void FinishProjectile(Handle<Entity> entity, Projectile& projectile, const Vector3& point) {
	projectile.isFinished = true;
	SpawnImpactEffect(entity, point);
	EntityManager::Destroy(entity);
}
} // namespace


//=============================================================================
// 見せ方（撃つ側が作るので、Inspector では様子を見るだけ）
//=============================================================================
COMPONENT(Projectile, "Combat") {
	ui.Field("Instigator###instigator", value.instigator, Tip("撃った物（Hitbox の Instigator に書く）"));
	ui.Field("Damage Scale###damageScale", value.damageScale, AtLeast(0.0f).Tip("ダメージの倍率（Damage Source の Damage に掛ける）"));
	ui.Field("Life Time###lifeTime", value.lifeTime, Tip("寿命"));
	ui.Field("Limit Hit Height###limitHitHeight", value.limitHitHeight, Tip("true：Max Hit Height より高い所にいる間は当たらない"));
	ui.Field("Max Hit Height###maxHitHeight", value.maxHitHeight, Tip("当たる高さの上限"));
}


//=============================================================================
// 毎フレーム
//=============================================================================
void ProjectileUpdate(Handle<Entity> entity, Projectile& projectile, TransformComponent& transform, float deltaTime) {
	// --- 早期リターン ---
	if (projectile.isFinished) {
		return; // 消すと決めた（次のフレームの頭に消える）
	}

	HitboxComponent* hitbox = EntityManager::Get<HitboxComponent>(entity);
	// --- 最初のフレーム: 撃ったものの倍率を書く ---
	// Prefab の部品は作った次のフレームの頭に付く。SYSTEM（攻撃表の部品）から撃つと、このフレームにはまだ Hitbox が無いことがあるので、付くまで待つ
	// （撃った本人が書けないと、ジャスト反撃の相手が決まらない）
	if (!projectile.isLaunched && hitbox != nullptr) {
		projectile.isLaunched = true;
		// Hitbox
		hitbox->instigator = projectile.instigator;
		// DamageSource
		if (DamageSourceComponent* source = EntityManager::Get<DamageSourceComponent>(entity)) {
			source->damage *= projectile.damageScale;
		}
	}

	// --- 当てきった：当たった所に出して消える（当たりの知らせは、前のフレームの終わりに HitSystem が作った物）---
	if (hitbox != nullptr && hitbox->IsSpent()) {
		const std::span<const HitInfo> hits = HitSystem::GetAllHits();
		const auto hit = std::ranges::find(hits, entity, &HitInfo::hitbox);
		const Vector3 point = (hit != hits.end()) ? hit->point : transform.translation; // 知らせが無い（念のため）ときは弾の所（弾は親を持たない）
		FinishProjectile(entity, projectile, point);
		return;
	}

	// --- 寿命：何も出さずに消える ---
	projectile.lifeTime -= deltaTime;
	if (projectile.lifeTime <= 0.0f) {
		EntityManager::Destroy(entity);
	}
}
SYSTEM(ProjectileUpdate);


//=============================================================================
// 動き方の SYSTEM から
//=============================================================================
// ===== 弾を動かす =====
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, Projectile& projectile, const Vector3& next) {
	// --- 早期リターン ---
	if (projectile.isFinished) {
		return false; // 消すと決めた
	}
	HitboxComponent* hitbox = EntityManager::Get<HitboxComponent>(entity);
	if (hitbox != nullptr && hitbox->IsSpent()) {
		return false; // 当てきった：動かさない（ProjectileUpdate が当たった所に出して消す。尾が相手の中へ伸びない）
	}

	// --- 止める物：当たった所に置き、出す物を出して消える ---
	RaycastHit block;
	if (RaycastBulletBlocker(transform.translation, next, block)) {
		transform.translation = block.point;
		FinishProjectile(entity, projectile, block.point);
		return false;
	}
	transform.translation = next;

	// --- 当たる高さ ---
	if (hitbox == nullptr || !projectile.limitHitHeight) {
		return true;
	}
	const bool isBelowLimit = next.y <= projectile.maxHitHeight;
	if (isBelowLimit && hitbox->phase != HitboxPhase::Active) {
		HitSystem::Activate(entity);
	} else if (!isBelowLimit && hitbox->phase == HitboxPhase::Active) {
		HitSystem::Deactivate(entity);
	}
	return true;
}