#include "TipView.h"

#include <algorithm>
#include <string>

#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Time/EngineTime.h>

#include "Source/Scripts/Settings/GameTips.h"

SCRIPT(TipView, "UI");

namespace {
constexpr const char* kTextName = "Text"; // 文を書く子
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：Show On Start なら選んで、すぐ見せる =====
// 外していれば隠しておく（ほかの Script の Start が先に Show を呼んでいたら、それは消さない）
void TipView::Start() {
	if (showOnStart_) {
		PickText();
		alpha_ = 1.0f; // 画面ごと出てくるので、ここでは待たない
		remaining_ = showSeconds_;
		isShowing_ = true;
	}
	ApplyAlpha();
}

// ===== 毎フレーム：出しておく秒を減らし、透明度を近づける =====
void TipView::Update() {
	const float deltaTime = Time::GetRealDeltaTime(); // スローでも同じ秒で（ポーズの間は止まる）

	// --- 消し始めるか（Show Seconds が 0 なら消さない）---
	if (isShowing_ && showSeconds_ > 0.0f) {
		remaining_ -= deltaTime;
		if (remaining_ <= 0.0f) {
			isShowing_ = false;
		}
	}

	// --- 透明度 ---
	if (isShowing_) {
		alpha_ = (fadeInSeconds_ > 0.0f) ? (std::min)(1.0f, alpha_ + deltaTime / fadeInSeconds_) : 1.0f;
	} else {
		alpha_ = (fadeOutSeconds_ > 0.0f) ? (std::max)(0.0f, alpha_ - deltaTime / fadeOutSeconds_) : 0.0f;
	}
	ApplyAlpha();
}


//=============================================================================
// 出す
//=============================================================================
// ===== 新しく選んで出す =====
void TipView::Show() {
	PickText();
	remaining_ = showSeconds_;
	isShowing_ = true;
	// Fade In Seconds が 0 なら、このフレームから見せる（ロード画面：シーンが一瞬見えないように）
	if (fadeInSeconds_ <= 0.0f) {
		alpha_ = 1.0f;
		ApplyAlpha();
	}
}

// ===== 消していく =====
void TipView::Hide() { isShowing_ = false; }

// ===== 選んで、子の Text に書く =====
void TipView::PickText() {
	if (!text_) {
		text_ = gameObject.FindChild(kTextName); // Start より先に Show を呼ばれることもあるので、ここで探す
	}
	if (TextComponent* text = text_.GetComponent<TextComponent>()) {
		const std::string tip = GameTips::PickRandom();
		text->text = tip.c_str();
	}
}

// ===== Alpha Group に書く =====
void TipView::ApplyAlpha() const {
	if (AlphaGroupComponent* group = GetComponent<AlphaGroupComponent>()) {
		group->alpha = alpha_;
	}
}


//=============================================================================
// Inspector
//=============================================================================
void TipView::Fields(ComponentUI& ui) {
	ui.Label("子に Text を置く。一番上に Alpha Group を付ける。文は Settings のウィンドウの GameTips で決める");
	ui.Field("Show On Start###showOnStart", showOnStart_, Tip("始めから出しておく（ゲームオーバーの画面）。外したら、BattleDirector が Show を呼ぶまで隠す"));
	ui.Field("Show Seconds###showSeconds", showSeconds_, AtLeast(0.0f).Tip("出してから消し始めるまでの秒（0 なら消さない）"));
	ui.Field("Fade In Seconds###fadeInSeconds", fadeInSeconds_, AtLeast(0.0f).Tip("見えきるまでの秒（Show On Start のときは使わない。すぐ見える）"));
	ui.Field("Fade Out Seconds###fadeOutSeconds", fadeOutSeconds_, AtLeast(0.0f).Tip("消えきるまでの秒"));
}
