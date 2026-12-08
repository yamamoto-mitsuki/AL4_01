#pragma once
#include <cstdint>
#include <random>

#include <HTTEngine/ECS/Script.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// プレイヤーの射撃
//=============================================================================


/// <summary>
/// プレイヤーの射撃
/// </summary>
class PlayerShooter : public Script {
public:
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== 他のScriptから呼ぶ =====
	// prefab の弾を1発、target へ撃つ（普通の弾は Bullet Prefab。ジャスト反撃は JustCounter が専用の弾を渡す）
	void Fire(uint32_t prefab, GameObject target, float damageScale = 1.0f);

	// ===== ゲッター =====
	Vector3 GetMuzzlePosition() const;

private:
	static bool IsFirePressed();                      // 撃つボタンを押しているか
	Vector3 NextLaunchDirection(const Vector3& line); // 次の弾の出る向き

	// ===== Inspectorで変える値 =====
	uint32_t bulletPrefab_ = 0;                 // 撃つ弾のPrefab
	float fireInterval_ = 0.15f;                // 撃つ間隔
	Vector3 muzzleOffset_ = {0.3f, 0.8f, 0.4f}; // 杖の先
	float bulletSpeed_ = 24.0f;                 // 弾が弧の上を進む速さ
	float maxFlightTime_ = 1.2f;                // 遅くてもこの秒のうちに着く
	float minSpreadAngle_ = 40.0f;              // 出る向きが、相手への線から開く角度の下限
	float maxSpreadAngle_ = 150.0f;             // 出る向きが、相手への線から開く角度の上限
	float spreadJitter_ = 8.0f;                 // 出る向きの揺らぎ（度）
	float bulgeRate_ = 0.6f;                    // 膨らみ（杖から1つ目の制御点の位置）
	float minBulge_ = 3.0f;                     // 膨らみの下限
	float maxBulge_ = 10.0f;                    // 膨らみの上限
	float bulletLifeTime_ = 3.0f;               // 寿命
	SoundCue fireSound_;                        // 普通の弾を撃った時の音

	// ===== 実行中だけの値 =====
	float fireTimer_ = 0.0f; // 次に撃てるまでの残り時間
	float sequenceRoll_ = 0.5f; // 偏りの少ない数の列の値
	float sequenceSpread_ = 0.5f;                 // 同じ列のもう1つの値（0〜1。開く角度 Spread に使う）
	std::mt19937 random_{std::random_device{}()}; // 出る向きの揺らぎを決める乱数
};