#include "BattleDirector.h"

#include <algorithm>
#include <array>
#include <format>
#include <string_view>

#include <HTTEngine/Components/Combat/HealthComponent.h>
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Input/Action/GameInput.h>
#include <HTTEngine/Systems/Animation/TimelineSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Audio/BgmPlayer.h"
#include "Source/Scripts/Battle/BattleCheckpoint.h"
#include "Source/Scripts/Battle/ClearRanking.h"
#include "Source/Scripts/Player/PlayerController.h"
#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/UI/FinishPrompt.h"
#include "Source/Scripts/UI/PauseInput.h"
#include "Source/Scripts/UI/SkipGuide.h"
#include "Source/Scripts/UI/TipView.h"

SCRIPT(BattleDirector, "Battle");

namespace {
constexpr std::string_view kEventPlace = "Place";             // 演出の Timeline のイベント：ボスとプレイヤーを決めた位置へ動かす
constexpr std::string_view kEventPlaceFinish = "PlaceFinish"; // とどめの演出のイベント：ボスを決めた位置、プレイヤーをその前へ

// ===== 何かボタンを押した瞬間か（ムービーの間に、スキップの案内を出すため）=====
// 遊ぶ人が押しそうなボタンの Action（撃つ・回避・ポーズ・決める・戻る・とどめ・スキップ）
bool IsAnyButtonTriggered() {
	constexpr std::array kActions = {
	    InputActionNames::kFire, InputActionNames::kDodge, InputActionNames::kPause, InputActionNames::kUISubmit,
	    InputActionNames::kUICancel, InputActionNames::kFinish, InputActionNames::kSkipA, InputActionNames::kSkipB,
	};
	return std::ranges::any_of(kActions, [](std::string_view action) { return GameInput::IsTriggered(action); });
}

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
	// --- 演出の間は、プレイヤーは動かず（照準も消える・無敵）、ボスは攻撃しない ---
	SetBattleFrozen(true);

	// --- 体力のバーは、戦いが始まってから出す ---
	SetHudAlpha(0.0f);
	if (hud_ && hud_.GetComponent<AlphaGroupComponent>() == nullptr) {
		LogManager::Warning("BattleDirector：Hud に Alpha Group がありません（登場の演出の間も出たままになります）");
	}

	// --- 第二形態から（ゲームオーバーの「第二形態から」）：ボスの HP を減らし、登場の代わりに本気になる演出を流す ---
	uint32_t timeline = introTimeline_;
	if (BattleCheckpoint::ConsumePhase2Start()) {
		isPhase2Start_ = true;
		lastBossPhase_ = 1; // もう第二形態（演出の後に、もう一度流さない）
		if (HealthComponent* health = boss_.GetComponent<HealthComponent>()) {
			health->health = health->maxHealth * phase2StartHealthRate_;
		}
		if (phaseUpTimeline_ != 0) {
			timeline = phaseUpTimeline_;
		}
		LogManager::Log("BattleDirector：第二形態から始める");
	}

	// --- リトライ（ポーズ・ゲームオーバーの「最初から」「第二形態から」）：演出は見たので、短い Retry Timeline だけ流す ---
	if (BattleCheckpoint::ConsumeRetry()) {
		timeline = retryTimeline_;
	} else if (TipView* loading = loadingScreen_.GetComponent<TipView>()) {
		// --- タイトルの Game Start から来たときだけ：先にロード画面（Tips）を見せ、その後で登場の演出を流す ---
		// （リトライは、ゲームオーバーの画面で Tips を見ている）
		loading->Show();
		phase_ = BattlePhase::Loading;
		pendingTimeline_ = timeline;
		loadingElapsed_ = 0.0f;
		return;
	}
	PlayIntro(timeline);
}

// ===== 登場の演出を流す（選んでいない・読めないなら、すぐ戦う）=====
// Script の層で流す：Timeline Component を置かずに、この Script が「いつ流すか」を決める
void BattleDirector::PlayIntro(uint32_t timeline) {
	phase_ = BattlePhase::Intro;
	TimelinePlaySettings settings;
	settings.timeline = timeline;
	if (timeline == 0 || !TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings)) {
		StartFighting();
	}
}

// ===== ロード画面を見せる秒が過ぎたら、消していきながら登場の演出を流す =====
void BattleDirector::UpdateLoading() {
	loadingElapsed_ += Time::GetRealDeltaTime();
	if (loadingElapsed_ < loadingSeconds_) {
		return;
	}
	if (TipView* loading = loadingScreen_.GetComponent<TipView>()) {
		loading->Hide();
	}
	PlayIntro(pendingTimeline_);
}

// ===== 演出が終わったか見る（カメラが戻りきったら終わり。Exit の Ease の秒も Timeline の長さに入る）=====
void BattleDirector::UpdateIntro() {
	if (UpdateMovieSkip()) {
		return; // 飛ばした（次のフレームで、最後の値が書かれた後に続ける）
	}
	const TimelineStatus status = TimelineSystem::GetStatus(gameObject.handle, TimelineLayer::Script);
	if (status.state == TimelinePlayState::Playing || status.state == TimelinePlayState::Paused) {
		return;
	}
	if (FinishMovieSkip()) {
		return; // 飛ばした後の短い Retry Timeline を流している
	}
	StartFighting();
}

// ===== 戦いを始める =====
void BattleDirector::StartFighting() {
	phase_ = BattlePhase::Fighting;
	SetBattleFrozen(false);

	// --- BGM（登場の演出の間は鳴らさない）---
	if (BgmPlayer* bgm = bgm_.GetComponent<BgmPlayer>()) {
		bgm->Play(bgmFadeInSeconds_);
	}

	// --- 第二形態から始めたとき：最初の攻撃は、本気になった後と同じ ---
	if (isPhase2Start_ && !phaseUpAttack_.empty()) {
		AttackTableSystem::RequestAttack(boss_.handle, phaseUpAttack_);
	}
}

// ===== 演出の Timeline のイベント（Event トラックの対象をこの Entity〈/Battle〉にする）=====
// Place：ボスとプレイヤーを決めた位置へ動かす（暗転の間に置く。どこで本気になっても、同じ場所で演出を撮れる）
// PlaceFinish：とどめの演出用。ボスは同じ所、プレイヤーはボスの前（Finish Player Position）へ
void BattleDirector::OnTimelineEvent(const TimelineEvent& event) {
	if (event.name == kEventPlace) {
		PlaceAt(boss_, bossPlacePosition_, bossPlaceYaw_);
		PlaceAt(player_, playerPlacePosition_, playerPlaceYaw_);
		return;
	}
	if (event.name == kEventPlaceFinish) {
		PlaceAt(boss_, bossPlacePosition_, bossPlaceYaw_);
		PlaceAt(player_, finishPlayerPosition_, finishPlayerYaw_);
	}
}

// ===== 決めた位置・向きへ動かす（動いていた速さも消す）=====
void BattleDirector::PlaceAt(const GameObject& target, const Vector3& position, float yaw) {
	// --- 早期リターン ---
	if (!target) {
		return;
	}
	target.transform.translation = position;
	SetEulerAngles(target.transform, {0.0f, yaw, 0.0f});
	if (PlayerController* player = target.GetComponent<PlayerController>()) {
		player->SetFacingYaw(yaw); // プレイヤーは毎フレーム自分の向きを書くので、そちらも変える
	}
	if (CharacterControllerComponent* controller = target.GetComponent<CharacterControllerComponent>()) {
		controller->velocity = {0.0f, 0.0f, 0.0f};
	}
}

// ===== 演出の間：プレイヤーの操作（無敵も）・ボスの攻撃表を止める／戻す =====
void BattleDirector::SetBattleFrozen(bool isFrozen) {
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(!isFrozen); // 止めている間は無敵（PlayerController::IsInvincible）
	}
	AttackTableSystem::SetEnabled(boss_.handle, !isFrozen);
}


//=============================================================================
// ボスが本気になる演出（HP が減って、攻撃表のフェーズが進んだとき）
//=============================================================================
// ===== フェーズが進んだら、演出を始める =====
// 攻撃表はフェーズの移行（PhaseTransition）に入った所。すぐに止めるので、移行の秒は演出の後に進む（攻撃表の Transition Seconds は短く）
bool BattleDirector::CheckPhaseUp() {
	const AttackTableStatus status = AttackTableSystem::GetStatus(boss_.handle);
	// --- 早期リターン ---
	if (!status.isRunning || status.phase <= lastBossPhase_) {
		return false; // まだ動いていない・フェーズは同じ
	}
	lastBossPhase_ = status.phase;
	BattleCheckpoint::ReachPhase2(); // ゲームオーバーで「第二形態から」を選べるようにする
	if (phaseUpTimeline_ == 0) {
		return false; // 演出を選んでいない
	}

	// --- 止めて、HUD を消して、流す ---
	TimelinePlaySettings settings;
	settings.timeline = phaseUpTimeline_;
	if (!TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings)) {
		LogManager::Warning("BattleDirector：本気になる演出を流せません");
		return false;
	}
	phase_ = BattlePhase::PhaseUp;
	SetBattleFrozen(true);
	SetHudAlpha(0.0f);
	LogManager::Log(std::format("BattleDirector：ボスが本気になった（{}）", status.phaseName));
	return true;
}

// ===== 演出が終わったら、戦いに戻る =====
void BattleDirector::UpdatePhaseUp() {
	if (UpdateMovieSkip()) {
		return; // 飛ばした（次のフレームで、最後の値が書かれた後に続ける）
	}
	const TimelineStatus status = TimelineSystem::GetStatus(gameObject.handle, TimelineLayer::Script);
	if (status.state == TimelinePlayState::Playing || status.state == TimelinePlayState::Paused) {
		return;
	}
	if (FinishMovieSkip()) {
		return; // 飛ばした後の短い Retry Timeline を流している
	}
	phase_ = BattlePhase::Fighting;
	SetBattleFrozen(false);
	// --- 最初の攻撃を決める（移行が終わって選ぶ時に、この攻撃になる）---
	if (!phaseUpAttack_.empty()) {
		AttackTableSystem::RequestAttack(boss_.handle, phaseUpAttack_);
	}
}


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム =====
void BattleDirector::Update() {
	// --- ムービーの間でなければ、スキップの案内を消す ---
	if (!IsMoviePhase()) {
		if (SkipGuide* guide = skipGuide_.GetComponent<SkipGuide>()) {
			guide->Hide();
		}
	}

	switch (phase_) {
	case BattlePhase::Loading:
		UpdateLoading();
		break;
	case BattlePhase::Intro:
		UpdateIntro();
		break;
	case BattlePhase::Fighting:
		FadeInHud(Time::GetRealDeltaTime()); // スロー・ヒットストップでも同じ秒で出す
		fightSeconds_ += Time::GetRealDeltaTime(); // クリアタイム（ヒットストップで遅くならない。ポーズの間は Update が呼ばれないので数えない）
		if (const BattleResult result = JudgeResult(); result != BattleResult::None) {
			Finish(result);
			break;
		}
		CheckPhaseUp();
		break;
	case BattlePhase::PhaseUp:
		UpdatePhaseUp();
		break;
	case BattlePhase::Finishing:
		FadeInHud(Time::GetRealDeltaTime()); // 出しきる前に決まったときも、出しきる
		UpdateFinishing(Time::GetRealDeltaTime()); // スローの速さで秒が変わらないように、止めない時間で数える（ポーズ中は Update が呼ばれないので進まない）
		break;
	case BattlePhase::FinishPrompt:
		UpdateFinishPrompt();
		break;
	case BattlePhase::FinishMovie:
		UpdateFinishMovie();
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

	// --- クリアタイムをランキングに入れる（クリアの画面の ClearView が読む）---
	if (result == BattleResult::Clear) {
		ClearRanking::Submit(fightSeconds_);
	}
}

// ===== スロー → 待つ → 画面を出す =====
void BattleDirector::UpdateFinishing(float seconds) {
	finishElapsed_ += seconds;
	// --- スローを戻す（倒れるアニメの残りは普通の速さで見せる）---
	if (finishElapsed_ >= slowSeconds_) {
		EndSlow();
	}
	// --- ボスを倒した：とどめを出すなら、倒れきってから「とどめをさせ！」---
	const bool hasFinisher = (result_ == BattleResult::Clear) && finishTimeline_ != 0 && finishPrompt_.GetComponent<FinishPrompt>() != nullptr;
	if (hasFinisher) {
		if (finishElapsed_ >= finishPromptDelay_) {
			StartFinishPrompt();
		}
		return;
	}
	// --- 結果の画面を出す ---
	const float delay = (result_ == BattleResult::Clear) ? clearDelay_ : gameOverDelay_;
	if (finishElapsed_ < delay) {
		return;
	}
	OpenResultScreen();
}

// ===== 結果の画面を出す =====
void BattleDirector::OpenResultScreen() {
	EndSlow();         // Delay を Slow Seconds より短くしたとき
	SetHudAlpha(0.0f); // 結果の画面の後ろに、体力のバーを残さない
	GameSound::Play((result_ == BattleResult::Clear) ? clearJingle_ : gameOverJingle_, AudioBus::BGM);
	if (!UIScreen::Open(GetResultScreen())) {
		LogManager::Warning(std::format("BattleDirector：結果の画面を出せません: {}", GetResultScreen()));
	}
	phase_ = BattlePhase::Result; // 出せなくても、何度も試さない（警告が毎フレーム出ないように）
}


//=============================================================================
// とどめ（ボスを倒した後）
//=============================================================================
// ===== 「とどめをさせ！」を出す =====
// クリアタイムは Finish で決めてある（ここからは数えない）
void BattleDirector::StartFinishPrompt() {
	EndSlow();
	SetHudAlpha(0.0f); // 「とどめをさせ！」だけを見せる
	if (FinishPrompt* prompt = finishPrompt_.GetComponent<FinishPrompt>()) {
		prompt->Show();
	}
	phase_ = BattlePhase::FinishPrompt;
}

// ===== とどめのボタンを待つ =====
void BattleDirector::UpdateFinishPrompt() {
	// --- 早期リターン ---
	if (!GameInput::IsTriggered(InputActionNames::kFinish)) {
		return; // Enter・右スティック押し込み（割り当ては Parameters/Input/InputActions.json）
	}
	if (FinishPrompt* prompt = finishPrompt_.GetComponent<FinishPrompt>()) {
		prompt->Hide();
	}

	// --- 演出の間は、ボスの攻撃表を止める（倒れた顔に戻さず、Timeline の Face イベントの顔にする）---
	AttackTableSystem::SetEnabled(boss_.handle, false);

	// --- 流す（流せなければ、すぐクリアの画面）---
	TimelinePlaySettings settings;
	settings.timeline = finishTimeline_;
	if (!TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings)) {
		LogManager::Warning("BattleDirector：とどめの演出を流せません");
		OpenResultScreen();
		return;
	}
	phase_ = BattlePhase::FinishMovie;
}

// ===== とどめの演出が終わったら、クリアの画面 =====
// 最後のカメラは Exit を Hold にしておく（終わった後もそのカメラのまま、クリアの画面の後ろに映る）
void BattleDirector::UpdateFinishMovie() {
	if (UpdateMovieSkip()) {
		return; // 飛ばした（次のフレームで、最後の値が書かれた後にクリアの画面）
	}
	const TimelineStatus status = TimelineSystem::GetStatus(gameObject.handle, TimelineLayer::Script);
	if (status.state == TimelinePlayState::Playing || status.state == TimelinePlayState::Paused) {
		return;
	}
	OpenResultScreen();
}


//=============================================================================
// ムービーのスキップ（登場・本気になる・とどめ）
//=============================================================================
// ===== ムービーを流している段階か =====
bool BattleDirector::IsMoviePhase() const {
	return phase_ == BattlePhase::Intro || phase_ == BattlePhase::PhaseUp || phase_ == BattlePhase::FinishMovie;
}

// ===== ボタンを押したら案内を出し、2つを同時に押したら飛ばす（飛ばしたら true）=====
// 飛ばし方：同じ Timeline を Jump To End で流し直す（最後の値＝カメラ・帯・ポストエフェクトの終わりの形をすぐ書く。イベントは呼ばれない）
// 呼ばれなかったイベントの分は FinishMovieSkip で補う
bool BattleDirector::UpdateMovieSkip() {
	// --- 早期リターン ---
	if (isMovieSkipped_) {
		return false; // もう飛ばした（Jump To End の終わりを待っている）
	}
	const TimelineStatus status = TimelineSystem::GetStatus(gameObject.handle, TimelineLayer::Script);
	if (!status.IsPlaying() || status.timeline == retryTimeline_) {
		return false; // 流していない・飛ばした後の短い Timeline
	}

	// --- 何か押したら案内を出す（ふだんは出さない）---
	SkipGuide* guide = skipGuide_.GetComponent<SkipGuide>();
	if (guide != nullptr && IsAnyButtonTriggered()) {
		guide->Show();
	}

	// --- 2つを同時に押した：片方を押さえたまま、もう片方を押した瞬間（どちらが先でもよい）---
	const bool isBothPressed = GameInput::IsPressed(InputActionNames::kSkipA) && GameInput::IsPressed(InputActionNames::kSkipB);
	const bool isEitherTriggered = GameInput::IsTriggered(InputActionNames::kSkipA) || GameInput::IsTriggered(InputActionNames::kSkipB);
	if (!isBothPressed || !isEitherTriggered) {
		return false;
	}

	// --- 飛ばす ---
	TimelinePlaySettings settings;
	settings.timeline = status.timeline;
	settings.jumpToEnd = true;
	if (!TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings)) {
		return false;
	}
	isMovieSkipped_ = true;
	GameSound::Play(skipSound_);
	if (guide != nullptr) {
		guide->Hide();
	}
	LogManager::Log("BattleDirector：ムービーを飛ばした");
	return true;
}

// ===== 飛ばした後：呼ばれなかったイベントの分を補う（補う Timeline を流したら true）=====
// 本気になる演出：Place（ボスとプレイヤーを決めた位置へ）。登場・本気になる演出：ボスを起こす（Retry Timeline で待機のアニメと普通の顔）
bool BattleDirector::FinishMovieSkip() {
	// --- 早期リターン ---
	if (!isMovieSkipped_) {
		return false;
	}
	isMovieSkipped_ = false;
	if (phase_ == BattlePhase::PhaseUp) {
		PlaceAt(boss_, bossPlacePosition_, bossPlaceYaw_);
		PlaceAt(player_, playerPlacePosition_, playerPlaceYaw_);
	}
	TimelinePlaySettings settings;
	settings.timeline = retryTimeline_;
	return retryTimeline_ != 0 && TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings);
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
	ui.AssetField("Retry Timeline###retryTimeline", retryTimeline_, AssetType::Timeline, Tip("リトライ（最初から・第二形態から）のときに、登場・本気になる演出の代わりに流す短い .timeline（ボスを起こしておくなど）。選ばなければ、すぐ戦う"));
	ui.Separator("Phase Up");
	ui.AssetField("Phase Up Timeline###phaseUpTimeline", phaseUpTimeline_, AssetType::Timeline, Tip("ボスが本気になる演出（.timeline）。攻撃表のフェーズが進んだら、操作と攻撃を止め HUD を消して流す。選ばなければ流さない"));
	ui.Field("Phase Up Attack###phaseUpAttack", phaseUpAttack_, Tip("演出の後、ボスが最初にする攻撃（攻撃表の攻撃の名前。Weight 0 にしておくと、ほかの時には選ばれない）。空ならいつも通り選ぶ"));
	ui.Field("Phase 2 Start Health Rate###phase2StartHealthRate", phase2StartHealthRate_, Range(0.0f, 1.0f).Tip("「第二形態から」で始めたときのボスの HP の割合（攻撃表の Phase 2 の Health Threshold 以下にする）"));
	ui.Field("Boss Place Position###bossPlacePosition", bossPlacePosition_, Tip("演出の Place イベントで、ボスを置く位置（ワールド。Phase Camera から見える所）"));
	ui.Field("Boss Place Yaw###bossPlaceYaw", bossPlaceYaw_, Tip("その時のボスの向き（Y の回転、度。-90 で -X を向く）"));
	ui.Field("Player Place Position###playerPlacePosition", playerPlacePosition_, Tip("演出の Place イベントで、プレイヤーを置く位置（ワールド。カメラに映らない所）"));
	ui.Field("Player Place Yaw###playerPlaceYaw", playerPlaceYaw_, Tip("その時のプレイヤーの向き（Y の回転、度）"));
	ui.Separator("Finish");
	ui.Field("Slow Time Scale###slowTimeScale", slowTimeScale_, Range(0.0f, 1.0f).Tip("勝ち負けが決まった瞬間のスローの速さ（1 で普通）"));
	ui.Field("Slow Seconds###slowSeconds", slowSeconds_, AtLeast(0.0f).Tip("スローにしておく秒（止めない時間）。過ぎたら普通の速さに戻して、倒れるアニメの残りを見せる"));
	ui.Field("Clear Delay###clearDelay", clearDelay_, AtLeast(0.0f).Tip("ボスを倒してから、クリアの画面を出すまでの秒（止めない時間。Slow Seconds も入る）。ボスの Down は 2 秒"));
	ui.Field("Game Over Delay###gameOverDelay", gameOverDelay_, AtLeast(0.0f).Tip("プレイヤーが倒れてから、ゲームオーバーの画面を出すまでの秒（止めない時間。Slow Seconds も入る）。プレイヤーの Down は 1.33 秒"));
	ui.Field("Skip Guide###skipGuide", skipGuide_, Tip("ムービー（登場・本気になる・とどめ）のスキップの案内（SkipGuide を付けた Entity）。ムービーの間にボタンを押すと出る。SkipA と SkipB を同時に押すと飛ばす（指していなくても飛ばせる）"));
	ui.Field("Loading Screen###loadingScreen", loadingScreen_, Tip("ゲームの始め（タイトルの Game Start から来たとき）に、登場の演出の前に見せるロード画面（TipView を付けた Entity。真ん中に Tips・右下にロード中。Show On Start と Show Seconds は外す・0）。リトライのときは出さない。指していなければ出さない"));
	ui.Field("Loading Seconds###loadingSeconds", loadingSeconds_, AtLeast(0.0f).Tip("ロード画面を見せておく秒（止めない時間）。過ぎたら消していきながら、登場の演出を流す"));
	ui.Separator("Finisher");
	ui.Field("Finish Prompt###finishPrompt", finishPrompt_, Tip("「とどめをさせ！」の表示（FinishPrompt を付けた Entity）。指していなければ、とどめは出さずに Clear Delay の後クリアの画面"));
	ui.Field("Finish Prompt Delay###finishPromptDelay", finishPromptDelay_, AtLeast(0.0f).Tip("ボスを倒してから「とどめをさせ！」を出すまでの秒（止めない時間。Slow Seconds も入る）。ボスが倒れきってから出す"));
	ui.AssetField("Finish Timeline###finishTimeline", finishTimeline_, AssetType::Timeline, Tip("とどめのボタン（Finish）を押したら、この Entity の上で流す .timeline。終わったらクリアの画面。最後のカメラの Exit を Hold にすると、クリアの画面の後ろもそのカメラ"));
	ui.Field("Finish Player Position###finishPlayerPosition", finishPlayerPosition_, Tip("とどめの演出の PlaceFinish イベントで、プレイヤーを置く位置（ワールド。ボスは Boss Place Position）"));
	ui.Field("Finish Player Yaw###finishPlayerYaw", finishPlayerYaw_, Tip("その時のプレイヤーの向き（Y の回転、度。90 で ＋X）"));
	ui.Separator("Screens");
	ui.Field("Clear Screen###clearScreen", clearScreen_, Tip("クリアの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）"));
	ui.Field("Game Over Screen###gameOverScreen", gameOverScreen_, Tip("ゲームオーバーの画面の名前"));
	ui.Separator("Sounds");
	ui.Field("Bgm###bgm", bgm_, Tip("ボス戦の BGM（BgmPlayer を付けた Entity。Play On Start を外しておく）。登場の演出の間は鳴らさず、戦いの始めに上げる"));
	ui.Field("Bgm Fade In Seconds###bgmFadeInSeconds", bgmFadeInSeconds_, AtLeast(0.0f).Tip("戦いの始めに BGM を上げきるまでの秒"));
	ui.Field("Bgm Fade Out Seconds###bgmFadeOutSeconds", bgmFadeOutSeconds_, AtLeast(0.0f).Tip("勝ち負けが決まってから BGM を消しきるまでの秒"));
	GameSound::CueField(ui, "Clear Jingle", "clearJingle", clearJingle_, "クリアの画面を出す時に鳴らす曲（BGM の音量が掛かる）");
	GameSound::CueField(ui, "Game Over Jingle", "gameOverJingle", gameOverJingle_, "ゲームオーバーの画面を出す時に鳴らす曲（BGM の音量が掛かる）");
	GameSound::CueField(ui, "Skip Sound", "skipSound", skipSound_, "ムービーを飛ばした時の音");
}
