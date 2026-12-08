#include "PlayerShooter.h"

#include <algorithm>
#include <cmath>

#include <HTTEngine/Diagnostics/LogManager.h>

#include "PlayerAim.h"
#include "PlayerCombo.h"
#include "PlayerController.h"
#include "Source/Scripts/Audio/GameSound.h"
#include "Source/Scripts/Combat/HomingArc.h"
#include "Source/Scripts/Combat/Projectile.h"
#include "Source/Scripts/Settings/InputActionNames.h"

SCRIPT(PlayerShooter, "Player");

namespace {
constexpr float kMaxRollAngle = 180.0f;               // 出る側の範囲（度。0 で右、90 で上、180 で左。下へは出さない＝床に潜らない）
constexpr float kMaxSpreadAngle = 180.0f;             // 開く角度の範囲の上限（度。180 で真後ろ）
constexpr float kMinLineLength = 0.001f;              // 杖の先と着く所がこれより近いと、線の向きが決まらない
constexpr Vector3 kWorldUp = {0.0f, 1.0f, 0.0f};      // 線の「上」を作る基準
constexpr Vector3 kWorldRight = {1.0f, 0.0f, 0.0f};   // 線が真上・真下を向いているときの「右」
constexpr Vector3 kWorldForward = {0.0f, 0.0f, 1.0f}; // 線の向きが決まらないときの「前」

// ===== 偏りの少ない数の列 =====
constexpr float kPlasticNumber = 1.32471795724474602596f;                       // g
constexpr float kSequenceStepRoll = 1.0f / kPlasticNumber;                      // 側 Roll の値に足す量（1/g）
constexpr float kSequenceStepSpread = 1.0f / (kPlasticNumber * kPlasticNumber); // 開く角度 Spread の値に足す量（1/g^2）

// ===== 0～1の値にstepを足し、1を超えたら折り返す =====
float AdvanceSequence(float value, float step) { 
	const float next = value + step;
	return next - std::floor(next);
}
} // namespace


//=============================================================================
// 更新
//=============================================================================
void PlayerShooter::Update() { 
	const float dt = Time::GetDeltaTime();
	// --- 早期リターン ---
	if (dt <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}

	// --- 間隔 ---
	fireTimer_ = (std::max)(0.0f, fireTimer_ - dt);

	// --- 撃つか（押している・撃てる状態・間隔が空いた）---
	const PlayerController* controller = GetComponent<PlayerController>();
	const bool canShoot = (controller != nullptr) && controller->CanShoot();
	if (!IsFirePressed() || !canShoot || fireTimer_ > 0.0f) {
		return;
	}
	const PlayerAim* aim = GetComponent<PlayerAim>();
	if (aim == nullptr) {
		return; // PlayerAim を付け忘れている
	}
	Fire(bulletPrefab_, aim->GetAimPointObject());
	GameSound::Play(fireSound_); // 普通の弾だけ（ジャスト反撃の弾は JustCounter が鳴らす）
	fireTimer_ = fireInterval_;  // 押した瞬間に1発、その後は間隔ごと
}


//=============================================================================
// 撃つ
//=============================================================================
// ===== 1発撃つ =====
void PlayerShooter::Fire(uint32_t prefab, GameObject target, float damageScale) {
	// --- 早期リターン ---
	if (prefab == 0) {
		LogManager::Warning("PlayerShooter：撃つ弾の Prefab が選ばれていません");
		return;
	}
	if (!target) {
		return; // 追う相手が居ない
	}

	// --- 弾を作る ---
	const Vector3 muzzle = GetMuzzlePosition();
	const GameObject bullet = GameObject::Instantiate(prefab, muzzle);
	if (!bullet) {
		return; // Prefabが読めない
	}

	// --- 弾に共通の部分 ---
	Projectile projectile;
	projectile.instigator = EntityManager::RefOf(gameObject.handle);
	// 倍率 ＝ 呼んだ側の倍率（ジャスト反撃など） × コンボの倍率（PlayerCombo が無ければ 1）
	const PlayerCombo* combo = GetComponent<PlayerCombo>();
	projectile.damageScale = damageScale * ((combo != nullptr) ? combo->GetDamageScale() : 1.0f);
	projectile.lifeTime = bulletLifeTime_;
	if (const PlayerAim* aim = GetComponent<PlayerAim>()) {
		projectile.limitHitHeight = true;
		projectile.maxHitHeight = muzzle.y + aim->GetMaxAimHeight();
	}
	bullet.AddComponent(projectile);

	// --- 動き方 ---
	const Vector3 targetPoint = GetWorldPosition(target.transform);
	const Vector3 line = targetPoint - muzzle;
	const float lowBulge = (std::min)(minBulge_, maxBulge_);
	const float highBulge = (std::max)(minBulge_, maxBulge_);
	const float bulge = std::clamp(Length(line) * bulgeRate_, lowBulge, highBulge);

	HomingArc arc;
	arc.target = EntityManager::RefOf(target.handle);
	arc.start = muzzle;
	arc.launchControl = muzzle + NextLaunchDirection(line) * bulge;
	arc.targetPoint = targetPoint;
	arc.speed = bulletSpeed_;
	arc.maxFlightTime = maxFlightTime_;
	bullet.AddComponent(arc);
}

// ===== 次の弾の出る向き =====
Vector3 PlayerShooter::NextLaunchDirection(const Vector3& line) {
	// --- 線の前・右・上 ---
	const float length = Length(line);
	const Vector3 forward = (length > kMinLineLength) ? line / length : kWorldForward;
	Vector3 right = Cross(kWorldUp, forward);
	right = (LengthSq(right) > kMinLineLength) ? Normalize(right) : kWorldRight;
	const Vector3 up = Cross(forward, right);

	// --- 偏りの少ない数の列を1つ進めて、側と開く角度にする ---
	sequenceRoll_ = AdvanceSequence(sequenceRoll_, kSequenceStepRoll);
	sequenceSpread_ = AdvanceSequence(sequenceSpread_, kSequenceStepSpread);
	std::uniform_real_distribution<float> jitterDistribution(-spreadJitter_, spreadJitter_);
	const float lowSpread = (std::min)(minSpreadAngle_, maxSpreadAngle_);
	const float highSpread = (std::max)(minSpreadAngle_, maxSpreadAngle_);
	const float rollDegree = std::clamp(sequenceRoll_ * kMaxRollAngle + jitterDistribution(random_), 0.0f, kMaxRollAngle);
	const float spreadDegree = std::clamp(lowSpread + (highSpread - lowSpread) * sequenceSpread_ + jitterDistribution(random_), 0.0f, kMaxSpreadAngle);

	// --- 向き ---
	const float roll = rollDegree * kDegToRad;
	const float spread = spreadDegree * kDegToRad;
	const Vector3 side = right * std::cos(roll) + up * std::sin(roll);
	Vector3 direction = forward * std::cos(spread) + side * std::sin(spread);

	// --- 下は向かない ---
	direction.y = (std::max)(direction.y, 0.0f);
	return (LengthSq(direction) > kMinLineLength) ? Normalize(direction) : kWorldUp;
}

// ===== 杖の先 =====
Vector3 PlayerShooter::GetMuzzlePosition() const { return TransformPoint(muzzleOffset_, transform.worldMatrix); }

// ===== 撃つボタン =====
bool PlayerShooter::IsFirePressed() { return GameInput::IsPressed(InputActionNames::kFire); } // 押している間（左クリック・RT。RT の押す・離すのしきい値はエンジンが持つ）


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerShooter::Fields(ComponentUI& ui) {
	ui.AssetField("Bullet Prefab###bulletPrefab", bulletPrefab_, AssetType::Prefab, Tip("撃つ弾のPrefab"));
	ui.Field("Fire Interval###fireInterval", fireInterval_, AtLeast(0.0f).Tip("撃つ間隔"));
	ui.Field("Muzzle Offset###muzzleOffset", muzzleOffset_, Tip("杖の先"));
	ui.Field("Bullet Speed###bulletSpeed", bulletSpeed_, AtLeast(0.0f).Tip("弾が弧の上を進む速さ"));
	ui.Field("Max Flight Time###maxFlightTime", maxFlightTime_, AtLeast(0.0f).Tip("遅くてもこの秒のうちに着く"));
	ui.Field("Min Spread Angle###minSpreadAngle", minSpreadAngle_, Range(0.0f, kMaxSpreadAngle).Tip("出る向きが、相手への線から開く角度の下限"));
	ui.Field("Max Spread Angle###maxSpreadAngle", maxSpreadAngle_, Range(0.0f, kMaxSpreadAngle).Tip("出る向きが、相手への線から開く角度の上限"));
	ui.Field("Spread Jitter###spreadJitter", spreadJitter_, AtLeast(0.0f).Tip("出る向きの揺らぎ"));
	ui.Field("Bulge Rate###bulgeRate", bulgeRate_, AtLeast(0.0f).Tip("膨らみ ＝ 相手までの距離 × これ（膨らみは、杖の先から1つ目の制御点までの距離。弾が離れるのはその半分弱）"));
	ui.Field("Min Bulge###minBulge", minBulge_, AtLeast(0.0f).Tip("膨らみの下限"));
	ui.Field("Max Bulge###maxBulge", maxBulge_, AtLeast(0.0f).Tip("膨らみの上限"));
	ui.Field("Bullet Life Time###bulletLifeTime", bulletLifeTime_, AtLeast(0.0f).Tip("弾の寿命"));
	GameSound::CueField(ui, "Fire Sound", "fireSound", fireSound_, "普通の弾を撃った時の音（ジャスト反撃の弾は JustCounter の音）");
}