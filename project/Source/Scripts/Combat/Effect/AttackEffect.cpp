#include "AttackEffect.h"

#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Time/EngineTime.h>

SCRIPT(AttackEffect, "Combat");


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：今の回の番号を覚える（置いた時から Active でも、出さない）=====
void AttackEffect::Start() {
	const HitboxComponent* hitbox = gameObject.GetComponent<HitboxComponent>();
	if (hitbox == nullptr) {
		LogManager::Warning("AttackEffect：同じ Entity に Hitbox がありません（何も出しません）");
		return;
	}
	lastSerial_ = hitbox->attackSerial;
}

// ===== 毎フレーム：Active になった瞬間と、Active の間 =====
void AttackEffect::Update() {
	const HitboxComponent* hitbox = gameObject.GetComponent<HitboxComponent>();
	// --- 早期リターン ---
	if (hitbox == nullptr) {
		return;
	}

	// --- Active になった瞬間（回の番号が増えた。同じフレームに閉じていても、当たった見た目は出す）---
	if (hitbox->attackSerial != lastSerial_) {
		lastSerial_ = hitbox->attackSerial;
		SpawnBurst(hitbox->shape.radius);
		trailTimer_ = 0.0f; // 走り出しの1つ目はすぐ
	}

	// --- Active の間：くり返し出す（ヒットストップ・ポーズの間は止まる）---
	if (hitbox->phase != HitboxPhase::Active || trailPrefab_ == 0) {
		return;
	}
	trailTimer_ -= Time::GetDeltaTime();
	if (trailTimer_ <= 0.0f) {
		trailTimer_ += trailInterval_;
		if (trailTimer_ < 0.0f) {
			trailTimer_ = 0.0f; // 間隔が短すぎて追いつけないときは、1フレームに1つまで
		}
		SpawnTrail();
	}
}


//=============================================================================
// 出す
//=============================================================================
// ===== 当たった瞬間の物（当たりの位置に、形の半径に合わせた大きさで）=====
void AttackEffect::SpawnBurst(float radius) const {
	// --- 早期リターン ---
	if (burstPrefab_ == 0) {
		return;
	}
	const GameObject burst = GameObject::Instantiate(burstPrefab_, GetWorldPosition(gameObject.transform));
	// Transform はすぐ使える（Particle System が付くのは次のフレームの頭。出す時の大きさは、ここで書いた物になる）
	const float scale = (radius > 0.0f) ? radius * burstScalePerRadius_ : burstScalePerRadius_;
	burst.transform.scale = {scale, scale, scale};
}

// ===== 当たっている間の物（当たりの位置に、Prefab の大きさのまま）=====
void AttackEffect::SpawnTrail() const { GameObject::Instantiate(trailPrefab_, GetWorldPosition(gameObject.transform)); }


//=============================================================================
// Inspector
//=============================================================================
void AttackEffect::Fields(ComponentUI& ui) {
	ui.AssetField("Burst Prefab###burstPrefab", burstPrefab_, AssetType::Prefab, Tip("Active になった瞬間に、当たりの位置に出す Prefab（土ぼこりの輪・斜めの線）"));
	ui.Field("Burst Scale Per Radius###burstScalePerRadius", burstScalePerRadius_, AtLeast(0.0f).Tip("出す物の大きさ＝当たりの形の半径 × これ（Prefab の中の半径 1 の形が、当たりの縁に来る）"));
	ui.AssetField("Trail Prefab###trailPrefab", trailPrefab_, AssetType::Prefab, Tip("Active の間、くり返し出す Prefab（走り抜ける攻撃の足元の土ぼこり。無ければ出さない）"));
	ui.Field("Trail Interval###trailInterval", trailInterval_, AtLeast(0.01f).Tip("Trail Prefab を出す間隔（秒。ゲームの時間）"));
}
