#pragma once
#include <string>

#include "MenuBase.h"

//=============================================================================
// ゲーム中に出す画面のメニュー（ポーズ・クリア・ゲームオーバー）
//=============================================================================

/// <summary>
/// ゲーム中に出す画面（UI Screen）のメニュー。画面のファイルの一番上の Entity に付ける
/// <para>項目の名前：Resume（画面を閉じて続ける）・Retry（シーンを最初から）・RetryPhase2（ボス戦を第二形態から。着いていなければ隠す）・Settings（設定画面を重ねて開く）・Next（次のシーンへ）・Title（タイトルへ）。画面ごとに、要る項目だけ Items の子に置く</para>
/// <para>Close On Cancel を入れた画面（ポーズ）は、UICancel・Pause でも閉じる。クリア・ゲームオーバーは閉じない（入れない）</para>
/// </summary>
class InGameMenu : public MenuBase {
public:
	void Fields(ComponentUI& ui) override;

protected:
	void OnStart() override; // 第二形態に着いていなければ、RetryPhase2 の項目を隠す
	bool Decide(const std::string& itemName) override;
	bool OnCancel() override;
	bool IsInputBlocked() const override; // 設定画面を上に重ねている間は、入力を受けない
	bool IsCancelTriggered() const override;

private:
	bool CloseScreen(); // この Script が入っている画面を閉じる（閉じられたら true）

	// ===== Inspector で変える値 =====
	std::string titleScene_ = "Title"; // Title の項目で開くシーンの名前
	std::string nextScene_ = "GameScene"; // Next の項目で開くシーンの名前
	bool closeOnCancel_ = false;       // 戻る（UICancel）・Pause を押すと、この画面を閉じる（ポーズ画面だけ入れる）
	std::string settingsScreen_ = "Options"; // Settings の項目で上に重ねて開く画面の名前（resources/ui/〇〇.uiscreen）
};
