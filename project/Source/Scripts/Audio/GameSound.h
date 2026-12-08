#pragma once
#include <cstdint>
#include <string>

#include <HTTEngine/ECS/ComponentUI.h>
#include <HTTEngine/Sound/AudioBus.h>

//=============================================================================
// ゲームの音を鳴らす入口
//=============================================================================
// エンジンの SoundManager（XAudio2 を読むので重い）を読むのは GameSound.cpp だけにする
// ここで鳴らした音は Entity に付かない：シーンを替えても止まらないので、長い音（BGM）は鳴らした Script が止める


// ===== Inspector で選ぶ音1つ（音のファイルと大きさ）=====
struct SoundCue {
	uint32_t sound = 0;  // 音のファイル（SoundManager::Load の番号。0 なら鳴らさない）
	float volume = 1.0f; // 大きさ（0 = 無音、1 = ファイルのまま）
};


namespace GameSound {
// ===== 鳴らす・止める =====
// 1回鳴らす（cue.sound が 0 なら何もしない）。返すのは鳴らした音の番号（止める・フェードに使う。鳴らさなければ 0）
uint32_t Play(const SoundCue& cue, AudioBus bus = AudioBus::SE);
// 繰り返し鳴らす（BGM）。返すのは鳴らした音の番号（鳴らさなければ 0）
uint32_t PlayLoop(const SoundCue& cue, AudioBus bus = AudioBus::BGM);
// 止める（0・鳴り終わった番号なら何もしない）
void Stop(uint32_t playHandle);
// 鳴っているか（鳴り終わった・止めた・0 なら false）
bool IsPlaying(uint32_t playHandle);

// ===== フェード（止めない時間ではなく、エンジンのフレームの秒で進む）=====
// 無音から volume まで seconds 秒かけて上げる
void FadeIn(uint32_t playHandle, float seconds, float volume);
// 今の大きさから無音まで seconds 秒かけて下げ、下げきったら止める
void FadeOut(uint32_t playHandle, float seconds);

// ===== 読む =====
// パスから音を読む（"resources/sounds/〇〇.wav"。同じパスなら前に読んだ番号を返す）。Timeline のイベント・Parameters の文字から使う
uint32_t Load(const std::string& path);

// ===== Inspector =====
// 音のファイルと大きさの2つの欄を出す（name は見出し、id は保存のキー。大きさは id に "Volume" を付けて保存）
void CueField(ComponentUI& ui, const char* name, const char* id, SoundCue& cue, const char* tip);
} // namespace GameSound
