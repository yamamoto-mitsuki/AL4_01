#pragma once
#include <random>

#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector2.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// 画面の猫（いつも 1 匹いて照準を追いかけ、捕まえると照準をその場で止める）
//=============================================================================
// HUD に Image と一緒に置く。戦いが始まる（プレイヤーの操作が有効になる）と、画面の外から歩いて入ってくる
// 照準へいつも同じ速さで歩き（近づいても速くならない）、Catch Radius に入ったら捕まえる。捕まると照準に乗り、Grab Seconds の間 PlayerAim を止める
// 離れたら照準から跳びのき、少し休んでからまた追いかける（画面の外へは出ない）
// 位置は UI のピクセル（画面の真ん中が 0、上が＋）。絵は横に 4 コマ（歩く 2 コマ・しがみつく・走る）で、右向きに描いてある

// ===== 猫の状態 =====
enum class CursorCatState {
	Hidden,  // 出ていない（戦いの前・勝ち負けが決まった後）
	Walk,    // 照準へ歩いている
	Grab,    // 照準にしがみついている（照準が止まる）
	Retreat, // 離れた後、照準から跳びのいている
	Rest,    // 跳びのいた後、少し休んでいる
};


/// <summary>
/// 画面の猫
/// </summary>
class CursorCat : public Script {
public:
	void OnDisable() override;
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター =====
	CursorCatState GetState() const { return state_; } // 今の状態
	bool IsWaitingForCall() const { return waitForCall_ && !isCalled_; } // 呼ばれるのを待っているか（Wait For Call で、まだ呼ばれていない）

	// ===== ボスの攻撃部品（CallCursorCat）から呼ぶ =====
	void Call() { isCalled_ = true; } // 呼ぶ：次のフレームから、戦いの間は画面の外から入ってくる

private:
	// ===== 状態ごとの処理 =====
	void Appear();                                           // 画面の外の端から歩き始める
	void UpdateWalk(float deltaTime, const Vector2& aim);    // 照準へ歩く
	void UpdateGrab(const Vector2& aim);                     // しがみつく
	void UpdateRetreat(float deltaTime, const Vector2& aim); // 跳びのく
	void UpdateRest(const Vector2& aim);                     // 休む

	// ===== 道具 =====
	void ChangeState(CursorCatState next); // 状態を変える（状態の時間を 0 に戻す）
	void Release(const Vector2& aim);      // しがみつくのをやめて跳びのく（照準を動けるように戻す）
	void Hide();                           // 出ていない状態にする（照準を動けるように戻す）
	void SetAimFrozen(bool isFrozen) const; // PlayerAim を止める・戻す（ほかの猫がしがみついている間は戻さない）
	bool IsOtherCatGrabbing() const;        // ほかの猫が照準にしがみついているか
	void FaceToward(const Vector2& aim);   // 照準の方を向く
	void ApplyLook();                      // 位置・コマ・向き・傾き・大きさを Transform と Image に書く

	// ===== Inspector で変える値 =====
	GameObject player_; // 追いかける照準を持つプレイヤー（PlayerAim を付けた Entity）
	bool waitForCall_ = false; // 呼ばれるまで出ない（ボスの攻撃 CallCursorCat で呼ぶ 2 匹目。外すと戦いが始まったら出る）
	// --- 追いかける ---
	float walkSpeed_ = 150.0f;      // 歩く速さ（ピクセル／秒）
	float catchRadius_ = 40.0f;     // 照準がこの距離（ピクセル）に入ったら捕まえる
	// --- しがみつく ---
	float grabSeconds_ = 2.0f;            // しがみつく秒（この間、照準がその場で止まる）
	Vector2 grabOffset_ = {0.0f, -12.0f}; // しがみつく位置（照準からのずれ。ピクセル。下へずらして照準の上に手が来るように）
	// --- 離れた後 ---
	float retreatSpeed_ = 600.0f;   // 跳びのく速さ（ピクセル／秒）
	float retreatSeconds_ = 0.4f;   // 跳びのく長さ（秒）
	float restSeconds_ = 1.5f;      // 跳びのいた後に休む秒（この後また追いかける）
	float screenMargin_ = 50.0f;    // 跳びのく時、画面の端からこれだけ内側で止まる（ピクセル。絵の半分くらい）
	// --- 見た目 ---
	float walkFrameSeconds_ = 0.14f; // 歩くコマを替える秒
	float grabWobbleAngle_ = 8.0f;   // しがみついている間に揺れる角度（度）
	float grabWobbleSpeed_ = 14.0f;  // 揺れる速さ（ラジアン／秒）
	// --- 音 ---
	SoundCue grabSound_;    // 捕まえた時の音
	SoundCue releaseSound_; // 離れた時の音

	// ===== 実行中だけの値 =====
	CursorCatState state_ = CursorCatState::Hidden; // 今の状態
	Vector2 position_ = {0.0f, 0.0f};        // 位置（UI のピクセル）
	Vector2 moveDirection_ = {0.0f, 0.0f};   // 跳びのく向き
	float stateTime_ = 0.0f;                 // 今の状態に入ってからの秒
	float animTime_ = 0.0f;                  // 歩く・走るコマを進める秒
	bool isFacingRight_ = true;              // 右を向いているか
	bool isPaused_ = false;                  // 照準が出ていない間（ジャスト反撃の間）は止まって消える
	Vector3 baseScale_ = {1.0f, 1.0f, 1.0f}; // Inspector で決めた大きさ
	bool isCalled_ = false;                  // ボスに呼ばれた（Wait For Call の猫だけ使う）
	std::mt19937 random_{std::random_device{}()}; // 出てくる場所を決める
};
