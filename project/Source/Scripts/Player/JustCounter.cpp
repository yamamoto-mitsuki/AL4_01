#include "JustCounter.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>

#include <HTTEngine/Diagnostics/LogManager.h>

#include "PlayerAim.h"
#include "PlayerController.h"
#include "PlayerShooter.h"
#include "Source/Scripts/Combat/AimTarget.h"
#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(JustCounter, "Player");

namespace {
// ===== 判定の名前（ログ用）=====
constexpr std::array<std::string_view, kCounterJudgeCount> kJudgeNames = {"Just", "Great", "Good", "Miss"};
} // namespace


//=============================================================================
// 開始
//=============================================================================
bool JustCounter::Begin(const JustCandidate& just) {
	// --- 早期リターン ---
	if (IsActive()) {
		return false; // もう反撃の途中
	}
	if (!counterPoint_ || counterBulletPrefab_ == 0 || GetComponent<PlayerShooter>() == nullptr) {
		LogManager::Warning("JustCounter：Counter Point・Counter Bullet Prefab・PlayerShooter のどれかが無いので、反撃しません");
		return false;
	}

	// --- 狙う相手（よけた攻撃を撃った本人か、その親の AimTarget）---
	const Handle<Entity> owner = FindAimTargetOwner(just.instigator);
	target_ = EntityManager::IsAlive(owner) ? owner : just.instigator;
	if (!EntityManager::IsAlive(target_)) {
		return false; // 撃った本人がもう居ない
	}

	// --- 自動：その場で撃って終わる（スロー・反撃用のカメラ〈グレー〉・輪・頂点で止まる体は使わない）---
	if (autoCounter_) {
		UpdateCounterPoint();
		GameSound::Play(justSound_);
		LogManager::Log(std::format("ジャスト回避：{} の攻撃をよけた → 自動で反撃", GameObject{target_}.GetName()));
		Finish(autoJudge_);
		return true;
	}

	// --- 手動：始める ---
	phase_ = JustCounterPhase::Rising;
	ringElapsed_ = 0.0f;
	lastJudge_.reset(); // 前の判定の文字を消す
	UpdateCounterPoint();
	SetCameraActive(true); // 上がる間に、反撃用のカメラへ補間する
	GameSound::Play(justSound_);
	LogManager::Log(std::format("ジャスト回避：{} の攻撃をよけた → 反撃", GameObject{target_}.GetName()));
	return true;
}


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム =====
void JustCounter::Update() {
	const float realDeltaTime = Time::GetRealDeltaTime(); // スロー・ヒットストップが掛からない時間（輪は押す人の時間で進める）
	timeSinceResult_ += realDeltaTime;

	// --- 早期リターン ---
	if (!IsActive()) {
		return;
	}
	const PlayerController* controller = GetComponent<PlayerController>();
	if (controller == nullptr || controller->GetState() != PlayerState::Counter) {
		End(); // 体が反撃をやめた（付け忘れ・別の状態へ移った）
		return;
	}

	// --- 段階ごと ---
	UpdateCounterPoint();
	switch (phase_) {
	case JustCounterPhase::Rising:
		if (controller->IsCounterHolding()) {
			StartRing(); // 頂点に着いた
		}
		break;
	case JustCounterPhase::Ring:
		UpdateRing(realDeltaTime);
		break;
	case JustCounterPhase::Idle:
		break;
	}
}

// ===== 無効になった・消える：途中なら元に戻す =====
void JustCounter::OnDisable() {
	if (IsActive()) {
		End();
	}
}


//=============================================================================
// 段階ごとの処理
//=============================================================================
// ===== 頂点に着いた：スローにして輪を出す =====
void JustCounter::StartRing() {
	phase_ = JustCounterPhase::Ring;
	ringElapsed_ = 0.0f;
	savedTimeScale_ = Time::GetGameTimeScale();
	Time::SetGameTimeScale(slowTimeScale_);
}

// ===== 輪を進めて、Fire を押したか見る =====
void JustCounter::UpdateRing(float realDeltaTime) {
	ringElapsed_ += realDeltaTime;
	const float offset = ringElapsed_ - ringSeconds_; // 押す時からのずれ（マイナスが早い）

	// --- 押した：その時のずれで判定 ---
	if (GameInput::IsTriggered(InputActionNames::kFire)) { // 押した瞬間（左クリック・RT）
		Finish(Judge(offset));
		return;
	}

	// --- 押さないまま Good の終わりを過ぎた ---
	if (offset > goodWindow_) {
		Finish(CounterJudge::Miss);
	}
}

// ===== 判定が決まった：撃つ・元に戻す =====
void JustCounter::Finish(CounterJudge judge) {
	// --- スローを戻してから撃つ（弾は普通の速さで飛ぶ）---
	const Handle<Entity> target = target_;
	End();
	lastJudge_ = judge;
	timeSinceResult_ = 0.0f;
	++judgeCounts_[static_cast<size_t>(judge)];

	// --- 判定の音 ---
	GameSound::Play(judgeSounds_[static_cast<size_t>(judge)]);

	// --- 判定ごとの数・倍率で撃つ ---
	const CounterReward& reward = rewards_[static_cast<size_t>(judge)];
	if (reward.bulletCount > 0) {
		GameSound::Play(counterShotSound_);
	}
	if (PlayerShooter* shooter = GetComponent<PlayerShooter>()) {
		for (int i = 0; i < reward.bulletCount; ++i) {
			shooter->Fire(counterBulletPrefab_, counterPoint_, reward.damageScale);
		}
	}
	LogManager::Log(std::format("ジャスト反撃：{}（{} 発・×{:.1f}）→ {}", kJudgeNames[static_cast<size_t>(judge)], reward.bulletCount, reward.damageScale,
	                            GameObject{target}.GetName()));
}

// ===== 反撃を終える =====
void JustCounter::End() {
	if (phase_ == JustCounterPhase::Ring) {
		Time::SetGameTimeScale(savedTimeScale_); // スローを戻す（スローにしたのは輪の間だけ）
	}
	phase_ = JustCounterPhase::Idle;
	SetCameraActive(false);
	if (PlayerController* controller = GetComponent<PlayerController>()) {
		controller->ReleaseCounterHold(); // 止まっていれば落ちる
	}
}


//=============================================================================
// 道具
//=============================================================================
// ===== ずれから判定 =====
CounterJudge JustCounter::Judge(float offset) const {
	const float gap = std::abs(offset);
	if (gap <= justWindow_) {
		return CounterJudge::Just;
	}
	if (gap <= greatWindow_) {
		return CounterJudge::Great;
	}
	if (gap <= goodWindow_) {
		return CounterJudge::Good;
	}
	return CounterJudge::Miss; // 早すぎ
}

// ===== 輪の進み =====
float JustCounter::GetRingProgress() const { return (ringSeconds_ > 0.0f) ? ringElapsed_ / ringSeconds_ : 1.0f; }

// ===== 狙う点 =====
bool JustCounter::TryGetTargetPoint(Vector3& out) const {
	if (!IsActive() || !counterPoint_) {
		return false;
	}
	out = GetWorldPosition(counterPoint_.transform);
	return true;
}

// ===== Counter Point を相手の狙う点に置く =====
void JustCounter::UpdateCounterPoint() {
	// --- 早期リターン ---
	if (!counterPoint_ || !EntityManager::IsAlive(target_)) {
		return;
	}

	// --- 相手の狙う点（AimTarget が無ければ相手の位置）---
	Vector3 point = {0.0f, 0.0f, 0.0f};
	if (!TryGetAimPoint(target_, point)) {
		const TransformComponent* targetTransform = EntityManager::Get<TransformComponent>(target_);
		if (targetTransform == nullptr) {
			return;
		}
		point = GetWorldPosition(*targetTransform);
	}

	// --- 高さは杖の先 ＋ Max Aim Height まで（弾が当たる高さの上限と同じ。照準と同じ決まり）---
	const PlayerShooter* shooter = GetComponent<PlayerShooter>();
	const PlayerAim* aim = GetComponent<PlayerAim>();
	if (shooter != nullptr && aim != nullptr) {
		point.y = (std::min)(point.y, shooter->GetMuzzlePosition().y + aim->GetMaxAimHeight());
	}
	counterPoint_.transform.translation = point; // Counter Point は親を持たない（Translation がそのままワールドの位置）
}

// ===== 反撃用のカメラ =====
void JustCounter::SetCameraActive(bool isActive) {
	if (counterCamera_) {
		counterCamera_.SetActive(isActive); // Priority が高いので、有効な間はこちらが写る（切り替えの補間は Camera の Blend）
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void JustCounter::Fields(ComponentUI& ui) {
	// --- つなぐ物 ---
	ui.Field("Counter Camera###counterCamera", counterCamera_, Tip("反撃用のカメラ（無効にして置く。反撃の間だけ有効にする）"));
	ui.Field("Counter Point###counterPoint", counterPoint_, Tip("弾と反撃用のカメラが狙う点を書く Entity"));
	ui.AssetField("Counter Bullet Prefab###counterBulletPrefab", counterBulletPrefab_, AssetType::Prefab, Tip("反撃で撃つ弾の Prefab"));
	// --- 自動 ---
	ui.Field("Auto Counter###autoCounter", autoCounter_, Tip("ジャスト回避したら、その場で自動で撃つ（スロー・カメラ・グレー・輪なし）。外すと、頂点で止まって輪に Fire を合わせる手動の反撃"));
	ui.Field("Auto Judge###autoJudge", autoJudge_, Tip("自動で撃つときの判定（弾の数・倍率・音・文字はこの判定の物）"));
	// --- 時間（手動の反撃だけ）---
	ui.Field("Slow Time Scale###slowTimeScale", slowTimeScale_, Range(0.0f, 1.0f).Tip("輪の間のスローの速さ（1 で普通）"));
	ui.Field("Ring Seconds###ringSeconds", ringSeconds_, AtLeast(0.0f).Tip("輪が出てから押す時までの秒（止めない時間。スローの速さで変わらない）"));
	// --- 判定 ---
	ui.Field("Just Window###justWindow", justWindow_, AtLeast(0.0f).Tip("押す時からこの秒のずれまで Just"));
	ui.Field("Great Window###greatWindow", greatWindow_, AtLeast(0.0f).Tip("この秒のずれまで Great"));
	ui.Field("Good Window###goodWindow", goodWindow_, AtLeast(0.0f).Tip("この秒のずれまで Good（遅れてこの秒を過ぎたら、押さなくても Miss）"));
	// --- 判定ごとに撃つ弾 ---
	ui.Field("Just Bullets###justBullets", rewards_[0].bulletCount, AtLeast(0.0f).Tip("Just で撃つ弾の数"));
	ui.Field("Just Damage Scale###justDamageScale", rewards_[0].damageScale, AtLeast(0.0f).Tip("Just の弾のダメージの倍率"));
	ui.Field("Great Bullets###greatBullets", rewards_[1].bulletCount, AtLeast(0.0f).Tip("Great で撃つ弾の数"));
	ui.Field("Great Damage Scale###greatDamageScale", rewards_[1].damageScale, AtLeast(0.0f).Tip("Great の弾のダメージの倍率"));
	ui.Field("Good Bullets###goodBullets", rewards_[2].bulletCount, AtLeast(0.0f).Tip("Good で撃つ弾の数"));
	ui.Field("Good Damage Scale###goodDamageScale", rewards_[2].damageScale, AtLeast(0.0f).Tip("Good の弾のダメージの倍率"));
	ui.Field("Miss Bullets###missBullets", rewards_[3].bulletCount, AtLeast(0.0f).Tip("Miss で撃つ弾の数"));
	ui.Field("Miss Damage Scale###missDamageScale", rewards_[3].damageScale, AtLeast(0.0f).Tip("Miss の弾のダメージの倍率"));
	// --- 音 ---
	ui.Separator("Sounds");
	GameSound::CueField(ui, "Just Sound", "justSound", justSound_, "ジャスト回避できた時（反撃が始まった時）の音");
	GameSound::CueField(ui, "Just Judge Sound", "justJudgeSound", judgeSounds_[0], "判定が Just の時の音");
	GameSound::CueField(ui, "Great Judge Sound", "greatJudgeSound", judgeSounds_[1], "判定が Great の時の音");
	GameSound::CueField(ui, "Good Judge Sound", "goodJudgeSound", judgeSounds_[2], "判定が Good の時の音");
	GameSound::CueField(ui, "Miss Judge Sound", "missJudgeSound", judgeSounds_[3], "判定が Miss の時の音");
	GameSound::CueField(ui, "Counter Shot Sound", "counterShotSound", counterShotSound_, "反撃の弾を撃った時の音（弾が 0 発なら鳴らさない）");
}