#include "JustCounterView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>

#include "Source/Scripts/Player/JustCounter.h"

SCRIPT(JustCounterView, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kRingName = "Ring";               // 縮む輪
constexpr const char* kRingTargetName = "Ring Target";  // 目印の輪
constexpr const char* kJustTextName = "Just Text";      // 「Just!」
constexpr const char* kPushTextName = "Push Text";      // 「Push!」
constexpr const char* kResultTextName = "Result Text";  // 判定の文字

// ===== 判定ごとの文字と色 =====
struct JudgeLook {
	const char* text; // 出す文字
	Vector4 color;    // 文字の色
};
constexpr std::array<JudgeLook, kCounterJudgeCount> kJudgeLooks = {{
    {"JUST!!", {1.0f, 0.85f, 0.2f, 1.0f}}, // Just：金
    {"GREAT!", {0.4f, 0.9f, 1.0f, 1.0f}},  // Great：水色
    {"GOOD", {0.6f, 1.0f, 0.6f, 1.0f}},    // Good：緑
    {"MISS", {0.7f, 0.7f, 0.7f, 1.0f}},    // Miss：灰色
}};

// ===== 出す・消す =====
void SetShapeVisible(const GameObject& object, bool isVisible) {
	if (VectorShapeComponent* shape = object.GetComponent<VectorShapeComponent>()) {
		shape->enabled = isVisible;
	}
}
void SetTextVisible(const GameObject& object, bool isVisible) {
	if (TextComponent* text = object.GetComponent<TextComponent>()) {
		text->enabled = isVisible;
	}
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を名前で探す =====
void JustCounterView::Start() {
	ring_ = gameObject.FindChild(kRingName);
	ringTarget_ = gameObject.FindChild(kRingTargetName);
	justText_ = gameObject.FindChild(kJustTextName);
	pushText_ = gameObject.FindChild(kPushTextName);
	resultText_ = gameObject.FindChild(kResultTextName);
	if (!ring_ || !ringTarget_ || !justText_ || !pushText_ || !resultText_) {
		LogManager::Warning("JustCounterView：子の UI（Ring・Ring Target・Just Text・Push Text・Result Text）のどれかが見つかりません");
	}
}

// ===== 毎フレーム（JustCounter が動いた後）=====
void JustCounterView::LateUpdate() {
	const JustCounter* counter = player_ ? player_.GetComponent<JustCounter>() : nullptr;
	const JustCounterPhase phase = (counter != nullptr) ? counter->GetPhase() : JustCounterPhase::Idle;

	SetTextVisible(justText_, phase == JustCounterPhase::Rising); // ジャスト回避した瞬間から、頂点に着くまで
	SetTextVisible(pushText_, phase == JustCounterPhase::Ring);   // 輪の間
	UpdateRing(counter, phase == JustCounterPhase::Ring);
	UpdateResult(counter);
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== 輪 =====
void JustCounterView::UpdateRing(const JustCounter* counter, bool isRing) {
	SetShapeVisible(ring_, isRing);
	SetShapeVisible(ringTarget_, isRing);
	// --- 早期リターン ---
	if (!isRing || counter == nullptr) {
		return;
	}

	// --- 押す時に目印の大きさ。過ぎても縮み続ける（遅れているのが見える）---
	const float size = (std::max)(0.0f, std::lerp(ringStartSize_, ringTargetSize_, counter->GetRingProgress()));
	if (VectorShapeComponent* shape = ring_.GetComponent<VectorShapeComponent>()) {
		shape->size = {size, size};
	}
	if (VectorShapeComponent* shape = ringTarget_.GetComponent<VectorShapeComponent>()) {
		shape->size = {ringTargetSize_, ringTargetSize_};
	}
}

// ===== 判定の文字 =====
void JustCounterView::UpdateResult(const JustCounter* counter) {
	const std::optional<CounterJudge> judge = (counter != nullptr) ? counter->GetLastJudge() : std::nullopt;
	const bool isVisible = judge.has_value() && counter->GetTimeSinceResult() < resultSeconds_;
	SetTextVisible(resultText_, isVisible);
	// --- 早期リターン ---
	if (!isVisible) {
		return;
	}
	if (TextComponent* text = resultText_.GetComponent<TextComponent>()) {
		const JudgeLook& look = kJudgeLooks[static_cast<size_t>(*judge)];
		text->text = look.text;
		text->color = look.color;
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void JustCounterView::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("JustCounter を付けたプレイヤー"));
	ui.Field("Ring Start Size###ringStartSize", ringStartSize_, AtLeast(0.0f).Tip("輪が出た時の直径（ピクセル）"));
	ui.Field("Ring Target Size###ringTargetSize", ringTargetSize_, AtLeast(0.0f).Tip("押す時の直径（ピクセル。目印の輪もこの大きさ）"));
	ui.Field("Result Seconds###resultSeconds", resultSeconds_, AtLeast(0.0f).Tip("判定の文字を出しておく秒（止めない時間）"));
}