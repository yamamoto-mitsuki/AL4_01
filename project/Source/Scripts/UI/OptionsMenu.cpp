#include "OptionsMenu.h"

#include <format>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Input/Action/GameInput.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Settings/GameOptions.h"
#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/Settings/MenuSounds.h"
#include "Source/Scripts/Settings/PlayerSettings.h"

SCRIPT(OptionsMenu, "UI");

namespace {
// --- 項目の Entity の名前（Hierarchy の Items の子の名前と同じにする）---
constexpr std::string_view kItemBgm = "BGM";               // 音楽の音量
constexpr std::string_view kItemSe = "SE";                 // 効果音の音量
constexpr std::string_view kItemAimSpeed = "AimSpeed";     // 照準の感度
constexpr std::string_view kItemFullscreen = "Fullscreen"; // フルスクリーン
constexpr std::string_view kItemBack = "Back";             // 閉じる

// --- 項目の子の名前 ---
const std::string kValueChild = "Value"; // 値の文字（Text）
const std::string kGaugeChild = "Gauge"; // 値の割合（Vector Shape の Gauge）

// ===== 段階を step だけ動かす（isWrap なら回る。そうでなければ端で止まる）=====
int StepLevel(int level, int step, int minLevel, int maxLevel, bool isWrap) {
	const int next = level + step;
	if (next > maxLevel) {
		return isWrap ? minLevel : maxLevel;
	}
	if (next < minLevel) {
		return isWrap ? maxLevel : minLevel;
	}
	return next;
}
} // namespace


//=============================================================================
// 決める・毎フレーム
//=============================================================================
// ===== 決めた（クリック・決めるボタン）=====
// 値の項目は 1 つ上げるだけで、画面は閉じない（false を返すと、続けて入力を受ける）
bool OptionsMenu::Decide(const std::string& itemName) {
	if (itemName == kItemBack) {
		return CloseScreen();
	}
	if (ChangeValue(itemName, +1, true)) {
		MenuSounds::Play(MenuSound::Decide);
	}
	return false;
}

// ===== 毎フレーム：左右で値を変え、見た目を今の値にする =====
void OptionsMenu::OnMenuUpdate(const std::string& selectedName, bool canInput) {
	if (canInput) {
		int step = 0;
		if (GameInput::IsTriggered(InputActionNames::kUILeft)) {
			step -= 1;
		}
		if (GameInput::IsTriggered(InputActionNames::kUIRight)) {
			step += 1;
		}
		if (step != 0 && ChangeValue(selectedName, step, false)) {
			MenuSounds::Play(MenuSound::Move); // 効果音の音量を変えたときは、新しい大きさで鳴るので確かめられる
		}
	}
	RefreshView(); // Alt+Enter でフルスクリーンを替えたときも合うように、毎フレーム
}


//=============================================================================
// 値
//=============================================================================
// ===== 値を変える =====
bool OptionsMenu::ChangeValue(std::string_view itemName, int step, bool isWrap) {
	if (itemName == kItemBgm || itemName == kItemSe) {
		const AudioBus bus = (itemName == kItemBgm) ? AudioBus::BGM : AudioBus::SE;
		const int level = GameOptions::GetVolumeLevel(bus);
		const int next = StepLevel(level, step, 0, GameOptions::kVolumeLevelCount, isWrap);
		if (next == level) {
			return false; // 端で止まった
		}
		GameOptions::SetVolumeLevel(bus, next);
		return true;
	}
	if (itemName == kItemAimSpeed) {
		const int level = GameOptions::GetAimSensitivityLevel();
		const int next = StepLevel(level, step, 1, PlayerSettings::kSensitivityLevelCount, isWrap);
		if (next == level) {
			return false;
		}
		GameOptions::SetAimSensitivityLevel(next);
		return true;
	}
	if (itemName == kItemFullscreen) {
		GameOptions::SetFullscreen(!GameOptions::IsFullscreen()); // ON・OFF の 2 つなので、どちらへ動かしても替わる
		return true;
	}
	return false; // 値の無い項目（Back）
}

// ===== 見た目を今の値にする =====
void OptionsMenu::RefreshView() const {
	constexpr float kVolumeCount = static_cast<float>(GameOptions::kVolumeLevelCount);
	constexpr float kSensitivityCount = static_cast<float>(PlayerSettings::kSensitivityLevelCount);
	const int bgm = GameOptions::GetVolumeLevel(AudioBus::BGM);
	const int se = GameOptions::GetVolumeLevel(AudioBus::SE);
	const int aim = GameOptions::GetAimSensitivityLevel();
	const bool isFullscreen = GameOptions::IsFullscreen();
	SetItemView(kItemBgm, std::format("{}", bgm), static_cast<float>(bgm) / kVolumeCount);
	SetItemView(kItemSe, std::format("{}", se), static_cast<float>(se) / kVolumeCount);
	SetItemView(kItemAimSpeed, std::format("{}", aim), static_cast<float>(aim) / kSensitivityCount);
	SetItemView(kItemFullscreen, isFullscreen ? "ON" : "OFF", isFullscreen ? 1.0f : 0.0f);
}

// ===== 1つの項目の見た目 =====
void OptionsMenu::SetItemView(std::string_view itemName, const std::string& text, float gaugeAmount) const {
	const GameObject items = gameObject.FindChild("Items");
	const GameObject item = items ? items.FindChild(std::string(itemName)) : GameObject{};
	if (!item) {
		return; // この画面に無い項目
	}
	if (const GameObject value = item.FindChild(kValueChild)) {
		if (TextComponent* component = value.GetComponent<TextComponent>()) {
			component->text = text.c_str();
		}
	}
	if (const GameObject gauge = item.FindChild(kGaugeChild)) {
		if (VectorShapeComponent* shape = gauge.GetComponent<VectorShapeComponent>()) {
			shape->gaugeAmount = gaugeAmount;
		}
	}
}


//=============================================================================
// 閉じる
//=============================================================================
// 閉じ始めると下の画面（タイトル）が動き出し、消し方の動きが終わると Entity ごと消える
bool OptionsMenu::CloseScreen() { return UIScreen::CloseContaining(gameObject.handle); }
