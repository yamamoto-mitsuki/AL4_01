#include "BattleDirector.h"

#include <algorithm>
#include <format>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Systems/Animation/TimelineSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Audio/BgmPlayer.h"
#include "Source/Scripts/Player/PlayerController.h"
#include "Source/Scripts/UI/PauseInput.h"

SCRIPT(BattleDirector, "Battle");

namespace {
// ===== 倒れているか（Health が無い・指していないときは、倒れていない扱い）=====
bool IsDefeated(const GameObject& target) {
	const HealthComponent* health = target.GetComponent<HealthComponent>();
	return health != nullptr && health->IsDefeated();
}
} // namespace


//=============================================================================
// 登場の演出
//=============================================================================
// ===== 始め：操作と攻撃を止めて、演出を流す =====
void BattleDirector::Start() {
	// --- 演出の間は、プレイヤーは動かず（照準も消える）、ボスは攻撃しない ---
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(false);
	}
	AttackTableSystem::SetEnabled(boss_.handle, false);

	// --- 体力のバーは、戦いが始まってから出す ---
	SetHudAlpha(0.0f);
	if (hud_ && hud_.GetComponent<AlphaGroupComponent>() == nullptr) {
		LogManager::Warning("BattleDirector：Hud に Alpha Group がありません（登場の演出の間も出たままになります）");
	}

	// --- 流す（選んでいない・読めないなら、すぐ戦う）---
	// Script の層で流す：Timeline Component を置かずに、この Script が「いつ流すか」を決める
	TimelinePlaySettings settings;
	settings.timeline = introTimeline_;
	if (introTimeline_ == 0 || !TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings)) {
		StartFighting();
	}
}

// ===== 演出が終わったか見る（カメラが戻りきったら終わり。Exit の Ease の秒も Timeline の長さに入る）=====
void BattleDirector::UpdateIntro() {
	const TimelineStatus status = TimelineSystem::GetStatus(gameObject.handle, TimelineLayer::Script);
	if (status.state == TimelinePlayState::Playing || status.state == TimelinePlayState::Paused) {
		return;
	}
	StartFighting();
}

// ===== 戦いを始める =====
void BattleDirector::StartFighting() {
	phase_ = BattlePhase::Fighting;
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(true);
	}
	AttackTableSystem::SetEnabled(boss_.handle, true);

	// --- BGM（登場の演出の間は鳴らさない）---
	if (BgmPlayer* bgm = bgm_.GetComponent<BgmPlayer>()) {
		bgm->Play(bgmFadeInSeconds_);
	}
}


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム =====
void BattleDirector::Update() {
	switch (phase_) {
	case BattlePhase::Intro:
		UpdateIntro();
		break;
	case BattlePhase::Fighting:
		FadeInHud(Time::GetRealDeltaTime()); // スロー・ヒットストップでも同じ秒で出す
		if (const BattleResult result = JudgeResult(); result != BattleResult::None) {
			Finish(result);
		}
		break;
	case BattlePhase::Finishing:
		FadeInHud(Time::GetRealDeltaTime()); // 出しきる前に決まったときも、出しきる
		UpdateFinishing(Time::GetRealDeltaTime()); // スローの速さで秒が変わらないように、止めない時間で数える（ポーズ中は Update が呼ばれないので進まない）
		break;
	case BattlePhase::Result:
		break;
	}
}

// ===== 無効になった・消える：スローの途中なら戻す =====
void BattleDirector::OnDisable() { EndSlow(); }


//=============================================================================
// 勝ち負け
//=============================================================================
// ===== 今のフレームの勝ち負け =====
BattleResult BattleDirector::JudgeResult() const {
	if (IsDefeated(boss_)) {
		return BattleResult::Clear; // 同じフレームに両方倒れたら、ボスを倒した方を取る
	}
	if (IsDefeated(player_)) {
		return BattleResult::GameOver;
	}
	return BattleResult::None;
}

// ===== 勝ち負けが決まった =====
void BattleDirector::Finish(BattleResult result) {
	result_ = result;
	phase_ = BattlePhase::Finishing;
	finishElapsed_ = 0.0f;

	// --- ポーズはもう開かせない（終わりの演出の間・結果の画面の上にポーズが重ならないように）---
	if (PauseInput* pause = GetComponent<PauseInput>()) {
		pause->SetAllowed(false);
	}

	// --- プレイヤーの操作を止める（倒した後に撃つ・回避しない。照準も消える。倒れるアニメ・着地などの体の動きはそのまま）---
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(false);
	}

	// --- スロー（前の速さは覚えておき、戻すときに使う）---
	savedTimeScale_ = Time::GetGameTimeScale();
	Time::SetGameTimeScale(slowTimeScale_);
	isSlowing_ = true;

	// --- BGM を消していく（結果の画面でジングルを鳴らす）---
	if (BgmPlayer* bgm = bgm_.GetComponent<BgmPlayer>()) {
		bgm->FadeOut(bgmFadeOutSeconds_);
	}
	LogManager::Log(std::format("BattleDirector：{}", result == BattleResult::Clear ? "クリア" : "ゲームオーバー"));
}

// ===== スロー → 待つ → 画面を出す =====
void BattleDirector::UpdateFinishing(float seconds) {
	finishElapsed_ += seconds;
	// --- スローを戻す（倒れるアニメの残りは普通の速さで見せる）---
	if (finishElapsed_ >= slowSeconds_) {
		EndSlow();
	}
	// --- 結果の画面を出す ---
	const float delay = (result_ == BattleResult::Clear) ? clearDelay_ : gameOverDelay_;
	if (finishElapsed_ < delay) {
		return;
	}
	EndSlow();         // Delay を Slow Seconds より短くしたとき
	SetHudAlpha(0.0f); // 結果の画面の後ろに、体力のバーを残さない
	GameSound::Play((result_ == BattleResult::Clear) ? clearJingle_ : gameOverJingle_, AudioBus::BGM);
	if (!UIScreen::Open(GetResultScreen())) {
		LogManager::Warning(std::format("BattleDirector：結果の画面を出せません: {}", GetResultScreen()));
	}
	phase_ = BattlePhase::Result; // 出せなくても、何度も試さない（警告が毎フレーム出ないように）
}

// ===== スローを戻す =====
void BattleDirector::EndSlow() {
	if (!isSlowing_) {
		return;
	}
	Time::SetGameTimeScale(savedTimeScale_);
	isSlowing_ = false;
}

// ===== HUD を出していく（Hud Fade Seconds かけて 0 → 1）=====
void BattleDirector::FadeInHud(float seconds) {
	AlphaGroupComponent* group = hud_.GetComponent<AlphaGroupComponent>();
	// --- 早期リターン ---
	if (group == nullptr) {
		return;
	}
	const float step = (hudFadeSeconds_ > 0.0f) ? seconds / hudFadeSeconds_ : 1.0f;
	group->alpha = (std::min)(1.0f, group->alpha + step);
}

// ===== HUD の透明度を書く =====
void BattleDirector::SetHudAlpha(float alpha) {
	if (AlphaGroupComponent* group = hud_.GetComponent<AlphaGroupComponent>()) {
		group->alpha = alpha;
	}
}

// ===== 結果ごとの画面の名前 =====
const std::string& BattleDirector::GetResultScreen() const { return (result_ == BattleResult::Clear) ? clearScreen_ : gameOverScreen_; }


//=============================================================================
// Inspector
//=============================================================================
void BattleDirector::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("プレイヤー（Health を見る。倒れたらゲームオーバー）"));
	ui.Field("Boss###boss", boss_, Tip("ボス（Health を見る。倒れたらクリア）。攻撃表は登場の演出の後に動かす"));
	ui.Field("Hud###hud", hud_, Tip("体力のバーなどの HUD をまとめた親（Alpha Group を付ける）。登場の演出の間は消し、戦いが始まったら Hud Fade Seconds で出す。結果の画面を出す時に消す"));
	ui.Field("Hud Fade Seconds###hudFadeSeconds", hudFadeSeconds_, AtLeast(0.0f).Tip("HUD を出しきるまでの秒（止めない時間。0 ですぐ）"));
	ui.Separator("Intro");
	ui.AssetField("Intro Timeline###introTimeline", introTimeline_, AssetType::Timeline, Tip("登場の演出（.timeline）。この Entity の上で流し、終わったら戦いを始める。トラックの対象は / で始まるシーンの一番上からのパス（/Boss など）。選ばなければ、すぐ戦う"));
	ui.Separator("Finish");
	ui.Field("Slow Time Scale###slowTimeScale", slowTimeScale_, Range(0.0f, 1.0f).Tip("勝ち負けが決まった瞬間のスローの速さ（1 で普通）"));
	ui.Field("Slow Seconds###slowSeconds", slowSeconds_, AtLeast(0.0f).Tip("スローにしておく秒（止めない時間）。過ぎたら普通の速さに戻して、倒れるアニメの残りを見せる"));
	ui.Field("Clear Delay###clearDelay", clearDelay_, AtLeast(0.0f).Tip("ボスを倒してから、クリアの画面を出すまでの秒（止めない時間。Slow Seconds も入る）。ボスの Down は 2 秒"));
	ui.Field("Game Over Delay###gameOverDelay", gameOverDelay_, AtLeast(0.0f).Tip("プレイヤーが倒れてから、ゲームオーバーの画面を出すまでの秒（止めない時間。Slow Seconds も入る）。プレイヤーの Down は 1.33 秒"));
	ui.Separator("Screens");
	ui.Field("Clear Screen###clearScreen", clearScreen_, Tip("クリアの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）"));
	ui.Field("Game Over Screen###gameOverScreen", gameOverScreen_, Tip("ゲームオーバーの画面の名前"));
	ui.Separator("Sounds");
	ui.Field("Bgm###bgm", bgm_, Tip("ボス戦の BGM（BgmPlayer を付けた Entity。Play On Start を外しておく）。登場の演出の間は鳴らさず、戦いの始めに上げる"));
	ui.Field("Bgm Fade In Seconds###bgmFadeInSeconds", bgmFadeInSeconds_, AtLeast(0.0f).Tip("戦いの始めに BGM を上げきるまでの秒"));
	ui.Field("Bgm Fade Out Seconds###bgmFadeOutSeconds", bgmFadeOutSeconds_, AtLeast(0.0f).Tip("勝ち負けが決まってから BGM を消しきるまでの秒"));
	GameSound::CueField(ui, "Clear Jingle", "clearJingle", clearJingle_, "クリアの画面を出す時に鳴らす曲（BGM の音量が掛かる）");
	GameSound::CueField(ui, "Game Over Jingle", "gameOverJingle", gameOverJingle_, "ゲームオーバーの画面を出す時に鳴らす曲（BGM の音量が掛かる）");
}
