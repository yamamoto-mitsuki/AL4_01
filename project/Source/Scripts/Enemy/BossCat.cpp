#include "BossCat.h"

#include <format>
#include <string>
#include <string_view>

#include <externals/magic_enum/magic_enum.hpp>

#include <HTTEngine/Combat/DamageTypes.h>
#include <HTTEngine/Components/Rendering3D/ModelRendererComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Systems/Animation/AnimationSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>

#include "Source/Scripts/Combat/Effect/EventEffect.h"

SCRIPT(BossCat, "Enemy");

namespace {
// --- アニメの名前（Boss.gltf の中の名前。Blender のアクションの名前）。攻撃・待ちのアニメは攻撃表の部品の値に書く ---
constexpr std::string_view kClipStagger = "Stagger";         // 怯み
constexpr std::string_view kClipPhaseChange = "PhaseChange"; // フェーズの移行
constexpr std::string_view kClipDown = "Down";               // 撃破

// --- 顔のマス（BossFace.png は横 4 × 縦 2。顔の UV は左上の 1 マスに貼ってあるので、マスの大きさずつずらす）---
constexpr int kFaceColumns = 4;                       // 横のマスの数
constexpr float kFaceCellWidth = 1.0f / kFaceColumns; // 1 マスの横の大きさ（UV）
constexpr float kFaceCellHeight = 1.0f / 2.0f;        // 1 マスの縦の大きさ（UV。下の段は V が大きい方）

// --- Timeline のイベントの名前（登場の演出の .timeline の Event トラックに書く）---
constexpr std::string_view kEventAnimation = "Animation";         // Value のアニメを1回流す（WakeUp・PhaseChange など）
constexpr std::string_view kEventAnimationLoop = "AnimationLoop"; // Value のアニメを繰り返す（Sleep・Idle など）
constexpr std::string_view kEventFace = "Face";                   // Value の顔にする（BossFace の名前：Sleep・Surprised・Angry など）
constexpr std::string_view kEventSound = "Sound";                 // Value の音を1回鳴らす（resources からのパス："resources/sounds/se/boss/〇〇.wav"）
constexpr std::string_view kEventEffect = "Effect";               // Value の Prefab を足元に出す（「パス」か「パス 大きさ」）
constexpr float kEventBlendTime = 0.2f;                           // イベントでアニメを変えるときの混ぜる秒
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め =====
void BossCat::Start() { SetFace(startFace_); }

// ===== 毎フレーム =====
void BossCat::Update() {
	const AttackTableStatus status = AttackTableSystem::GetStatus(gameObject.handle);
	if (!status.isRunning) {
		return; // まだ動き始めていない（攻撃表が選ばれていない・最初のフレーム）
	}
	if (!status.isEnabled) {
		return; // 攻撃表が止まっている（登場の演出の間）。顔は Timeline の Face イベントに任せる（ここで毎フレーム Normal に戻すと、演出の顔が一瞬しか出ない）
	}
	if (status.state != lastState_) {
		lastState_ = status.state;
		OnStateChanged(status.state, status.duration);
	}
	SetFace(ChooseFace(status.state));
}


//=============================================================================
// 顔の表情
//=============================================================================
// ===== 顔を変える =====
void BossCat::SetFace(BossFace face) {
	face_ = face;
	ModelRendererComponent* renderer = GetComponent<ModelRendererComponent>();
	if (renderer == nullptr) {
		return;
	}
	const int index = static_cast<int>(face);
	renderer->uvTransform.translation = {static_cast<float>(index % kFaceColumns) * kFaceCellWidth, static_cast<float>(index / kFaceColumns) * kFaceCellHeight, 0.0f};
}

// ===== 状態ごとの顔 =====
BossFace BossCat::ChooseFace(AttackTableState state) {
	switch (state) {
	case AttackTableState::Attacking:
	case AttackTableState::PhaseTransition: // 本気を出す（Phase 2 へ移る）
		return BossFace::Angry;
	case AttackTableState::Staggered:
		return BossFace::Hurt;
	case AttackTableState::Defeated:
		return BossFace::Dizzy;
	case AttackTableState::Selecting:
		return BossFace::Normal;
	}
	return BossFace::Normal;
}


//=============================================================================
// 状態が変わった瞬間
//=============================================================================
void BossCat::OnStateChanged(AttackTableState state, float duration) {
	const Handle<Entity> self = gameObject.handle;
	switch (state) {
	case AttackTableState::Staggered:
		AnimationSystem::Play(self, kClipStagger, false, AnimationSystem::CalcSpeedToFit(self, kClipStagger, duration));
		AnimationSystem::Restart(self);
		GameSound::Play(staggerSound_);
		break;
	case AttackTableState::PhaseTransition:
		AnimationSystem::Play(self, kClipPhaseChange, false, AnimationSystem::CalcSpeedToFit(self, kClipPhaseChange, duration));
		AnimationSystem::Restart(self);
		break;
	case AttackTableState::Defeated:
		AnimationSystem::Play(self, kClipDown, false, 1.0f);
		AnimationSystem::Restart(self);
		GameSound::Play(defeatSound_);
		break;
	case AttackTableState::Selecting:
	case AttackTableState::Attacking:
		break;
	}
}


//=============================================================================
// 攻撃を受けたとき
//=============================================================================
// ===== Stagger Damage Type の攻撃なら、どの判定でも怯む（ジャスト反撃の弾）=====
void BossCat::OnHitTaken(const HitInfo& hit) {
	// --- 早期リターン ---
	if (staggerDamageType_ == DamageTypes::kDefault || hit.damageType != staggerDamageType_) {
		return; // 怯む種類を選んでいない・ほかの種類の攻撃
	}
	AttackTableSystem::Stagger(gameObject.handle, staggerSeconds_); // 怯んでいる途中なら、残りの長い方になる（何発当たっても伸びすぎない）
}


//=============================================================================
// 登場の演出（Timeline のイベント）
//=============================================================================
// ===== イベントの名前で、アニメ・顔を変える =====
// いつ・どれにするかは .timeline に書く（ここは「言われた物にする」だけ）。攻撃表が動き出した後は、攻撃表の状態の方が勝つ
void BossCat::OnTimelineEvent(const TimelineEvent& event) {
	const Handle<Entity> self = gameObject.handle;
	if (event.name == kEventAnimation || event.name == kEventAnimationLoop) {
		const bool isLoop = (event.name == kEventAnimationLoop);
		if (!AnimationSystem::Play(self, event.value, isLoop, 1.0f, kEventBlendTime)) {
			LogManager::Warning(std::format("BossCat：アニメを流せません: {}", event.value));
			return;
		}
		AnimationSystem::Restart(self, kEventBlendTime); // 同じアニメでも最初から
		return;
	}
	if (event.name == kEventFace) {
		// magic_enum::enum_cast：enum の名前の文字から値にする（名前が違えば空の optional）
		if (const std::optional<BossFace> face = magic_enum::enum_cast<BossFace>(event.value)) {
			SetFace(*face);
		} else {
			LogManager::Warning(std::format("BossCat：知らない顔の名前です: {}", event.value));
		}
		return;
	}
	if (event.name == kEventSound) {
		EventEffect::PlayEventSound(event.value);
		return;
	}
	if (event.name == kEventEffect) {
		EventEffect::Spawn(event.value, GetWorldPosition(gameObject.transform)); // 足元に出す（Value は「パス」か「パス 大きさ」）
	}
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void BossCat::Fields(ComponentUI& ui) {
	ui.NameField("Stagger Damage Type###staggerDamageType", staggerDamageType_, DamageTypes::GetNameList(), Tip("この種類の攻撃を受けたら、どの判定でも怯む（Default なら怯まない）"));
	ui.Field("Stagger Seconds###staggerSeconds", staggerSeconds_, AtLeast(0.0f).Tip("怯む秒"));
	ui.Field("Start Face###startFace", startFace_, Tip("始めの顔。ボス戦は登場の演出で寝ているので Sleep（攻撃表が動き出したら、状態ごとの顔になる）"));
	GameSound::CueField(ui, "Stagger Sound", "staggerSound", staggerSound_, "怯んだ時の鳴き声");
	GameSound::CueField(ui, "Defeat Sound", "defeatSound", defeatSound_, "倒れた時の鳴き声");
}