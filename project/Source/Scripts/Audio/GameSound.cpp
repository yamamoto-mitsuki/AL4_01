#include "GameSound.h"

#include <algorithm>
#include <format>

#include <HTTEngine/Math/Easing.h>
#include <HTTEngine/Sound/SoundManager.h>
#include <HTTEngine/String/ConvertString.h>

namespace {
constexpr float kMaxVolume = 2.0f; // Inspector で上げられる大きさの上限（Audio Source と同じ。ファイルの 2 倍まで）

// ===== 鳴らす（Play・PlayLoop の中身）=====
uint32_t PlayCue(const SoundCue& cue, bool loop, AudioBus bus) {
	if (cue.sound == 0) {
		return 0; // 音を選んでいない
	}
	return SoundManager::Play(cue.sound, loop, std::clamp(cue.volume, 0.0f, kMaxVolume), 1.0f, bus);
}
} // namespace


//=============================================================================
// 鳴らす・止める
//=============================================================================
// ===== 1回鳴らす =====
uint32_t GameSound::Play(const SoundCue& cue, AudioBus bus) { return PlayCue(cue, false, bus); }

// ===== 繰り返し鳴らす =====
uint32_t GameSound::PlayLoop(const SoundCue& cue, AudioBus bus) { return PlayCue(cue, true, bus); }

// ===== 止める =====
void GameSound::Stop(uint32_t playHandle) {
	if (IsPlaying(playHandle)) { // 鳴り終わった番号を渡すと、エンジンが警告を出すので先に見る
		SoundManager::Stop(playHandle);
	}
}

// ===== 鳴っているか =====
bool GameSound::IsPlaying(uint32_t playHandle) { return playHandle != 0 && SoundManager::IsPlaying(playHandle); }


//=============================================================================
// フェード
//=============================================================================
// ===== 上げる =====
void GameSound::FadeIn(uint32_t playHandle, float seconds, float volume) {
	if (!IsPlaying(playHandle)) {
		return;
	}
	SoundManager::FadeIn(playHandle, (std::max)(seconds, 0.0f), std::clamp(volume, 0.0f, kMaxVolume), Ease::Type::Linear);
}

// ===== 下げて止める（目標が 0 なので、下げきったらエンジンが止める）=====
void GameSound::FadeOut(uint32_t playHandle, float seconds) {
	if (!IsPlaying(playHandle)) {
		return;
	}
	if (seconds <= 0.0f) {
		SoundManager::Stop(playHandle); // 0 秒なら、すぐ止める
		return;
	}
	SoundManager::FadeOut(playHandle, seconds, 0.0f, Ease::Type::Linear);
}


//=============================================================================
// 読む
//=============================================================================
uint32_t GameSound::Load(const std::string& path) {
	if (path.empty()) {
		return 0;
	}
	return SoundManager::Load(ToPath(path)); // UTF-8 の文字から作るときは ToPath を通す（SoundManager::Load の説明）
}


//=============================================================================
// Inspector
//=============================================================================
void GameSound::CueField(ComponentUI& ui, const char* name, const char* id, SoundCue& cue, const char* tip) {
	const std::string soundLabel = std::format("{}###{}", name, id);
	const std::string volumeLabel = std::format("{} Volume###{}Volume", name, id);
	ui.AssetField(soundLabel.c_str(), cue.sound, AssetType::Sound, Tip(tip));
	ui.Field(volumeLabel.c_str(), cue.volume, Range(0.0f, kMaxVolume).Tip("大きさ（0 = 無音、1 = ファイルのまま、2 = 2倍）"));
}
