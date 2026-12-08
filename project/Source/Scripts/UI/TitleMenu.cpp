#include "TitleMenu.h"

#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Engine.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Battle/BattleCheckpoint.h"
#include "Source/Scripts/Settings/MenuSounds.h"

SCRIPT(TitleMenu, "UI");

namespace {
// --- 項目の Entity の名前（Hierarchy の Items の子の名前と同じにする）---
constexpr std::string_view kItemGameStart = "GameStart"; // ボス戦
constexpr std::string_view kItemSettings = "Settings";   // 設定画面を開く
constexpr std::string_view kItemQuit = "Quit";           // 終わる
} // namespace


//=============================================================================
// 決める
//=============================================================================
bool TitleMenu::Decide(const std::string& itemName) {
	if (itemName == kItemGameStart) {
		BattleCheckpoint::Clear(); // タイトルから始めるときは、いつも最初から
		return OpenScene(gameScene_);
	}
	if (itemName == kItemSettings) {
		OpenSettings();
		return false; // 閉じたらまたタイトルで選ぶので、決め終わりにしない（設定画面はゲームを止めるので、開いている間タイトルは入力を受けない）
	}
	if (itemName == kItemQuit) {
		return QuitGame();
	}
	LogManager::Warning(std::format("TitleMenu：知らない項目の名前です（GameStart・Settings・Quit のどれかにする）: {}", itemName));
	return false;
}

// ===== 設定画面を開いている間は、入力を受けない（Pause Game の画面なので普段は呼ばれないが、外したときのため）=====
bool TitleMenu::IsInputBlocked() const { return UIScreen::IsOpen(settingsScreen_); }

// ===== 設定画面を開く =====
// 決めた音と光は MenuBase が鳴らさない（Decide が false なので）ので、ここで鳴らす
void TitleMenu::OpenSettings() const {
	if (UIScreen::Open(settingsScreen_)) {
		MenuSounds::Play(MenuSound::Decide);
	} else {
		LogManager::Warning(std::format("TitleMenu：設定画面を開けません: {}", settingsScreen_));
	}
}

// ===== ゲームを終わる =====
bool TitleMenu::QuitGame() {
#ifdef USE_IMGUI
	// エディタ（ImGui のあるビルド）では終わらない。Play を止めるのはエディタのボタンで
	LogManager::Log("TitleMenu：Quit（製品版ではここでウィンドウを閉じる）");
	return false;
#else
	// エンジンに「終わる」関数は無いので、ウィンドウに「閉じて」の知らせを送る（× ボタンを押したのと同じ）
	PostMessage(Engine::GetWindowManager()->GetMainHWND(), WM_CLOSE, 0, 0);
	return true;
#endif
}


//=============================================================================
// Inspector
//=============================================================================
void TitleMenu::Fields(ComponentUI& ui) {
	MenuBase::Fields(ui);
	ui.Label("項目の名前：GameStart・Settings・Quit（この名前で、何をするか分ける）");
	ui.Field("Game Scene###gameScene", gameScene_, Tip("GameStart の項目で開くシーンの名前（ボス戦。resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Settings Screen###settingsScreen", settingsScreen_, Tip("Settings の項目で開く画面の名前（resources/ui/〇〇.uiscreen の 〇〇）。画面の一番上に OptionsMenu を付け、Pause Game を入れる"));
}
