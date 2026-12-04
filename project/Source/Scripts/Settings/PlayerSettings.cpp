#include "PlayerSettings.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <optional>
#include <string>

#include <externals/magic_enum/magic_enum.hpp>

#include <HTTEngine/UI/GlobalVariables.h>

namespace {
constexpr int kInputCount = magic_enum::enum_count<AimInput>(); // 照準を動かす入力の数（AimInput の数）
const std::string kGroupName = "AimSensitivity";                // Settings のウィンドウのグループ（Parameters/AimSensitivity/ に保存）
const std::string kDefaultLevelItem = "Default Level";          // 項目：初めの段階（遊ぶ人がまだ選んでいないときの段階。1〜5）

// ===== 入力1つ分のSettingsに出す項目の始めの値（保存したファイルが無いときに使う） =====
struct SensitivityDefaults {
	std::string category;                                             // Settings のカテゴリの名前（Parameters/AimSensitivity/<これ>.json）
	std::array<float, PlayerSettings::kSensitivityLevelCount> values; // 段階 1〜5 の値
	int32_t defaultLevel;                                             // 初めの段階
};

// AimInput の順（Mouse・Pad）
const std::array<SensitivityDefaults, kInputCount> kDefaults = {
    {
     {"Mouse", {0.5f, 0.75f, 1.0f, 1.5f, 2.0f}, 3},           // マウス：1つ数えたら照準を何ピクセル動かすか（1 で Windows の矢印とおよそ同じ）
     {"Pad", {600.0f, 900.0f, 1200.0f, 1600.0f, 2000.0f}, 3}, // パッド：右スティックを倒しきったときの照準の速さ（ピクセル／秒）
    }
};
std::array<std::optional<int>, kInputCount> chosenLevels; // 遊ぶ人が選んだ段階（まだ選んでいなければ空）

// ===== 道具 =====
size_t ToIndex(AimInput input) { return static_cast<size_t>(input); }
std::string LevelItemName(int level) { return std::format("Level {}", level); } // 項目の名前（"Level 1" など）
int ClampLevel(int level) { return std::clamp(level, 1, PlayerSettings::kSensitivityLevelCount); }
} // namespace


//=============================================================================
// 初期化
//=============================================================================
void PlayerSettings::Initialize() { 
    GlobalVariables* gv = GlobalVariables::GetInstance();
	for (const SensitivityDefaults& defaults : kDefaults) {
		GlobalVariables::CategoryBuilder category = gv->Group(kGroupName).Category(defaults.category);
		// --- 段階ごとの値（Level 1 が一番遅い）---
		for (int level = 1; level <= kSensitivityLevelCount; ++level) {
			category.Add<float>(LevelItemName(level), defaults.values[level - 1]);
		}
		// --- 初めの段階 ---
		category.Add<int32_t>(kDefaultLevelItem, defaults.defaultLevel);
	}
}


//=============================================================================
// 照準の感度
//=============================================================================
// ===== 今の段階 =====
int PlayerSettings::GetSensitivityLevel(AimInput input) {
	const std::optional<int>& chosen = chosenLevels[ToIndex(input)];
	if (chosen.has_value()) {
		return *chosen; // 遊ぶ人が選んだ段階
	}
	const std::string& category = kDefaults[ToIndex(input)].category;
	return ClampLevel(GlobalVariables::GetInstance()->Get<int32_t>(kGroupName, category, kDefaultLevelItem));
}

// ===== 遊ぶ人が選んだ段階にする =====
void PlayerSettings::SetSensitivityLevel(AimInput input, int level) { chosenLevels[ToIndex(input)] = ClampLevel(level); }

// ===== 今の段階の値 =====
float PlayerSettings::GetSensitivity(AimInput input) {
	const std::string& category = kDefaults[ToIndex(input)].category;
	return GlobalVariables::GetInstance()->Get<float>(kGroupName, category, LevelItemName(GetSensitivityLevel(input)));
}