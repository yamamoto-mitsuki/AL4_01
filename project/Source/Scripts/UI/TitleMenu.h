#pragma once
#include <string>

#include "MenuBase.h"

//=============================================================================
// タイトルのメニュー
//=============================================================================

/// <summary>
/// タイトルのメニュー（Tutorial・GameStart・Quit）
/// <para>項目の Entity の名前で、何をするか分ける。名前は TitleMenu.cpp の kItem〇〇 と同じにする</para>
/// </summary>
class TitleMenu : public MenuBase {
public:
	void Fields(ComponentUI& ui) override;

protected:
	bool Decide(const std::string& itemName) override;

private:
	static bool OpenScene(const std::string& sceneName); // 幕を閉じてシーンを替える（替えられたら true）
	static bool QuitGame();                              // ゲームを終わる（エディタでは終わらないので false）

	// ===== Inspector で変える値 =====
	std::string tutorialScene_ = "Tutorial"; // Tutorial の項目で開くシーンの名前
	std::string gameScene_ = "GameScene";    // GameStart の項目で開くシーンの名前（ボス戦）
};
