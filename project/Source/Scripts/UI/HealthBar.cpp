#include "HealthBar.h"

#include <algorithm>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Time/EngineTime.h>

SCRIPT(HealthBar, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kFillName = "Fill";   // 今の HP
constexpr const char* kTrailName = "Trail"; // 残す分

// ===== ゲージの割合を書く =====
void SetGauge(const GameObject& object, float amount) {
	if (VectorShapeComponent* shape = object.GetComponent<VectorShapeComponent>()) {
		shape->gaugeAmount = amount;
	}
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を探し、今の HP から始める =====
void HealthBar::Start() {
	fill_ = gameObject.FindChild(kFillName);
	trail_ = gameObject.FindChild(kTrailName);
	if (!fill_ || !trail_) {
		LogManager::Warning("HealthBar：子の Vector Shape（Fill・Trail）のどちらかが見つかりません");
	}
	if (const VectorShapeComponent* shape = fill_.GetComponent<VectorShapeComponent>()) {
		normalColor_ = shape->color; // Inspector で決めた色を、ふつうの色にする
	}

	// --- 始めから減っていても、減る演出は出さない ---
	shownRatio_ = ReadRatio();
	trailRatio_ = shownRatio_;
	SetGauge(fill_, shownRatio_);
	SetGauge(trail_, trailRatio_);
}

// ===== 毎フレーム（ダメージを受けた後）=====
void HealthBar::LateUpdate() {
	// ゲームの時間で数える：ヒットストップ・ポーズの間は、残した分も光るのも止まる（当たった瞬間を長く見せる）
	const float deltaTime = Time::GetDeltaTime();
	const float ratio = ReadRatio();

	// --- 減った瞬間：残した分を待たせ直し、光らせる ---
	if (ratio < shownRatio_) {
		trailWait_ = trailDelay_;
		flashTimer_ = flashSeconds_;
	}
	shownRatio_ = ratio;

	UpdateTrail(ratio, deltaTime);
	UpdateFill(ratio, deltaTime);
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== Target の HP の割合 =====
float HealthBar::ReadRatio() const {
	const HealthComponent* health = target_.GetComponent<HealthComponent>();
	if (health == nullptr) {
		return 1.0f; // 指していない・Health が無い：満タンで出しておく
	}
	return std::clamp(health->GetRatio(), 0.0f, 1.0f);
}

// ===== 残す分 =====
void HealthBar::UpdateTrail(float ratio, float deltaTime) {
	// --- 増えた（回復・やり直し）：すぐ合わせる ---
	if (ratio >= trailRatio_) {
		trailRatio_ = ratio;
	}
	// --- 待ってから、一定の速さで今の HP まで下がる ---
	else if (trailWait_ > 0.0f) {
		trailWait_ -= deltaTime;
	} else {
		trailRatio_ = (std::max)(ratio, trailRatio_ - trailSpeed_ * deltaTime);
	}
	SetGauge(trail_, trailRatio_);
}

// ===== ゲージと色 =====
void HealthBar::UpdateFill(float ratio, float deltaTime) {
	VectorShapeComponent* shape = fill_.GetComponent<VectorShapeComponent>();
	// --- 早期リターン ---
	if (shape == nullptr) {
		return;
	}
	shape->gaugeAmount = ratio;

	// --- 色：少ない時は Low Color。当たった瞬間は Flash Color から戻す ---
	const Vector4 baseColor = (ratio <= lowRatio_) ? lowColor_ : normalColor_;
	flashTimer_ = (std::max)(0.0f, flashTimer_ - deltaTime);
	const float flash = (flashSeconds_ > 0.0f) ? flashTimer_ / flashSeconds_ : 0.0f; // 1（光った瞬間）→ 0（ふつう）
	shape->color = Lerp(baseColor, flashColor_, flash);
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void HealthBar::Fields(ComponentUI& ui) {
	ui.Field("Target###target", target_, Tip("HP を見る物（Health の付いた Entity。ボスかプレイヤー）"));
	ui.Separator("Trail");
	ui.Field("Trail Delay###trailDelay", trailDelay_, AtLeast(0.0f).Tip("減ってから、残した分（Trail）が追いかけ始めるまでの秒。続けて当たると待ち直す"));
	ui.Field("Trail Speed###trailSpeed", trailSpeed_, AtLeast(0.0f).Tip("残した分が追いかける速さ（1 秒に減る割合。1 で満タンから空まで 1 秒）"));
	ui.Separator("Fill");
	ui.Field("Flash Seconds###flashSeconds", flashSeconds_, AtLeast(0.0f).Tip("当たった瞬間に Fill を光らせる秒（0 で光らない）"));
	ui.ColorField("Flash Color###flashColor", flashColor_, Tip("光らせる色。Flash Seconds かけて Fill の色へ戻る"));
	ui.Field("Low Ratio###lowRatio", lowRatio_, Range(0.0f, 1.0f).Tip("HP の割合がこれ以下で「少ない」（Fill を Low Color にする）"));
	ui.ColorField("Low Color###lowColor", lowColor_, Tip("少ない時の Fill の色。ふつうの色は、子の Fill の Vector Shape の Color"));
}
