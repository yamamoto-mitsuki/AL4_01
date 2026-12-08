#include <HTTEngine/Engine.h>

#include "Source/Scripts/Settings/GameOptions.h"
#include "Source/Scripts/Settings/GameTips.h"
#include "Source/Scripts/Settings/MenuSounds.h"
#include "Source/Scripts/Settings/PlayerSettings.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	WindowConfig config;
	config.title = L"にゃんだーウィッチ"; // ウィンドウの名前（ゲームの名前。タイトルのロゴと同じ）
	config.width = 1280;
	config.height = 720;
#ifdef USE_IMGUI
	config.isImGui = true;
#endif
	Engine::Initialize(config, "Title");
	PlayerSettings::Initialize(); // 遊ぶ人の設定を Settings のウィンドウに登録する
	MenuSounds::Initialize();     // メニューの音を Settings のウィンドウに登録する
	GameTips::Initialize();      // 遊び方の Tips の文を Settings のウィンドウに登録する
	GameOptions::Initialize();    // 遊ぶ人が設定画面で変えた値（音量・感度・フルスクリーン）を読んで効かせる

	while (Engine::ProcessMessage()) {
		Engine::BeginFrame();
		Engine::GetWindowManager()->UpdateAll();
		Engine::GetWindowManager()->DrawAll();
		Engine::EndFrame();
		GameOptions::Update(); // 起動時のフルスクリーンを、数フレーム描いた後に効かせる
	}
	Engine::Finalize();
	return 0;
}
