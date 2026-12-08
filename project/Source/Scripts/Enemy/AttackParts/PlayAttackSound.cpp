#include <HTTEngine/AI/AttackPart.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================
// 名前に PlaySound を使わない（Windows の PlaySound が #define で PlaySoundW に置き換わるため）


/// <summary>
/// ステップに入ったら、音を1回鳴らす（構えの威嚇・跳ぶ・しっぽを振るなど）
/// <para>Runs In で選んだステップに入った時に鳴らす。Whole Attack なら攻撃の始めに1回</para>
/// </summary>
class PlayAttackSound : public AttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 攻撃表に出す値 =====
	SoundCue sound_; // 鳴らす音と大きさ
};
ATTACK_PART(PlayAttackSound, "ステップに入ったら、音を1回鳴らす（Runs In のステップの始め。Whole Attack なら攻撃の始め）");


//=============================================================================
// 始まった
//=============================================================================
void PlayAttackSound::OnBegin(const AttackPartContext& /*context*/) { GameSound::Play(sound_); }


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void PlayAttackSound::Fields(ComponentUI& ui) {
	GameSound::CueField(ui, "Sound", "sound", sound_, "鳴らす音（resources/sounds/se/boss の下）");
}
