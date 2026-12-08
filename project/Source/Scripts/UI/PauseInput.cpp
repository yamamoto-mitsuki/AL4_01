#include "PauseInput.h"

#include <HTTEngine/Scene/SceneTransition.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/Settings/MenuSounds.h"

SCRIPT(PauseInput, "UI");


//=============================================================================
// 更新
//=============================================================================
void PauseInput::Update() {
	// --- 早期リターン ---
	if (!isAllowed_ || Time::IsGamePaused() || SceneTransition::IsBusy()) {
		return; // 開かせない間・ほかの画面が止めている（ここはふつう呼ばれない）・幕の間
	}
	if (!GameInput::IsTriggered(InputActionNames::kPause)) {
		return;
	}
	if (UIScreen::Open(pauseScreen_)) { // もう出ている・消している途中なら、何もしない（false が返るだけ）
		MenuSounds::Play(MenuSound::Open);
	}
}


//=============================================================================
// Inspector
//=============================================================================
void PauseInput::Fields(ComponentUI& ui) {
	ui.Field("Pause Screen###pauseScreen", pauseScreen_, Tip("Pause（Esc・Start）で開く画面の名前（resources/ui/〇〇.uiscreen の 〇〇）。画面の一番上に InGameMenu（Close On Cancel を入れる）を付ける"));
}
