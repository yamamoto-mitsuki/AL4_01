#include "TitleMenu.h"

#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Engine.h>
#include <HTTEngine/Scene/SceneManager.h>
#include <HTTEngine/Scene/SceneTransition.h>

SCRIPT(TitleMenu, "UI");

namespace {
// --- 項目の Entity の名前（Hierarchy の Items の子の名前と同じにする）---
constexpr std::string_view kItemTutorial = "Tutorial";   // チュートリアル
constexpr std::string_view kItemGameStart = "GameStart"; // ボス戦
constexpr std::string_view kItemQuit = "Quit";           // 終わる
} // namespace


//=============================================================================
// 決める
//=============================================================================
bool TitleMenu::Decide(const std::string& itemName) {
	if (itemName == kItemTutorial) {
		return OpenScene(tutorialScene_);
	}
	if (itemName == kItemGameStart) {
		return OpenScene(gameScene_);
	}
	if (itemName == kItemQuit) {
		return QuitGame();
	}
	LogManager::Warning(std::format("TitleMenu：知らない項目の名前です（Tutorial・GameStart・Quit のどれかにする）: {}", itemName));
	return false;
}

// ===== シーンを替える =====
bool TitleMenu::OpenScene(const std::string& sceneName) {
	if (!SceneManager::HasScene(sceneName)) {
		LogManager::Warning(std::format("TitleMenu：シーンがありません: {}", sceneName));
		return false; // まだ作っていない（チュートリアルなど）。メニューはそのまま使える
	}
	return SceneTransition::LoadScene(sceneName);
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
	ui.Label("項目の名前：Tutorial・GameStart・Quit（この名前で、何をするか分ける）");
	ui.Field("Tutorial Scene###tutorialScene", tutorialScene_, Tip("Tutorial の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Game Scene###gameScene", gameScene_, Tip("GameStart の項目で開くシーンの名前（ボス戦）"));
}
