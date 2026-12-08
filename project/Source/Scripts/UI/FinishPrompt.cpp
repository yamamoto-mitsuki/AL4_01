#include "FinishPrompt.h"

#include <cmath>
#include <numbers>

#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Components/UI/ImageComponent.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Math/Easing.h>
#include <HTTEngine/Time/EngineTime.h>

SCRIPT(FinishPrompt, "UI");

namespace {
constexpr const char* kIconName = "Icon"; // ボタンの絵の子の名前
constexpr int kFrameEnter = 0;            // finish_icons.png のコマ：Enter キー
constexpr int kFrameRightThumb = 1;       // finish_icons.png のコマ：右スティック押し込み
constexpr int kPadIndex = 0;              // 見るコントローラー（1 人用なので 0 番だけ）
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：置いた大きさを覚えて、隠す =====
void FinishPrompt::Start() {
	baseScale_ = transform.scale;
	icon_ = gameObject.FindChild(kIconName);
	if (icon_) {
		iconScale_ = icon_.transform.scale;
	}
	state_ = State::Hidden;
	ApplyLook(1.0f, 0.0f);
}

// ===== 毎フレーム =====
void FinishPrompt::Update() {
	// --- 早期リターン ---
	if (state_ == State::Hidden) {
		return;
	}
	elapsed_ += Time::GetRealDeltaTime(); // スローでも同じ秒で動かす（ポーズの間は止まる）

	// --- 消している途中：広がりながら消える ---
	if (state_ == State::Hiding) {
		const float t = (hideSeconds_ > 0.0f) ? Ease::Clamp(elapsed_ / hideSeconds_) : 1.0f;
		ApplyLook(Ease::OutCubic(t, hideFromScale_, hideScale_), 1.0f - t);
		if (t >= 1.0f) {
			state_ = State::Hidden;
		}
		return;
	}

	// --- 出ている：たたきつけるように縮む → 脈打つ ---
	ApplyIcon(); // 途中でつないだ・外したとき
	float scale = 1.0f;
	if (elapsed_ < slamSeconds_) {
		scale = Ease::OutBack(Ease::Clamp(elapsed_ / slamSeconds_), startScale_, 1.0f, 1.4f);
	} else {
		const float phase = (pulseSeconds_ > 0.0f) ? (elapsed_ - slamSeconds_) / pulseSeconds_ : 0.0f;
		scale = 1.0f + pulseAmount_ * std::sin(phase * 2.0f * std::numbers::pi_v<float>);
	}
	const float alpha = (fadeInSeconds_ > 0.0f) ? Ease::Clamp(elapsed_ / fadeInSeconds_) : 1.0f;
	ApplyLook(scale, alpha);

	// --- ボタンの絵だけ、もう少し跳ねる（脈と同じ間隔で、押すボタンに目が行くように）---
	if (icon_ && elapsed_ >= slamSeconds_ && pulseSeconds_ > 0.0f) {
		const float phase = (elapsed_ - slamSeconds_) / pulseSeconds_;
		const float bounce = 1.0f + iconBounce_ * std::abs(std::sin(phase * std::numbers::pi_v<float>));
		icon_.transform.scale = iconScale_ * bounce;
	}
}


//=============================================================================
// 出す・消す
//=============================================================================
// ===== 出す =====
void FinishPrompt::Show() {
	state_ = State::Showing;
	elapsed_ = 0.0f;
	ApplyIcon();
	ApplyLook(startScale_, 0.0f);
	GameSound::Play(showSound_);
}

// ===== 消す =====
void FinishPrompt::Hide() {
	// --- 早期リターン ---
	if (state_ != State::Showing) {
		return;
	}
	hideFromScale_ = (baseScale_.x != 0.0f) ? transform.scale.x / baseScale_.x : 1.0f; // 脈の途中の大きさから広げる
	state_ = State::Hiding;
	elapsed_ = 0.0f;
}

// ===== つながっている方のボタンの絵 =====
void FinishPrompt::ApplyIcon() {
	if (ImageComponent* image = icon_.GetComponent<ImageComponent>()) {
		image->frame = InputManager::IsGamepadConnected(kPadIndex) ? kFrameRightThumb : kFrameEnter;
	}
}

// ===== 大きさと透明度を書く =====
void FinishPrompt::ApplyLook(float scale, float alpha) {
	transform.scale = baseScale_ * scale;
	if (AlphaGroupComponent* group = GetComponent<AlphaGroupComponent>()) {
		group->alpha = alpha;
	}
}


//=============================================================================
// Inspector
//=============================================================================
void FinishPrompt::Fields(ComponentUI& ui) {
	ui.Label("子に Icon（Image。finish_icons.png を横 2 コマ）と Text を置く。一番上に Alpha Group を付ける");
	ui.Field("Start Scale###startScale", startScale_, AtLeast(1.0f).Tip("出始めの大きさ（元の大きさに掛ける）。ここから 1 へ縮んで、たたきつけるように出る"));
	ui.Field("Slam Seconds###slamSeconds", slamSeconds_, AtLeast(0.0f).Tip("出始めの大きさから元の大きさへ縮むまでの秒"));
	ui.Field("Fade In Seconds###fadeInSeconds", fadeInSeconds_, AtLeast(0.0f).Tip("見えきるまでの秒（縮むより短くすると、大きいうちから見える）"));
	ui.Field("Pulse Amount###pulseAmount", pulseAmount_, AtLeast(0.0f).Tip("出た後に脈打つ大きさの幅（0.06 で ±6%）"));
	ui.Field("Pulse Seconds###pulseSeconds", pulseSeconds_, AtLeast(0.0f).Tip("脈打つ1回の秒"));
	ui.Field("Icon Bounce###iconBounce", iconBounce_, AtLeast(0.0f).Tip("ボタンの絵だけ余分に脈打つ幅（押すボタンに目が行くように）"));
	ui.Field("Hide Seconds###hideSeconds", hideSeconds_, AtLeast(0.0f).Tip("消えきるまでの秒"));
	ui.Field("Hide Scale###hideScale", hideScale_, AtLeast(0.0f).Tip("消えるときに広がる大きさ"));
	GameSound::CueField(ui, "Show Sound", "showSound", showSound_, "出た時の音（たたきつけた時）");
}
