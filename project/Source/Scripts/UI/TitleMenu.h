#pragma once
#include <string>

#include "MenuBase.h"

//=============================================================================
// タイトルのメニュー
//=============================================================================

/// <summary>
/// タイトルのメニュー（GameStart・Settings・Quit）
/// <para>項目の Entity の名前で、何をするか分ける。名前は TitleMenu.cpp の kItem〇〇 と同じにする</para>
/// </summary>
class TitleMenu : public MenuBase {
public:
	void Fields(ComponentUI& ui) override;

protected:
	bool Decide(const std::string& itemName) override;
	bool IsInputBlocked() const override; // 設定画面を開いている間は、入力を受けない

private:
	void OpenSettings() const; // 設定画面を開く
	static bool QuitGame();    // ゲームを終わる（エディタでは終わらないので false）

	// ===== Inspector で変える値 =====
	std::string gameScene_ = "GameScene";    // GameStart の項目で開くシーンの名前（ボス戦）
	std::string settingsScreen_ = "Options"; // Settings の項目で開く画面の名前（resources/ui/〇〇.uiscreen）
};
