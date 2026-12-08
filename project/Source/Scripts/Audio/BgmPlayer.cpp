#include "BgmPlayer.h"

#include <HTTEngine/Scene/SceneTransition.h>

SCRIPT(BgmPlayer, "Audio");


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め =====
void BgmPlayer::Start() {
	wasTransitionBusy_ = SceneTransition::IsBusy(); // このシーンの幕が開いている途中なら true（それは「閉じ始めた」ではない）
	if (playOnStart_) {
		Play(startFadeSeconds_);
	}
}

// ===== 毎フレーム：シーンを替える幕が閉じ始めたら、幕と同じ秒で消す =====
// IsBusy は幕を閉じる間も開く間も true。開いている途中（このシーンが始まった直後）に消さないよう、
// 「Busy でなかった → Busy になった」フレームだけを閉じ始めとみなす
void BgmPlayer::Update() {
	const bool isBusy = SceneTransition::IsBusy();
	const bool isClosingStarted = isBusy && !wasTransitionBusy_;
	wasTransitionBusy_ = isBusy;
	if (isClosingStarted && !isFadingOut_ && IsPlaying()) {
		FadeOut(SceneTransition::kDefaultFadeTime);
	}
}

// ===== 無効になった・消える：止める =====
void BgmPlayer::OnDisable() {
	GameSound::Stop(playHandle_);
	playHandle_ = 0;
	isFadingOut_ = false;
}


//=============================================================================
// 鳴らす・消す
//=============================================================================
// ===== 鳴らす =====
void BgmPlayer::Play(float fadeSeconds) {
	// --- 早期リターン ---
	if (IsPlaying() && !isFadingOut_) {
		return; // もう鳴っている
	}

	// --- 消している途中なら止めて、頭から鳴らす ---
	GameSound::Stop(playHandle_);
	isFadingOut_ = false;
	playHandle_ = GameSound::PlayLoop(music_);
	if (fadeSeconds > 0.0f) {
		GameSound::FadeIn(playHandle_, fadeSeconds, music_.volume);
	}
}

// ===== 消して止める =====
void BgmPlayer::FadeOut(float fadeSeconds) {
	if (!IsPlaying()) {
		return;
	}
	GameSound::FadeOut(playHandle_, fadeSeconds);
	isFadingOut_ = true;
}

// ===== 鳴っているか =====
bool BgmPlayer::IsPlaying() const { return GameSound::IsPlaying(playHandle_); }


//=============================================================================
// Inspector
//=============================================================================
void BgmPlayer::Fields(ComponentUI& ui) {
	GameSound::CueField(ui, "Music", "music", music_, "繰り返し鳴らす曲（resources/sounds/bgm の下）");
	ui.Field("Play On Start###playOnStart", playOnStart_, Tip("シーンが始まったら鳴らす（ボス戦は外し、BattleDirector が戦いの始めに鳴らす）"));
	ui.Field("Start Fade Seconds###startFadeSeconds", startFadeSeconds_, AtLeast(0.0f).Tip("Play On Start で鳴らすとき、上げきるまでの秒（0 ならすぐ）"));
}
