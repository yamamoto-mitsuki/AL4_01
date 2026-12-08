#include "EventEffect.h"

#include <charconv>
#include <format>
#include <string>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/ECS/GameObject.h>
#include <HTTEngine/Scene/Prefab/PrefabManager.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// Value を分ける
//=============================================================================
// ===== 最後の数を取り出す =====
// std::from_chars：文字の並びを数に直す（ロケールを見ず、失敗したら ec に理由が入る。例外を投げない）
std::string_view EventEffect::SplitNumber(std::string_view value, float& number) {
	const size_t space = value.rfind(' ');
	// --- 早期リターン ---
	if (space == std::string_view::npos) {
		return value; // 空白が無い：名前だけ
	}
	const std::string_view text = value.substr(space + 1);
	float parsed = 0.0f;
	if (std::from_chars(text.data(), text.data() + text.size(), parsed).ec != std::errc{}) {
		return value; // 最後が数ではない（パスに空白が入っているなど）
	}
	number = parsed;
	return value.substr(0, space);
}


//=============================================================================
// 出す・鳴らす
//=============================================================================
// ===== Prefab を出す =====
void EventEffect::Spawn(std::string_view value, const Vector3& position) {
	float scale = 1.0f;
	const std::string_view path = SplitNumber(value, scale);
	const uint32_t prefab = PrefabManager::Load(std::string(path));
	// --- 早期リターン ---
	if (prefab == 0) {
		LogManager::Warning(std::format("EventEffect：Prefab を読めません: {}", path));
		return;
	}
	const GameObject effect = GameObject::Instantiate(prefab, position);
	effect.transform.scale = {scale, scale, scale}; // 出る時の大きさ（Particle System が付くのは次のフレームの頭）
}

// ===== 音を鳴らす =====
void EventEffect::PlayEventSound(std::string_view value) {
	const SoundCue cue = {GameSound::Load(std::string(value)), 1.0f};
	// --- 早期リターン ---
	if (cue.sound == 0) {
		LogManager::Warning(std::format("EventEffect：音を読めません: {}", value));
		return;
	}
	GameSound::Play(cue);
}
