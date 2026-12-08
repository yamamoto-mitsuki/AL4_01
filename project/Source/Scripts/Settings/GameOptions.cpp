#include "GameOptions.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>

#include <externals/nlohmann/json.hpp>

#include <HTTEngine/Core/UserDataPath.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Engine.h>
#include <HTTEngine/Systems/Audio/AudioSystem.h>

#include "Source/Scripts/Settings/PlayerSettings.h"

namespace {
using json = nlohmann::json;

// --- 保存するファイル ---
constexpr const char* kFileName = "Options.json";           // UserData/ の下のファイル名
constexpr const char* kBgmKey = "bgm";                      // 音楽の音量の段階
constexpr const char* kSeKey = "se";                        // 効果音の音量の段階
constexpr const char* kAimSensitivityKey = "aimSensitivity"; // 照準の感度の段階
constexpr const char* kFullscreenKey = "fullscreen";        // フルスクリーンか

// --- 起動時のフルスクリーン ---
constexpr int kFullscreenDelayFrames = 3; // 起動してから、フルスクリーンに替えるまでに描くフレームの数（GPU の枠が一周してから替える）
std::optional<bool> pendingFullscreen;     // まだ効かせていない、保存してあったフルスクリーン（無ければ待っていない）
int pendingFrames = 0;                     // 効かせるまでに、あと何フレーム描くか

// ===== 道具 =====
std::filesystem::path GetPath() { return UserDataPath::GetDirectory() / kFileName; }
int ClampVolumeLevel(int level) { return std::clamp(level, 0, GameOptions::kVolumeLevelCount); }
int ClampSensitivityLevel(int level) { return std::clamp(level, 1, PlayerSettings::kSensitivityLevelCount); }

// メインのウィンドウ（まだ無ければ nullptr）
Win32Window* GetMainWindow() { return Engine::GetWindowManager()->GetMainWindow(); }

// ファイルの値を読む（無い・数でないなら fallback）
int ReadInt(const json& root, const char* key, int fallback) {
	const auto it = root.find(key);
	return (it != root.end() && it->is_number_integer()) ? it->get<int>() : fallback;
}
} // namespace


//=============================================================================
// 読む・書く
//=============================================================================
// ===== 読んで効かせる =====
void GameOptions::Initialize() {
	std::ifstream ifs(GetPath());
	if (!ifs) {
		return; // まだ一度も設定を変えていない（今の値のまま）
	}
	const json root = json::parse(ifs, nullptr, false); // 壊れていても例外を出さない（is_discarded で分かる）
	if (root.is_discarded() || !root.is_object()) {
		LogManager::Warning("GameOptions：設定のファイルが読めないので、初めの設定のままにします");
		return;
	}

	// --- 効かせる（保存はしない。読んだ物と同じなので）---
	AudioSystem::SetBusVolume(AudioBus::BGM, static_cast<float>(ClampVolumeLevel(ReadInt(root, kBgmKey, GetVolumeLevel(AudioBus::BGM)))) / kVolumeLevelCount);
	AudioSystem::SetBusVolume(AudioBus::SE, static_cast<float>(ClampVolumeLevel(ReadInt(root, kSeKey, GetVolumeLevel(AudioBus::SE)))) / kVolumeLevelCount);
	const int sensitivity = ClampSensitivityLevel(ReadInt(root, kAimSensitivityKey, GetAimSensitivityLevel()));
	PlayerSettings::SetSensitivityLevel(AimInput::Mouse, sensitivity);
	PlayerSettings::SetSensitivityLevel(AimInput::Pad, sensitivity);
	if (const auto it = root.find(kFullscreenKey); it != root.end() && it->is_boolean()) {
#ifndef USE_IMGUI
		// エディタ（ImGui のあるビルド）では替えない（エディタの画面ごと広がってしまうので）
		// まだ1フレームも描いていないので、ここでは覚えるだけ（Update で替える）
		pendingFullscreen = it->get<bool>();
		pendingFrames = kFullscreenDelayFrames;
#endif
	}
}

// ===== 毎フレーム：起動時のフルスクリーンを、数フレーム描いた後に効かせる =====
void GameOptions::Update() {
	if (!pendingFullscreen.has_value()) {
		return;
	}
	if (pendingFrames > 0) {
		--pendingFrames;
		return;
	}
	Win32Window* window = GetMainWindow();
	if (window == nullptr) {
		pendingFullscreen.reset();
		return;
	}
	// --- ウィンドウが手前（操作を受ける窓）になるまで待つ ---
	// 起動した直後は、起動した側（Visual Studio・エクスプローラー）がまだ手前。その間に画面いっぱいへ替えると止まりやすい
	if (GetForegroundWindow() != window->GetHWND()) {
		return;
	}
	// --- 替える（保存はしない。読んだ物と同じなので）---
	window->SetFullscreen(*pendingFullscreen);
	pendingFullscreen.reset();
}

// ===== 書く =====
void GameOptions::Save() {
	const std::filesystem::path path = GetPath();
	std::error_code ec;
	std::filesystem::create_directories(path.parent_path(), ec);
	std::ofstream ofs(path);
	if (!ofs) {
		LogManager::Warning(std::format("GameOptions：保存できません: {}", path.string()));
		return;
	}
	json root;
	root[kBgmKey] = GetVolumeLevel(AudioBus::BGM);
	root[kSeKey] = GetVolumeLevel(AudioBus::SE);
	root[kAimSensitivityKey] = GetAimSensitivityLevel();
	root[kFullscreenKey] = IsFullscreen();
	ofs << root.dump(4);
}


//=============================================================================
// 音量
//=============================================================================
// ===== 今の段階（音量 0〜1 を 10 段に丸める）=====
int GameOptions::GetVolumeLevel(AudioBus bus) {
	return ClampVolumeLevel(static_cast<int>(std::lround(AudioSystem::GetBusVolume(bus) * kVolumeLevelCount)));
}

// ===== 変える =====
void GameOptions::SetVolumeLevel(AudioBus bus, int level) {
	AudioSystem::SetBusVolume(bus, static_cast<float>(ClampVolumeLevel(level)) / kVolumeLevelCount);
	Save();
}


//=============================================================================
// 照準の感度
//=============================================================================
// ===== 今の段階（マウスの段階を見せる。変えるときは両方同じにする）=====
int GameOptions::GetAimSensitivityLevel() { return PlayerSettings::GetSensitivityLevel(AimInput::Mouse); }

// ===== 変える =====
void GameOptions::SetAimSensitivityLevel(int level) {
	const int clamped = ClampSensitivityLevel(level);
	PlayerSettings::SetSensitivityLevel(AimInput::Mouse, clamped);
	PlayerSettings::SetSensitivityLevel(AimInput::Pad, clamped);
	Save();
}


//=============================================================================
// フルスクリーン
//=============================================================================
// ===== 今フルスクリーンか =====
bool GameOptions::IsFullscreen() {
	// 起動時のフルスクリーンをまだ効かせていなければ、その値（すぐ設定画面を開いても、保存しても、ずれないように）
	if (pendingFullscreen.has_value()) {
		return *pendingFullscreen;
	}
	const Win32Window* window = GetMainWindow();
	return (window != nullptr) && window->GetIsFullscreen();
}

// ===== 替える =====
void GameOptions::SetFullscreen(bool isFullscreen) {
	pendingFullscreen.reset(); // 遊ぶ人が替えたので、起動時の値はもう効かせない
	if (Win32Window* window = GetMainWindow()) {
		window->SetFullscreen(isFullscreen);
	}
	Save();
}
