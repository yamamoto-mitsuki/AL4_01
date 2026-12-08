#include "SkipGuide.h"

#include <algorithm>

#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Components/UI/ImageComponent.h>
#include <HTTEngine/Input/Action/GameInput.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Time/EngineTime.h>

#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(SkipGuide, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kIconAName = "Icon A"; // 先に押さえるボタンの絵
constexpr const char* kIconBName = "Icon B"; // 一緒に押すボタンの絵

// ===== skip_icons.png のコマ（Tools/IconGen/InputIcons.cs の SaveSkip で描いた順）=====
constexpr int kFrameShift = 0; // Shift キー
constexpr int kFrameEnter = 1; // Enter キー
constexpr int kFrameLB = 2;    // LB
constexpr int kFrameRB = 3;    // RB

constexpr int kPadIndex = 0;   // 見るコントローラー（1 人用なので 0 番だけ）
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を探して、隠す =====
void SkipGuide::Start() {
	SetupIcon(iconA_, kIconAName);
	SetupIcon(iconB_, kIconBName);
	alpha_ = 0.0f;
	remaining_ = 0.0f;
	if (AlphaGroupComponent* group = GetComponent<AlphaGroupComponent>()) {
		group->alpha = 0.0f;
	}
}

// ===== 毎フレーム：出す・消す・押した見た目 =====
void SkipGuide::Update() {
	const float deltaTime = Time::GetRealDeltaTime(); // スローでも同じ秒で（ポーズの間は止まる）

	// --- 出しておく秒を減らし、透明度を近づける ---
	remaining_ = (std::max)(0.0f, remaining_ - deltaTime);
	if (remaining_ > 0.0f) {
		alpha_ = (fadeInSeconds_ > 0.0f) ? (std::min)(1.0f, alpha_ + deltaTime / fadeInSeconds_) : 1.0f;
	} else {
		alpha_ = (fadeOutSeconds_ > 0.0f) ? (std::max)(0.0f, alpha_ - deltaTime / fadeOutSeconds_) : 0.0f;
	}
	if (AlphaGroupComponent* group = GetComponent<AlphaGroupComponent>()) {
		group->alpha = alpha_;
	}
	// --- 早期リターン ---
	if (alpha_ <= 0.0f) {
		return; // 見えていない
	}

	// --- 絵：つながっている方のボタン。押している方はへこむ ---
	const bool isPad = InputManager::IsGamepadConnected(kPadIndex);
	ApplyIcon(iconA_, isPad ? kFrameLB : kFrameShift, GameInput::IsPressed(InputActionNames::kSkipA));
	ApplyIcon(iconB_, isPad ? kFrameRB : kFrameEnter, GameInput::IsPressed(InputActionNames::kSkipB));
}


//=============================================================================
// 出す・消す
//=============================================================================
// ===== 出す =====
void SkipGuide::Show() { remaining_ = showSeconds_; }

// ===== 消していく =====
void SkipGuide::Hide() { remaining_ = 0.0f; }


//=============================================================================
// ボタンの絵
//=============================================================================
// ===== 子を探して大きさを覚える =====
void SkipGuide::SetupIcon(Icon& icon, const char* name) {
	icon.object = gameObject.FindChild(name);
	if (icon.object) {
		icon.scale = icon.object.transform.scale;
	}
}

// ===== コマと押した見た目 =====
void SkipGuide::ApplyIcon(Icon& icon, int frame, bool isPressed) const {
	// --- 早期リターン ---
	if (!icon.object) {
		return;
	}
	icon.object.transform.scale = icon.scale * (isPressed ? pressScale_ : 1.0f);
	if (ImageComponent* image = icon.object.GetComponent<ImageComponent>()) {
		image->frame = frame;
		image->color = isPressed ? Vector4{1.0f, 0.92f, 0.55f, 1.0f} : Vector4{1.0f, 1.0f, 1.0f, 1.0f}; // 押している間は黄色っぽく
	}
}


//=============================================================================
// Inspector
//=============================================================================
void SkipGuide::Fields(ComponentUI& ui) {
	ui.Label("子に Icon A・Icon B（Image。skip_icons.png を横 4 コマ）を置く。一番上に Alpha Group を付ける");
	ui.Field("Show Seconds###showSeconds", showSeconds_, AtLeast(0.0f).Tip("最後にボタンを押してから、出しておく秒"));
	ui.Field("Fade In Seconds###fadeInSeconds", fadeInSeconds_, AtLeast(0.0f).Tip("見えきるまでの秒"));
	ui.Field("Fade Out Seconds###fadeOutSeconds", fadeOutSeconds_, AtLeast(0.0f).Tip("消えきるまでの秒"));
	ui.Field("Press Scale###pressScale", pressScale_, AtLeast(0.0f).Tip("ボタンを押している間の絵の大きさの倍率（へこむ）"));
}
