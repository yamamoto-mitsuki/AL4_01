#include "TutorialDirector.h"

#include <algorithm>
#include <cmath>
#include <format>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

#include "Source/Scripts/Audio/BgmPlayer.h"
#include "Source/Scripts/Player/JustCounter.h"
#include "Source/Scripts/Player/PlayerController.h"
#include "Source/Scripts/UI/PauseInput.h"

SCRIPT(TutorialDirector, "Tutorial");


//=============================================================================
// 更新
//=============================================================================
// ===== 最初の練習を始める =====
void TutorialDirector::Start() { BeginStep(TutorialStep::Move); }

// ===== 毎フレーム =====
// 秒は止めない時間で数える（反撃のスローで「OK!」の長さが変わらないように。ポーズ中は Update が呼ばれないので進まない）
void TutorialDirector::Update() {
	const float seconds = Time::GetRealDeltaTime();
	if (step_ == TutorialStep::Finished) {
		UpdateFinished(seconds);
		return;
	}
	if (isStepCleared_) {
		UpdateStepClear(seconds);
		return;
	}
	UpdateLesson();
}


//=============================================================================
// 段階
//=============================================================================
// ===== 練習を始める =====
void TutorialDirector::BeginStep(TutorialStep step) {
	step_ = step;
	progress_ = 0.0f;
	isStepCleared_ = false;
	elapsed_ = 0.0f;

	// --- 数の始まり（回数はシーンの始めからの数なので、始めた時の数を引く）---
	if (const PlayerController* controller = player_.GetComponent<PlayerController>()) {
		dodgeBase_ = controller->GetDodgeCount();
	}
	counterBase_ = GetCounterSuccessCount();
	lastPlayerPosition_ = GetPlayerPosition();

	// --- ボスの攻撃表は、反撃の練習から動かす（一度動かしたら止めない：攻撃の途中で止めると、空中で固まるため）---
	if (step == TutorialStep::Counter && boss_) {
		AttackTableSystem::SetEnabled(boss_.handle, true);
	}

	// --- 全部できた ---
	if (step == TutorialStep::Finished) {
		Finish();
		return;
	}

	// --- 説明と進みを書く ---
	WriteText(messageText_, messages_[static_cast<size_t>(step)]);
	WriteProgress();
}

// ===== 練習の数を進める =====
void TutorialDirector::UpdateLesson() {
	progress_ = CountProgress();
	if (progress_ >= GetRequired(step_)) {
		isStepCleared_ = true; // できた：「OK!」を見せる
		elapsed_ = 0.0f;
		GameSound::Play(stepClearSound_);
	}
	WriteProgress();
}

// ===== 「OK!」を見せてから次の練習へ =====
void TutorialDirector::UpdateStepClear(float seconds) {
	lastPlayerPosition_ = GetPlayerPosition(); // 「OK!」の間に歩いた分は、次の練習に入れない
	elapsed_ += seconds;
	if (elapsed_ < stepClearSeconds_) {
		return;
	}
	BeginStep(static_cast<TutorialStep>(static_cast<int>(step_) + 1));
}

// ===== 少し待ってから、終わりの画面を出す =====
void TutorialDirector::UpdateFinished(float seconds) {
	if (isEndScreenOpened_) {
		return;
	}
	elapsed_ += seconds;
	if (elapsed_ < finishDelay_) {
		return;
	}
	if (!UIScreen::Open(endScreen_)) {
		LogManager::Warning(std::format("TutorialDirector：終わりの画面を出せません: {}", endScreen_));
	}
	isEndScreenOpened_ = true; // 出せなくても、何度も試さない（警告が毎フレーム出ないように）
}

// ===== 全部できた =====
void TutorialDirector::Finish() {
	WriteText(messageText_, finishedMessage_);
	WriteText(progressText_, "");

	// --- ポーズはもう開かせない（終わりの画面の上にポーズが重ならないように）---
	if (PauseInput* pause = GetComponent<PauseInput>()) {
		pause->SetAllowed(false);
	}
	// --- プレイヤーの操作を止める（照準も消える。着地などの体の動きはそのまま）---
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(false);
	}
	// --- BGM を消して、終わりの曲を鳴らす ---
	if (BgmPlayer* bgm = bgm_.GetComponent<BgmPlayer>()) {
		bgm->FadeOut(bgmFadeOutSeconds_);
	}
	GameSound::Play(finishJingle_, AudioBus::BGM);
	LogManager::Log("TutorialDirector：チュートリアル完了");
}


//=============================================================================
// 数える
//=============================================================================
// ===== 今の練習の数 =====
float TutorialDirector::CountProgress() {
	switch (step_) {
	case TutorialStep::Move:
		return progress_ + CountMoveDistance();
	case TutorialStep::Dodge:
		if (const PlayerController* controller = player_.GetComponent<PlayerController>()) {
			return static_cast<float>(controller->GetDodgeCount() - dodgeBase_);
		}
		return 0.0f;
	case TutorialStep::Shoot:
		return progress_ + static_cast<float>(CountBossHits());
	case TutorialStep::Counter:
		return static_cast<float>(GetCounterSuccessCount() - counterBase_);
	case TutorialStep::Finished:
		break;
	}
	return 0.0f;
}

// ===== 前のフレームから歩いた距離 =====
// 歩いている（Move の状態）間だけ数える。回避ジャンプで進んだ分は入れない
float TutorialDirector::CountMoveDistance() {
	const Vector3 position = GetPlayerPosition();
	const Vector3 moved = position - lastPlayerPosition_;
	lastPlayerPosition_ = position;

	const PlayerController* controller = player_.GetComponent<PlayerController>();
	if (controller == nullptr || controller->GetState() != PlayerState::Move) {
		return 0.0f;
	}
	return std::sqrt(moved.x * moved.x + moved.z * moved.z); // 横だけ（坂を上り下りした高さは入れない）
}

// ===== このフレームに、プレイヤーの攻撃がボスに当たった数 =====
// HitSystem の知らせは、1つの当たりにつき1フレームだけ出る（毎フレーム数えれば、同じ当たりを2回数えない）
int TutorialDirector::CountBossHits() {
	if (!player_ || !boss_) {
		return 0;
	}
	HitSystem::GetHitsDealt(player_.handle, hits_); // 撃った本人（弾の Instigator）がプレイヤーの物
	int count = 0;
	for (const HitInfo& hit : hits_) {
		if (hit.receiver == boss_.handle) {
			++count;
		}
	}
	return count;
}

// ===== Good 以上の反撃の回数 =====
int TutorialDirector::GetCounterSuccessCount() const {
	const JustCounter* counter = player_.GetComponent<JustCounter>();
	if (counter == nullptr) {
		return 0;
	}
	return counter->GetJudgeCount(CounterJudge::Just) + counter->GetJudgeCount(CounterJudge::Great) + counter->GetJudgeCount(CounterJudge::Good);
}

// ===== その練習で「できた」にする数 =====
float TutorialDirector::GetRequired(TutorialStep step) const {
	switch (step) {
	case TutorialStep::Move:
		return moveDistance_;
	case TutorialStep::Dodge:
		return static_cast<float>(dodgeCount_);
	case TutorialStep::Shoot:
		return static_cast<float>(shootHitCount_);
	case TutorialStep::Counter:
		return static_cast<float>(counterCount_);
	case TutorialStep::Finished:
		break;
	}
	return 0.0f;
}

// ===== プレイヤーの位置 =====
Vector3 TutorialDirector::GetPlayerPosition() const {
	const TransformComponent* transform = player_.GetComponent<TransformComponent>();
	return (transform != nullptr) ? GetWorldPosition(*transform) : Vector3{0.0f, 0.0f, 0.0f};
}


//=============================================================================
// 文字
//=============================================================================
// ===== 進みを書く =====
void TutorialDirector::WriteProgress() {
	if (isStepCleared_) {
		WriteText(progressText_, clearText_);
		return;
	}
	const float required = GetRequired(step_);
	if (step_ == TutorialStep::Move) {
		// 歩いた距離は m の整数で（届くまでは切り捨て。required より大きく見せない）
		WriteText(progressText_, std::format("{:.0f} / {:.0f} m", std::floor((std::min)(progress_, required)), required));
		return;
	}
	WriteText(progressText_, std::format("{} / {}", static_cast<int>(progress_), static_cast<int>(required)));
}

// ===== Text の文字を書く =====
void TutorialDirector::WriteText(const GameObject& target, std::string_view text) {
	if (TextComponent* component = target.GetComponent<TextComponent>()) {
		component->text = text;
	}
}


//=============================================================================
// Inspector
//=============================================================================
void TutorialDirector::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("プレイヤー（PlayerController・JustCounter から、回避と反撃の回数を読む）"));
	ui.Field("Boss###boss", boss_, Tip("ボス（撃つ的。反撃の練習から攻撃表を動かす。シーンでは Attack Table の Enabled を外しておく）"));
	ui.Field("Message Text###messageText", messageText_, Tip("説明を書く Text"));
	ui.Field("Progress Text###progressText", progressText_, Tip("進み（「3 / 5」・「OK!」）を書く Text"));
	ui.Separator("Required");
	ui.Field("Move Distance###moveDistance", moveDistance_, AtLeast(0.0f).Tip("歩く練習：この距離（m）歩いたらできた（回避ジャンプで進んだ分は入れない）"));
	ui.Field("Dodge Count###dodgeCount", dodgeCount_, AtLeast(0.0f).Tip("回避の練習：この回数跳んだらできた"));
	ui.Field("Shoot Hit Count###shootHitCount", shootHitCount_, AtLeast(0.0f).Tip("撃つ練習：ボスにこの数当てたらできた"));
	ui.Field("Counter Count###counterCount", counterCount_, AtLeast(0.0f).Tip("反撃の練習：Good 以上でこの回数反撃したらできた（Miss は数えない）"));
	ui.Separator("Messages");
	ui.Field("Move Message###moveMessage", messages_[0], Tip("歩く練習の説明"));
	ui.Field("Dodge Message###dodgeMessage", messages_[1], Tip("回避の練習の説明"));
	ui.Field("Shoot Message###shootMessage", messages_[2], Tip("撃つ練習の説明"));
	ui.Field("Counter Message###counterMessage", messages_[3], Tip("反撃の練習の説明"));
	ui.Field("Finished Message###finishedMessage", finishedMessage_, Tip("全部できたときの説明"));
	ui.Field("Clear Text###clearText", clearText_, Tip("1つできたときに、進みの所に出す文字"));
	ui.Separator("Timing");
	ui.Field("Step Clear Seconds###stepClearSeconds", stepClearSeconds_, AtLeast(0.0f).Tip("「OK!」を見せてから次の練習へ移るまでの秒（止めない時間）"));
	ui.Field("Finish Delay###finishDelay", finishDelay_, AtLeast(0.0f).Tip("全部できてから、終わりの画面を出すまでの秒（止めない時間）"));
	ui.Separator("Screens");
	ui.Field("End Screen###endScreen", endScreen_, Tip("終わりの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）"));
	ui.Separator("Sounds");
	ui.Field("Bgm###bgm", bgm_, Tip("チュートリアルの BGM（BgmPlayer を付けた Entity）。全部できたら Bgm Fade Out Seconds で消す"));
	ui.Field("Bgm Fade Out Seconds###bgmFadeOutSeconds", bgmFadeOutSeconds_, AtLeast(0.0f).Tip("全部できてから BGM を消しきるまでの秒"));
	GameSound::CueField(ui, "Step Clear Sound", "stepClearSound", stepClearSound_, "練習が1つできた（「OK!」を出した）時の音");
	GameSound::CueField(ui, "Finish Jingle", "finishJingle", finishJingle_, "全部できた時に鳴らす曲（BGM の音量が掛かる）");
}
