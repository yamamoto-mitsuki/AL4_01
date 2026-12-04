#pragma once
#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 弾に共通の部分
//=============================================================================

// ===== 弾に共通の部分 =====
struct Projectile {
	EntityRef instigator;     // 撃ったもの
	float damageScale = 1.0f; // ダメージの倍率
	float lifeTime = 3.0f; // 寿命
	bool limitHitHeight = false; // true: MaxHitHeightより高いところにいるものには当たらない
	float maxHitHeight = 0.0f;
	bool isLaunched = false; // 実行中のみ使う: 最初のフレームの書き込みを済ませたか
	bool isFinished = false; // 実行中のみ使う: 当てきった・止められたので消すと決めたか
};

// ===== 動き方のシステムから =====
// 弾をnextへ動かす。消すと決めたら false（当てきった弾は動かさない。止める物に当たったら、当たった所に出す物を出して消す）
bool MoveProjectile(Handle<Entity> entity, TransformComponent& transform, Projectile& projectile, const Vector3& next);