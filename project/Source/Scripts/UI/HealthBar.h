#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector4.h>

//=============================================================================
// 体力のバー（ボス・プレイヤーで使い回す）
//=============================================================================
// Target の Health を毎フレーム読んで、子の Vector Shape のゲージを動かすだけ（HP を減らす・倒れたか決めるのは DamageSystem・BattleDirector）
// 一番上の Entity に付け、子に次の名前の Vector Shape を置く（Gauge は Linear）：
//   Fill（今の HP。すぐ減る）・Trail（減った分を少し残してから追いかける。Fill より奥）
// 枠・背景は、名前を決めずに好きな Vector Shape を置いてよい（Script は触らない）
// Fill の色は Inspector の Color を「ふつうの色」として覚え、少ない時・当たった瞬間だけ書き換える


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

	// ===== Inspector で変える値 =====
	GameObject target_;                             // HP を見る物（Health の付いた Entity。ボスかプレイヤー）
	float trailDelay_ = 0.5f;                       // 減ってから、残した分が追いかけ始めるまでの秒
	float trailSpeed_ = 0.6f;                       // 残した分が追いかける速さ（1 秒に減る割合。1 で満タンから空まで 1 秒）
	float flashSeconds_ = 0.15f;                    // 当たった瞬間に Fill を光らせる秒
	Vector4 flashColor_ = {1.0f, 1.0f, 1.0f, 1.0f}; // 光らせる色
	float lowRatio_ = 0.3f;                         // この割合以下で「少ない」（Fill を Low Color にする）
	Vector4 lowColor_ = {1.0f, 0.3f, 0.25f, 1.0f};  // 少ない時の Fill の色

	// ===== 実行中だけの値 =====
	GameObject fill_;          // 今の HP のゲージ
	GameObject trail_;         // 残す分のゲージ
	Vector4 normalColor_ = {}; // Fill のふつうの色（Start で Fill の Color を覚える）
	float shownRatio_ = 1.0f;  // 前のフレームに出した割合（減ったかを見る）
	float trailRatio_ = 1.0f;  // 残す分の割合
	float trailWait_ = 0.0f;   // 追いかけ始めるまでの残りの秒
	float flashTimer_ = 0.0f;  // 光らせる残りの秒
};
