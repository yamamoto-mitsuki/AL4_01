#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector3.h>
#include <HTTEngine/Math/Vector4.h>

//=============================================================================
// 体力のバー（ボス・プレイヤーで使い回す）
//=============================================================================
// Target の Health を毎フレーム読んで、子の Vector Shape のゲージを動かすだけ（HP を減らす・倒れたか決めるのは DamageSystem・BattleDirector）
// 一番上の Entity に付け、子に次の名前の Vector Shape を置く（Gauge は Linear）：
//   Fill（今の HP。すぐ減る）・Trail（減った分を少し残してから追いかける。Fill より奥）
//   Gloss（あれば。Fill の上の光沢。Fill と同じ割合のゲージにする）
// 枠・背景・アイコン・目盛りは、名前を決めずに好きな物を置いてよい（Script は触らない）
// Fill の色は Inspector の Color を「ふつうの色」として覚え、少ない時・当たった瞬間だけ書き換える
// 当たった瞬間はバー全体（この Entity）を揺らし、少ない時は Fill を明るく・暗く点滅させる


/// <summary>
/// 体力のバー
/// </summary>
class HealthBar : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	float ReadRatio() const;                        // Target の HP の割合（Health が無ければ 1）
	void UpdateTrail(float ratio, float deltaTime); // 残す分を追いかけさせる
	void UpdateFill(float ratio, float deltaTime);  // ゲージと色
	void UpdateShake(float deltaTime);              // 当たった瞬間の揺れ

	// ===== Inspector で変える値 =====
	GameObject target_;                             // HP を見る物（Health の付いた Entity。ボスかプレイヤー）
	float trailDelay_ = 0.5f;                       // 減ってから、残した分が追いかけ始めるまでの秒
	float trailSpeed_ = 0.6f;                       // 残した分が追いかける速さ（1 秒に減る割合。1 で満タンから空まで 1 秒）
	float flashSeconds_ = 0.15f;                    // 当たった瞬間に Fill を光らせる秒
	Vector4 flashColor_ = {1.0f, 1.0f, 1.0f, 1.0f}; // 光らせる色
	float lowRatio_ = 0.3f;                         // この割合以下で「少ない」（Fill を Low Color にする）
	Vector4 lowColor_ = {1.0f, 0.3f, 0.25f, 1.0f};  // 少ない時の Fill の色
	float lowPulseSpeed_ = 8.0f;                    // 少ない時に Fill が点滅する速さ（ラジアン／秒。0 で点滅しない）
	float lowPulseAmount_ = 0.35f;                  // 点滅で白に寄せる割合（0〜1）
	float shakePixels_ = 6.0f;                      // 当たった瞬間にバーが揺れる幅（ピクセル）
	float shakeSeconds_ = 0.25f;                    // 揺れが収まるまでの秒

	// ===== 実行中だけの値 =====
	GameObject fill_;          // 今の HP のゲージ
	GameObject trail_;         // 残す分のゲージ
	GameObject gloss_;         // Fill の上の光沢（無くてもよい）
	Vector3 basePosition_ = {}; // 揺らす前の位置（Start で覚える）
	float shakeTimer_ = 0.0f;  // 揺れの残りの秒
	float pulseTime_ = 0.0f;   // 点滅の時間
	Vector4 normalColor_ = {}; // Fill のふつうの色（Start で Fill の Color を覚える）
	float shownRatio_ = 1.0f;  // 前のフレームに出した割合（減ったかを見る）
	float trailRatio_ = 1.0f;  // 残す分の割合
	float trailWait_ = 0.0f;   // 追いかけ始めるまでの残りの秒
	float flashTimer_ = 0.0f;  // 光らせる残りの秒
};
