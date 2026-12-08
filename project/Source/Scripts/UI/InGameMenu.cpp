#include "InGameMenu.h"

#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Battle/BattleCheckpoint.h"
#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/Settings/MenuSounds.h"

SCRIPT(InGameMenu, "UI");

namespace {
// --- 項目の Entity の名前（画面の Items の子の名前と同じにする）---
constexpr std::string_view kItemResume = "Resume"; // 画面を閉じて続ける（ポーズ）
constexpr std::string_view kItemRetry = "Retry";   // シーンを最初からやり直す（中間地点も消す）
constexpr std::string_view kItemRetryPhase2 = "RetryPhase2"; // 第二形態からやり直す（第二形態に着いていなければ、項目ごと隠す）
constexpr std::string_view kItemSettings = "Settings"; // 設定画面を上に重ねて開く（ポーズ）
constexpr std::string_view kItemNext = "Next";     // 次のシーンへ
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
		BattleCheckpoint::Clear();
		BattleCheckpoint::RequestRetry(); // やり直しは演出を飛ばす
		return RestartScene();
	}
	if (itemName == kItemRetryPhase2) {
		BattleCheckpoint::RequestPhase2Start();
		BattleCheckpoint::RequestRetry();
		return RestartScene();
	}
	if (itemName == kItemSettings) {
		// 閉じたらまたこの画面で選ぶので、決め終わりにしない（決めた音は MenuBase が鳴らさないので、ここで）
		if (UIScreen::Open(settingsScreen_)) {
			MenuSounds::Play(MenuSound::Decide);
		} else {
			LogManager::Warning(std::format("InGameMenu：設定画面を開けません: {}", settingsScreen_));
		}
		return false;
	}
	if (itemName == kItemNext) {
		return OpenScene(nextScene_);
	}
	if (itemName == kItemTitle) {
		BattleCheckpoint::Clear();
		return OpenScene(titleScene_);
	}
	LogManager::Warning(std::format("InGameMenu：知らない項目の名前です（Resume・Retry・RetryPhase2・Settings・Next・Title のどれかにする）: {}", itemName));
	return false;
}

// ===== 始め：第二形態に着いていなければ、RetryPhase2 の項目を隠す（隠した項目は選べない）=====
void InGameMenu::OnStart() {
	if (BattleCheckpoint::HasPhase2()) {
		return;
	}
	if (const GameObject item = gameObject.FindChild("Items").FindChild(std::string(kItemRetryPhase2))) {
		item.SetActive(false);
	}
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

// ===== 設定画面を上に重ねている間は、入力を受けない（設定画面の戻るで、ポーズまで閉じないように）=====
bool InGameMenu::IsInputBlocked() const { return UIScreen::IsOpen(settingsScreen_); }

// ===== この画面を閉じる =====
// 閉じ始めるとゲームが動き出し（Pause Game の画面）、消し方の動きが終わると Entity ごと消える
bool InGameMenu::CloseScreen() { return UIScreen::CloseContaining(gameObject.handle); }


//=============================================================================
// Inspector
//=============================================================================
void InGameMenu::Fields(ComponentUI& ui) {
	MenuBase::Fields(ui);
	ui.Label("項目の名前：Resume・Retry（最初から）・RetryPhase2（第二形態から）・Settings・Next・Title（この名前で、何をするか分ける。画面ごとに要る物だけ置く）");
	ui.Field("Title Scene###titleScene", titleScene_, Tip("Title の項目で開くシーンの名前（resources/scenes/〇〇.scene.json の 〇〇）"));
	ui.Field("Next Scene###nextScene", nextScene_, Tip("Next の項目で開くシーンの名前"));
	ui.Field("Close On Cancel###closeOnCancel", closeOnCancel_, Tip("戻る（Esc・B）・Pause（Esc・Start）でこの画面を閉じる。ポーズ画面だけ入れる"));
	ui.Field("Settings Screen###settingsScreen", settingsScreen_, Tip("Settings の項目で上に重ねて開く画面の名前（resources/ui/〇〇.uiscreen の 〇〇）。開いている間、この画面は入力を受けない"));
}
