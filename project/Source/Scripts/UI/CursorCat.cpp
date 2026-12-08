#include "CursorCat.h"

#include <algorithm>
#include <cmath>

#include <HTTEngine/Components/UI/ImageComponent.h>
#include <HTTEngine/Graphics/Renderer/GameScreen.h>

#include "Source/Scripts/Player/PlayerAim.h"
#include "Source/Scripts/Player/PlayerController.h"

SCRIPT(CursorCat, "UI");

namespace {
// ===== 絵のコマ（cursor_cat.png を横に 4 つに分けた順）=====
constexpr int kFrameWalkA = 0; // 歩く 1
constexpr int kFrameWalkB = 1; // 歩く 2
constexpr int kFrameGrab = 2;  // しがみつく（正面・前足を上げる）
constexpr int kFrameRun = 3;   // 走る（飛びつく・跳びのく）

constexpr float kSpawnMargin = 70.0f;    // 画面の外のこの距離から歩いて入ってくる（ピクセル。絵の半分より大きく）
constexpr float kSpawnHeightRate = 0.7f; // 左右から入るとき、上下のどこまでから入るか（画面の半分の高さに対する割合。上の体力のバーに重ねない）
constexpr float kMinDistance = 0.001f;   // これより近いと向きが決まらない

// ===== 長さ =====
float LengthOf(const Vector2& v) { return std::sqrt(v.x * v.x + v.y * v.y); }
} // namespace


//=============================================================================
// 無効・始め
//=============================================================================
// ===== 無効になった・消える：照準を動けるように戻す =====
void CursorCat::OnDisable() { Hide(); }

// ===== 始め：大きさを覚えて、出ていない状態にする =====
void CursorCat::Start() {
	baseScale_ = transform.scale;
	Hide();
}


//=============================================================================
// 更新
//=============================================================================
void CursorCat::Update() {
	const PlayerAim* aim = player_ ? player_.GetComponent<PlayerAim>() : nullptr;
	// --- 早期リターン ---
	if (aim == nullptr) {
		return; // Player を入れ忘れている
	}

	// --- 戦いの前・勝ち負けが決まった後・倒れた：出ない（戦いが始まったら画面の外から入ってくる）---
	const PlayerController* controller = player_.GetComponent<PlayerController>();
	const bool isBattling = (controller == nullptr) || (controller->IsControlEnabled() && controller->GetState() != PlayerState::Down);
	if (!isBattling) {
		if (state_ != CursorCatState::Hidden) {
			Hide();
		}
		return;
	}
	if (state_ == CursorCatState::Hidden) {
		Appear();
	}

	const float deltaTime = Time::GetDeltaTime(); // ポーズ・ヒットストップでは止まる
	const Vector2 aimPixel = GameScreen::NdcToPixel(aim->GetScreenPosition());

	// --- 照準が出ていない間（ジャスト反撃の間）：しがみついていれば離れ、止まって消える ---
	const bool canAim = (controller == nullptr) || controller->CanAim();
	if (!canAim) {
		if (state_ == CursorCatState::Grab) {
			Release(aimPixel);
		}
		isPaused_ = true;
		ApplyLook();
		return;
	}
	isPaused_ = false;

	// --- 状態ごと ---
	stateTime_ += deltaTime;
	animTime_ += deltaTime;
	switch (state_) {
	case CursorCatState::Walk:
		UpdateWalk(deltaTime, aimPixel);
		break;
	case CursorCatState::Crouch:
		UpdateCrouch(aimPixel);
		break;
	case CursorCatState::Pounce:
		UpdatePounce(deltaTime, aimPixel);
		break;
	case CursorCatState::Grab:
		UpdateGrab(aimPixel);
		break;
	case CursorCatState::Retreat:
		UpdateRetreat(deltaTime, aimPixel);
		break;
	case CursorCatState::Rest:
		UpdateRest(aimPixel);
		break;
	case CursorCatState::Hidden:
		break;
	}
	ApplyLook();
}


//=============================================================================
// 状態ごとの処理
//=============================================================================
// ===== 画面の外の端（左・右・下のどれか）から歩き始める =====
void CursorCat::Appear() {
	const Vector2 half = GameScreen::GetHalfSize();
	std::uniform_int_distribution<int> sideDistribution(0, 2);
	std::uniform_real_distribution<float> rate(-1.0f, 1.0f);
	switch (sideDistribution(random_)) {
	case 0: // 左
		position_ = {-half.x - kSpawnMargin, rate(random_) * half.y * kSpawnHeightRate};
		break;
	case 1: // 右
		position_ = {half.x + kSpawnMargin, rate(random_) * half.y * kSpawnHeightRate};
		break;
	default: // 下
		position_ = {rate(random_) * half.x * 0.8f, -half.y - kSpawnMargin};
		break;
	}
	animTime_ = 0.0f;
	ChangeState(CursorCatState::Walk);
}

// ===== 照準へ歩く =====
void CursorCat::UpdateWalk(float deltaTime, const Vector2& aim) {
	const Vector2 toAim = {aim.x - position_.x, aim.y - position_.y};
	const float distance = LengthOf(toAim);
	FaceToward(aim);

	// --- 近づいたら身をかがめる ---
	if (distance <= pounceDistance_) {
		ChangeState(CursorCatState::Crouch);
		return;
	}

	// --- 歩く ---
	const float step = (std::min)(walkSpeed_ * deltaTime, distance);
	position_.x += toAim.x / distance * step;
	position_.y += toAim.y / distance * step;
}

// ===== 身をかがめる：終わった時の照準の方へ飛びつく =====
void CursorCat::UpdateCrouch(const Vector2& aim) {
	FaceToward(aim);
	// --- 早期リターン ---
	if (stateTime_ < crouchSeconds_) {
		return;
	}

	// --- 飛びつく ---
	const Vector2 toAim = {aim.x - position_.x, aim.y - position_.y};
	const float distance = LengthOf(toAim);
	moveDirection_ = (distance > kMinDistance) ? Vector2{toAim.x / distance, toAim.y / distance} : Vector2{isFacingRight_ ? 1.0f : -1.0f, 0.0f};
	ChangeState(CursorCatState::Pounce);
}

// ===== 飛びつく：照準に届いたら捕まえる・外れたらまた歩く =====
void CursorCat::UpdatePounce(float deltaTime, const Vector2& aim) {
	position_.x += moveDirection_.x * pounceSpeed_ * deltaTime;
	position_.y += moveDirection_.y * pounceSpeed_ * deltaTime;

	// --- 捕まえた：照準を止める ---
	const Vector2 toAim = {aim.x - position_.x, aim.y - position_.y};
	if (LengthOf(toAim) <= catchRadius_) {
		ChangeState(CursorCatState::Grab);
		SetAimFrozen(true);
		GameSound::Play(grabSound_);
		return;
	}

	// --- 外れた ---
	if (stateTime_ >= pounceSeconds_) {
		ChangeState(CursorCatState::Walk);
	}
}

// ===== しがみつく：Grab Seconds たったら離れる =====
void CursorCat::UpdateGrab(const Vector2& aim) {
	position_ = {aim.x + grabOffset_.x, aim.y + grabOffset_.y}; // 照準は止まっているので、ずっと同じ所
	if (stateTime_ >= grabSeconds_) {
		GameSound::Play(releaseSound_);
		Release(aim);
	}
}

// ===== 跳びのく：照準から離れる向きへ走る（画面の中で止まる）=====
void CursorCat::UpdateRetreat(float deltaTime, const Vector2& aim) {
	const Vector2 half = GameScreen::GetHalfSize();
	const float limitX = (std::max)(half.x - screenMargin_, 0.0f);
	const float limitY = (std::max)(half.y - screenMargin_, 0.0f);
	position_.x = std::clamp(position_.x + moveDirection_.x * retreatSpeed_ * deltaTime, -limitX, limitX);
	position_.y = std::clamp(position_.y + moveDirection_.y * retreatSpeed_ * deltaTime, -limitY, limitY);
	if (stateTime_ >= retreatSeconds_) {
		FaceToward(aim);
		ChangeState(CursorCatState::Rest);
	}
}

// ===== 休む：Rest Seconds たったらまた追いかける =====
void CursorCat::UpdateRest(const Vector2& aim) {
	FaceToward(aim);
	if (stateTime_ >= restSeconds_) {
		ChangeState(CursorCatState::Walk);
	}
}


//=============================================================================
// 道具
//=============================================================================
// ===== 状態を変える =====
void CursorCat::ChangeState(CursorCatState next) {
	state_ = next;
	stateTime_ = 0.0f;
}

// ===== しがみつくのをやめて跳びのく：照準から離れる向き（真上・真下なら横）=====
void CursorCat::Release(const Vector2& aim) {
	SetAimFrozen(false);
	std::uniform_real_distribution<float> side(-1.0f, 1.0f);
	Vector2 away = {position_.x - aim.x, position_.y - aim.y};
	away.x += (side(random_) >= 0.0f) ? 1.0f : -1.0f; // しがみついている時は照準の真下にいるので、左右どちらかへ寄せる
	const float length = LengthOf(away);
	moveDirection_ = {away.x / length, away.y / length};
	isFacingRight_ = moveDirection_.x >= 0.0f;
	ChangeState(CursorCatState::Retreat);
}

// ===== 出ていない状態にする =====
void CursorCat::Hide() {
	if (state_ == CursorCatState::Grab) {
		SetAimFrozen(false);
	}
	ChangeState(CursorCatState::Hidden);
	isPaused_ = false;
	if (ImageComponent* image = GetComponent<ImageComponent>()) {
		image->enabled = false;
	}
}

// ===== 照準を止める・戻す =====
void CursorCat::SetAimFrozen(bool isFrozen) const {
	if (PlayerAim* aim = player_ ? player_.GetComponent<PlayerAim>() : nullptr) {
		aim->SetMoveScale(isFrozen ? 0.0f : 1.0f);
	}
}

// ===== 照準の方を向く =====
void CursorCat::FaceToward(const Vector2& aim) {
	const float dx = aim.x - position_.x;
	if (std::abs(dx) > kMinDistance) {
		isFacingRight_ = dx > 0.0f;
	}
}

// ===== 見た目を書く =====
void CursorCat::ApplyLook() {
	ImageComponent* image = GetComponent<ImageComponent>();
	// --- 早期リターン ---
	if (image == nullptr) {
		return;
	}
	image->enabled = (state_ != CursorCatState::Hidden) && !isPaused_;

	// --- コマ ---
	const bool isWalkB = walkFrameSeconds_ > 0.0f && static_cast<int>(animTime_ / walkFrameSeconds_) % 2 == 1;
	float squash = 1.0f;
	float angle = 0.0f;
	switch (state_) {
	case CursorCatState::Walk:
		image->frame = isWalkB ? kFrameWalkB : kFrameWalkA;
		break;
	case CursorCatState::Crouch:
		image->frame = kFrameWalkA;
		squash = crouchSquash_;
		break;
	case CursorCatState::Pounce:
	case CursorCatState::Retreat:
		image->frame = kFrameRun;
		break;
	case CursorCatState::Grab:
		image->frame = kFrameGrab;
		angle = std::sin(stateTime_ * grabWobbleSpeed_) * grabWobbleAngle_;
		break;
	case CursorCatState::Rest:
	case CursorCatState::Hidden:
		image->frame = kFrameWalkA;
		break;
	}
	image->flipX = !isFacingRight_ && state_ != CursorCatState::Grab; // 絵は右向き（しがみつく絵は正面）

	// --- 位置・傾き・大きさ ---
	transform.translation.x = position_.x;
	transform.translation.y = position_.y;
	SetEulerAngles(transform, {0.0f, 0.0f, angle});
	transform.scale = {baseScale_.x, baseScale_.y * squash, baseScale_.z};
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void CursorCat::Fields(ComponentUI& ui) {
	ui.Field("Player###player", player_, Tip("追いかける照準を持つプレイヤー（PlayerAim を付けた Entity）"));
	// --- 追いかける ---
	ui.Field("Walk Speed###walkSpeed", walkSpeed_, AtLeast(0.0f).Tip("歩く速さ（ピクセル／秒）"));
	ui.Field("Pounce Distance###pounceDistance", pounceDistance_, AtLeast(0.0f).Tip("照準がこの距離（ピクセル）より近づいたら、身をかがめて飛びつく"));
	ui.Field("Crouch Seconds###crouchSeconds", crouchSeconds_, AtLeast(0.0f).Tip("飛びつく前に身をかがめる秒（飛びつく合図。この間に照準を逃がせる）"));
	ui.Field("Pounce Speed###pounceSpeed", pounceSpeed_, AtLeast(0.0f).Tip("飛びつく速さ（ピクセル／秒）"));
	ui.Field("Pounce Seconds###pounceSeconds", pounceSeconds_, AtLeast(0.0f).Tip("飛びつく長さ（秒。外れたらまた歩く）"));
	ui.Field("Catch Radius###catchRadius", catchRadius_, AtLeast(0.0f).Tip("照準がこの距離（ピクセル）に入ったら捕まえる"));
	// --- しがみつく ---
	ui.Field("Grab Seconds###grabSeconds", grabSeconds_, AtLeast(0.0f).Tip("しがみつく秒（この間、照準がその場で止まる）"));
	ui.Field("Grab Offset###grabOffset", grabOffset_, Tip("しがみつく位置（照準からのずれ。ピクセル）"));
	// --- 離れた後 ---
	ui.Field("Retreat Speed###retreatSpeed", retreatSpeed_, AtLeast(0.0f).Tip("跳びのく速さ（ピクセル／秒）"));
	ui.Field("Retreat Seconds###retreatSeconds", retreatSeconds_, AtLeast(0.0f).Tip("跳びのく長さ（秒）"));
	ui.Field("Rest Seconds###restSeconds", restSeconds_, AtLeast(0.0f).Tip("跳びのいた後に休む秒（この後また追いかける）"));
	ui.Field("Screen Margin###screenMargin", screenMargin_, AtLeast(0.0f).Tip("跳びのく時、画面の端からこれだけ内側で止まる（ピクセル）"));
	// --- 見た目 ---
	ui.Field("Walk Frame Seconds###walkFrameSeconds", walkFrameSeconds_, AtLeast(0.0f).Tip("歩くコマを替える秒"));
	ui.Field("Crouch Squash###crouchSquash", crouchSquash_, AtLeast(0.0f).Tip("身をかがめた時の縦の大きさの倍率"));
	ui.Field("Grab Wobble Angle###grabWobbleAngle", grabWobbleAngle_, AtLeast(0.0f).Tip("しがみついている間に揺れる角度（度）"));
	ui.Field("Grab Wobble Speed###grabWobbleSpeed", grabWobbleSpeed_, AtLeast(0.0f).Tip("揺れる速さ（ラジアン／秒）"));
	// --- 音 ---
	ui.Separator("Sounds");
	GameSound::CueField(ui, "Grab Sound", "grabSound", grabSound_, "捕まえた時の音");
	GameSound::CueField(ui, "Release Sound", "releaseSound", releaseSound_, "離れた時の音");
}
