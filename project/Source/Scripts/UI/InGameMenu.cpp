#include "InGameMenu.h"

#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(InGameMenu, "UI");

namespace {
// --- 項目の Entity の名前（画面の Items の子の名前と同じにする）---
constexpr std::string_view kItemResume = "Resume"; // 画面を閉じて続ける（ポーズ）
constexpr std::string_view kItemRetry = "Retry";   // シーンを最初からやり直す
constexpr std::string_view kItemNext = "Next";     // 次のシーンへ（チュートリアルの終わり → ボス戦）
constexpr std::string_view kItemTitle = "Title";   // タイトルへ戻る
} // namespace


//=============================================================================
// 決める・戻る
//=============================================================================
// ===== 決める =====
bool InGameMenu::Decide(const std::string& itemName) {
	if (itemName == kItemResume) {
		return CloseScreen();
	}
	if (itemName == kItemRetry) {
		return RestartScene();
	}
	if (itemName == kItemNext) {
		return OpenScene(nextScene_);
	}
	if (itemName == kItemTitle) {
		return OpenScene(titleScene_);
	}
	LogManager::Warning(std::format("InGameMenu：知らない項目の名前です（Resume・Retry・Next・Title のどれかにする）: {}", itemName));
	return false;
}

// ===== 戻る：Close On Cancel の画面だけ閉じる =====
bool InGameMenu::OnCancel() { return closeOnCancel_ && CloseScreen(); }

// ===== 戻るを押したか：ポーズ画面は、開いたボタン（Pause）でも閉じる =====
bool InGameMenu::IsCancelTriggered() const {
	if (closeOnCancel_ && GameInput::IsTriggered(InputActionNames::kPause)) {
		return true;
	}
	return MenuBase::IsCancelTriggered();
}

// ===== この画面を閉じる =====
// 閉じ始めるとゲームが動き出し（Pause Game の画面）、消し方の動きが終わると Entity ごと消える
bool InGameMenu::CloseScreen() { return UIScreen::CloseContaining(gameObject.handle); }


//=============================================================================
// Inspector
//=============================================================================
void InGameMenu::Fields(ComponentUI& ui) {
	MenuBase::Fields(ui);
	ui.Label("項目の名前：Resume・Retry・Next・Title（この名前で、何をするか分ける。画面ごとに要る物だけ置く）");
	ui.Field("Title Scene###titleScene", titleScene_, Tip("Title の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Next Scene###nextScene", nextScene_, Tip("Next の項目で開くシーンの名前（チュートリアルの終わりの画面で、ボス戦の GameScene）"));
	ui.Field("Close On Cancel###closeOnCancel", closeOnCancel_, Tip("戻る（Esc・B）・Pause（Esc・Start）でこの画面を閉じる。ポーズ画面だけ入れる"));
}
