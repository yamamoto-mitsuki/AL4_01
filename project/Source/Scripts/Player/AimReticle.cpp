#include "AimReticle.h"

#include <HTTEngine/Components/UI/ImageComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Input/InputManager.h>

#include "Source/Scripts/Player/PlayerAim.h"
#include "Source/Scripts/Player/PlayerController.h"

SCRIPT(AimReticle, "UI");


//=============================================================================
// 有効・無効
//=============================================================================
// ===== 有効になった =====
void AimReticle::OnEnable() { InputManager::SetCursorVisible(false); }

// ===== 無効になった・消える =====
void AimReticle::OnDisable() { InputManager::SetCursorVisible(true); }


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム =====
void AimReticle::LateUpdate() {
	// --- 早期リターン ---
	if (!player_) {
		return; // Player を入れ忘れている
	}
	const PlayerAim* aim = player_.GetComponent<PlayerAim>();
	if (aim == nullptr) {
		return;
	}

	// --- 出すか（反撃の間・倒れた後・操作を止めた後は消す。決めるのは PlayerController）---
	const PlayerController* controller = player_.GetComponent<PlayerController>();
	const bool isVisible = (controller == nullptr) || controller->CanAim(); // PlayerController が無ければ、いつも出す
	// 見た目は Image（ネコ耳の絵）でも Vector Shape でもよい（付いている方を出し消しする）
	if (ImageComponent* image = GetComponent<ImageComponent>()) {
		image->enabled = isVisible;
	}
	if (VectorShapeComponent* shape = GetComponent<VectorShapeComponent>()) {
		shape->enabled = isVisible;
	}

	// --- 画面の位置（真ん中 0・端 ±1）を、UI のピクセル（真ん中が 0、上が＋）に直して置く ---
	const Vector2 pixel = GameScreen::NdcToPixel(aim->GetScreenPosition());
	transform.translation.x = pixel.x;
	transform.translation.y = pixel.y;
}

//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void AimReticle::Fields(ComponentUI& ui) { ui.Field("Player###player", player_, Tip("照準を持つプレイヤー")); }