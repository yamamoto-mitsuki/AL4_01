#include "MenuSounds.h"

#include <array>
#include <cstdint>
#include <string>

#include <externals/magic_enum/magic_enum.hpp>

#include <HTTEngine/UI/GlobalVariables.h>

#include "Source/Scripts/Audio/GameSound.h"

namespace {
const std::string kGroupName = "MenuSounds"; // Settings のウィンドウのグループ（Parameters/MenuSounds/ に保存）
const std::string kPathItem = "Path";        // 項目：音のファイル（resources からのパス）
const std::string kVolumeItem = "Volume";    // 項目：大きさ（0 = 無音、1 = ファイルのまま）

// ===== 音1つ分の始めの値（保存したファイルが無いときに使う）=====
struct MenuSoundDefaults {
	std::string path; // 音のファイル
	float volume;     // 大きさ
};

// MenuSound の順（Move・Decide・Back・Open）。カテゴリの名前は MenuSound の名前（magic_enum::enum_name）
const std::array<MenuSoundDefaults, magic_enum::enum_count<MenuSound>()> kDefaults = {
    {
     {"resources/sounds/ui/ui_move.wav", 1.0f},
     {"resources/sounds/ui/ui_decide.wav", 1.0f},
     {"resources/sounds/ui/ui_back.wav", 1.0f},
     {"resources/sounds/ui/ui_open.wav", 1.0f},
     }
};

// ===== 読んだ音（Settings の Path が変わったときだけ読み直す。毎回読むと、エンジンがそのたびにログを出すため）=====
struct LoadedSound {
	std::string path;    // 読んだときの Path
	uint32_t sound = 0;  // 読んだ音の番号
};
std::array<LoadedSound, magic_enum::enum_count<MenuSound>()> loadedSounds;

// MenuSound の名前（Settings のカテゴリの名前）
std::string CategoryName(MenuSound sound) { return std::string(magic_enum::enum_name(sound)); }
} // namespace


//=============================================================================
// 初期化
//=============================================================================
void MenuSounds::Initialize() {
	GlobalVariables* gv = GlobalVariables::GetInstance();
	// magic_enum::enum_values：enum の値を全部、書いた順に並べた配列（種類を足しても、ここは直さなくてよい）
	for (const MenuSound sound : magic_enum::enum_values<MenuSound>()) {
		const MenuSoundDefaults& defaults = kDefaults[static_cast<size_t>(sound)];
		gv->Group(kGroupName).Category(CategoryName(sound)).Add<std::string>(kPathItem, defaults.path).Add<float>(kVolumeItem, defaults.volume);
	}
}


//=============================================================================
// 鳴らす
//=============================================================================
void MenuSounds::Play(MenuSound sound) {
	const GlobalVariables* gv = GlobalVariables::GetInstance();
	const std::string category = CategoryName(sound);

	// --- Path が変わっていたら読み直す（最初の1回も）---
	LoadedSound& loaded = loadedSounds[static_cast<size_t>(sound)];
	const std::string path = gv->Get<std::string>(kGroupName, category, kPathItem);
	if (path != loaded.path || loaded.sound == 0) {
		loaded.path = path;
		loaded.sound = GameSound::Load(path);
	}

	// --- 鳴らす ---
	GameSound::Play({loaded.sound, gv->Get<float>(kGroupName, category, kVolumeItem)});
}
