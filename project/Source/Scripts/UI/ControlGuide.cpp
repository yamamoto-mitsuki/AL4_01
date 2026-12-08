#include "ControlGuide.h"

#include <algorithm>
#include <cmath>

#include <HTTEngine/Components/UI/ImageComponent.h>
#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Input/Action/GameInput.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Math/Easing.h>
#include <HTTEngine/Time/EngineTime.h>

#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(ControlGuide, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kFireName = "Fire";   // 発射の札
constexpr const char* kDodgeName = "Dodge"; // 回避の札
constexpr const char* kPlateName = "Plate"; // 板
constexpr const char* kIconName = "Icon";   // ボタンの絵
constexpr const char* kLabelName = "Label"; // 名前

// ===== input_icons.png のコマ（Tools/IconGen/InputIcons.cs で描いた順）=====
constexpr int kFrameMouseLeft = 0; // マウスの左ボタン
constexpr int kFrameSpace = 1;     // Space キー
constexpr int kFrameRT = 2;        // RT
constexpr int kFrameA = 3;         // A

constexpr int kPadIndex = 0; // 見るコントローラー（1 人用なので 0 番だけ）
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：子を探し、今つながっている方の絵で跳ねて出す =====
void ControlGuide::Start() {
	SetupRow(rows_[0], kFireName, InputActionNames::kFire, kFrameMouseLeft, kFrameRT);
	SetupRow(rows_[1], kDodgeName, InputActionNames::kDodge, kFrameSpace, kFrameA);
	isPad_ = InputManager::IsGamepadConnected(kPadIndex);
	ApplyDevice(isPad_, true);
}

// ===== 毎フレーム =====
void ControlGuide::Update() {
	// ポーズの間は止める（ヒットストップ・スローの間は、押した手ごたえを遅らせないよう止めない）
	const float deltaTime = Time::GetRealDeltaTime();

	// --- つなぐ・外すを見る ---
	const bool isPad = InputManager::IsGamepadConnected(kPadIndex);
	if (isPad != isPad_) {
		isPad_ = isPad;
		ApplyDevice(isPad_, true);
	}

	for (Row& row : rows_) {
		UpdateRow(row, deltaTime);
	}
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== 子を探して元の見た目を覚える =====
void ControlGuide::SetupRow(Row& row, const char* name, std::string_view action, int keyboardFrame, int padFrame) {
	row.root = gameObject.FindChild(name);
	row.action = action;
	row.keyboardFrame = keyboardFrame;
	row.padFrame = padFrame;
	// --- 早期リターン ---
	if (!row.root) {
		LogManager::Warning("ControlGuide：子の札（Fire・Dodge）のどちらかが見つかりません");
		return;
	}
	row.plate = row.root.FindChild(kPlateName);
	row.icon = row.root.FindChild(kIconName);
	row.label = row.root.FindChild(kLabelName);
	if (!row.plate || !row.icon || !row.label) {
		LogManager::Warning("ControlGuide：札の子（Plate・Icon・Label）のどれかが見つかりません");
	}

	// --- 元の見た目（Inspector で決めた物）を覚える ---
	row.rootScale = row.root.transform.scale;
	if (row.icon) {
		row.iconScale = row.icon.transform.scale;
		row.iconY = row.icon.transform.translation.y;
	}
	if (const VectorShapeComponent* shape = row.plate.GetComponent<VectorShapeComponent>()) {
		row.plateColor = shape->color;
		row.plateGradient = shape->gradientColor;
	}
	if (const TextComponent* text = row.label.GetComponent<TextComponent>()) {
		row.labelGlow = text->glowWidth;
	}
}

// ===== 絵のコマを替える =====
void ControlGuide::ApplyDevice(bool isPad, bool withPop) {
	for (size_t i = 0; i < rows_.size(); ++i) {
		Row& row = rows_[i];
		if (ImageComponent* image = row.icon.GetComponent<ImageComponent>()) {
			image->frame = isPad ? row.padFrame : row.keyboardFrame;
		}
		if (withPop) {
			row.popTime = -popStagger_ * static_cast<float>(i); // 下の段ほど遅れて出る
		}
	}
}

// ===== 跳ねる・押す・光るを書く =====
void ControlGuide::UpdateRow(Row& row, float deltaTime) {
	// --- 早期リターン ---
	if (!row.root) {
		return;
	}

	// --- 跳ねて出てくる（0 から少し行き過ぎて元の大きさへ）---
	row.popTime += deltaTime;
	float pop = 1.0f;
	if (popSeconds_ > 0.0f) {
		const float t = Ease::Clamp(row.popTime / popSeconds_); // 待っている間（マイナス）は 0
		pop = Ease::OutBack(t, 0.0f, 1.0f, 2.2f);
	}
	row.root.transform.scale = row.rootScale * pop;

	// --- 押している間：絵がへこむ ---
	const bool isPressed = GameInput::IsPressed(row.action);
	if (row.icon) {
		row.icon.transform.scale = row.iconScale * (isPressed ? pressScale_ : 1.0f);
		row.icon.transform.translation.y = row.iconY - (isPressed ? pressSink_ : 0.0f);
	}

	// --- 板の色：押している間は Press Color、離すと Flash Seconds かけて元へ ---
	row.flashTimer = (std::max)(0.0f, row.flashTimer - deltaTime);
	float glow = 0.0f; // 0：元の色 1：Press Color
	if (isPressed) {
		glow = 1.0f;
		row.flashTimer = flashSeconds_; // 離した時に、ここから戻り始める
	} else if (flashSeconds_ > 0.0f) {
		glow = row.flashTimer / flashSeconds_;
	}
	if (VectorShapeComponent* shape = row.plate.GetComponent<VectorShapeComponent>()) {
		shape->color = Lerp(row.plateColor, pressColor_, glow);
		shape->gradientColor = Lerp(row.plateGradient, pressColor_, glow);
	}
	if (TextComponent* text = row.label.GetComponent<TextComponent>()) {
		text->glowWidth = std::lerp(row.labelGlow, pressGlow_, glow);
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void ControlGuide::Fields(ComponentUI& ui) {
	ui.Separator("Pop");
	ui.Field("Pop Seconds###popSeconds", popSeconds_, AtLeast(0.0f).Tip("コントローラーをつなぐ・外すで絵が替わる時に、札が跳ねて出てくる秒（0 で跳ねない）"));
	ui.Field("Pop Stagger###popStagger", popStagger_, AtLeast(0.0f).Tip("下の段が遅れて跳ねる秒（上の段から順に出てくる）"));
	ui.Separator("Press");
	ui.Field("Press Scale###pressScale", pressScale_, Range(0.0f, 1.0f).Tip("ボタンを押している間の、絵の大きさの倍率（小さいほど深くへこむ）"));
	ui.Field("Press Sink###pressSink", pressSink_, AtLeast(0.0f).Tip("ボタンを押している間に、絵が下がるピクセル"));
	ui.Field("Flash Seconds###flashSeconds", flashSeconds_, AtLeast(0.0f).Tip("ボタンを離してから、札の色が元へ戻るまでの秒"));
	ui.ColorField("Press Color###pressColor", pressColor_, Tip("押している間の板の色（グラデーションの両方をこの色にする）"));
	ui.Field("Press Glow###pressGlow", pressGlow_, AtLeast(0.0f).Tip("押している間の名前の光の広さ（ピクセル）。光の色は Label の Text の Glow Color"));
}
