#include "ComboView.h"

#include <algorithm>
#include <cmath>
#include <format>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>

#include "Source/Scripts/Player/PlayerCombo.h"

SCRIPT(ComboView, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kCountTextName = "Count Text"; // 数
constexpr const char* kScaleTextName = "Scale Text"; // 倍率
constexpr const char* kKeepGaugeName = "Keep Gauge"; // 切れるまでのゲージ

// ===== 文字を出す・消す =====
void SetTextVisible(const GameObject& object, bool isVisible) {
	if (TextComponent* text = object.GetComponent<TextComponent>()) {
		text->enabled = isVisible;
	}
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を名前で探し、消しておく =====
void ComboView::Start() {
	countText_ = gameObject.FindChild(kCountTextName);
	scaleText_ = gameObject.FindChild(kScaleTextName);
	keepGauge_ = gameObject.FindChild(kKeepGaugeName);
	if (!countText_ || !scaleText_ || !keepGauge_) {
		LogManager::Warning("ComboView：子の UI（Count Text・Scale Text・Keep Gauge）のどれかが見つかりません");
	}
	if (countText_) {
		countBaseScale_ = countText_.transform.scale; // Inspector で決めた大きさを、ふつうの大きさにする
	}
	SetVisible(false);
}

// ===== 毎フレーム（PlayerCombo が数えた後）=====
void ComboView::LateUpdate() {
	const PlayerCombo* combo = player_ ? player_.GetComponent<PlayerCombo>() : nullptr;
	const bool isVisible = (combo != nullptr) && (combo->GetCount() >= minShowCount_);
	SetVisible(isVisible);
	// --- 早期リターン ---
	if (!isVisible) {
		shownCount_ = 0;
		popTimer_ = 0.0f;
		return;
	}

	UpdateCount(*combo, Time::GetRealDeltaTime()); // スロー・ヒットストップでも同じ速さで弾む
	UpdateScale(*combo);
	if (VectorShapeComponent* shape = keepGauge_ ? keepGauge_.GetComponent<VectorShapeComponent>() : nullptr) {
		shape->gaugeAmount = combo->GetKeepRatio();
	}
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== 数の文字 =====
void ComboView::UpdateCount(const PlayerCombo& combo, float deltaTime) {
	// --- 増えたら弾む ---
	if (combo.GetCount() > shownCount_) {
		popTimer_ = popSeconds_;
	}
	shownCount_ = combo.GetCount();
	popTimer_ = (std::max)(0.0f, popTimer_ - deltaTime);

	// --- 早期リターン ---
	if (!countText_) {
		return;
	}

	// --- 文字 ---
	if (TextComponent* text = countText_.GetComponent<TextComponent>()) {
		text->text = std::format("{} HITS", shownCount_);
	}

	// --- 大きさ（増えた瞬間に Pop Scale、Pop Seconds で元に戻る）---
	const float t = (popSeconds_ > 0.0f) ? (popTimer_ / popSeconds_) : 0.0f; // 1：増えた瞬間・0：戻った
	countText_.transform.scale = countBaseScale_ * std::lerp(1.0f, popScale_, t);
}

// ===== 倍率の文字と色 =====
void ComboView::UpdateScale(const PlayerCombo& combo) {
	// --- 段階で色を混ぜる（上限で High Color）---
	const float levelRatio = (combo.GetMaxLevel() > 0) ? static_cast<float>(combo.GetLevel()) / static_cast<float>(combo.GetMaxLevel()) : 0.0f;
	const Vector4 color = Lerp(lowColor_, highColor_, levelRatio);

	if (TextComponent* text = scaleText_ ? scaleText_.GetComponent<TextComponent>() : nullptr) {
		text->text = std::format("DAMAGE x{:.1f}", combo.GetDamageScale());
		text->color = color;
	}
	if (TextComponent* text = countText_ ? countText_.GetComponent<TextComponent>() : nullptr) {
		text->color = color;
	}
}

// ===== 子の UI をまとめて出す・消す =====
void ComboView::SetVisible(bool isVisible) {
	SetTextVisible(countText_, isVisible);
	SetTextVisible(scaleText_, isVisible);
	if (VectorShapeComponent* shape = keepGauge_ ? keepGauge_.GetComponent<VectorShapeComponent>() : nullptr) {
		shape->enabled = isVisible;
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void ComboView::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("PlayerCombo を付けたプレイヤー"));
	ui.Field("Min Show Count###minShowCount", minShowCount_, AtLeast(0.0f).Tip("コンボの数がこれ以上の時だけ出す"));
	ui.Field("Pop Scale###popScale", popScale_, AtLeast(0.0f).Tip("数が増えた瞬間の文字の大きさの倍率（1 で弾まない）"));
	ui.Field("Pop Seconds###popSeconds", popSeconds_, AtLeast(0.0f).Tip("弾んだ大きさから元に戻るまでの秒（止めない時間）"));
	ui.Field("Low Color###lowColor", lowColor_, Tip("倍率が上がっていない時の文字の色"));
	ui.Field("High Color###highColor", highColor_, Tip("倍率が上限の時の文字の色（間は段階で混ぜる）"));
}
