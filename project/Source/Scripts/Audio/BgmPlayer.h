#pragma once
#include <cstdint>

#include <HTTEngine/ECS/Script.h>

#include "GameSound.h"

//=============================================================================
// シーンの BGM
//=============================================================================

/// <summary>
/// シーンの BGM を繰り返し鳴らす。BGM を鳴らすシーンに1つ置く（Entity の名前は "BGM"）
/// <para>Play On Start なら、シーンが始まったら鳴らす。外したら、ほかの Script（BattleDirector など）が Play で鳴らす</para>
/// <para>シーンを替える幕が閉じ始めたら、幕と同じ秒で消していく（ポーズ画面からのやり直しは、ポーズ中で Update が来ないので、幕の後に止まる）</para>
/// <para>無効になった・消える（シーンを替えた）ときに止める（GameSound で鳴らした音は、エンジンが止めないため）</para>
/// </summary>
class BgmPlayer : public Script {
public:
	void Start() override;
	void Update() override;
	void OnDisable() override; // 止める
	void Fields(ComponentUI& ui) override;

	// ===== ほかの Script から呼ぶ =====
	// 鳴らす（fadeSeconds 秒かけて上げる。0 ならすぐ元の大きさ）。もう鳴っていれば何もしない
	void Play(float fadeSeconds);
	// fadeSeconds 秒かけて消して止める（0 ならすぐ止める）
	void FadeOut(float fadeSeconds);
	// 鳴っているか（消している途中も true）
	bool IsPlaying() const;

private:
	// ===== Inspector で変える値 =====
	SoundCue music_ = {0, 0.8f};      // 鳴らす曲と大きさ
	bool playOnStart_ = true;         // シーンが始まったら鳴らす（ボス戦は外し、BattleDirector が戦いの始めに鳴らす）
	float startFadeSeconds_ = 1.0f;   // Play On Start で鳴らすとき、上げきるまでの秒

	// ===== 実行中だけの値 =====
	uint32_t playHandle_ = 0; // 鳴らしている音の番号（0 は鳴らしていない）
	bool isFadingOut_ = false; // 消している途中（幕で何度も消し始めないように）
	bool wasTransitionBusy_ = false; // 前のフレームで幕が動いていたか（閉じ始めた瞬間を見分ける）
};
