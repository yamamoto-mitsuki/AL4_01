#include <HTTEngine/Engine.h>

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

	while (Engine::ProcessMessage()) {
		Engine::BeginFrame();
		Engine::GetWindowManager()->UpdateAll();
		Engine::GetWindowManager()->DrawAll();
		Engine::EndFrame();
	}
	Engine::Finalize();
	return 0;
}
