#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/MathUtility.h>

#include "GroundAttackPart.h"
#include "Source/Scripts/Audio/GameSound.h"
#include "Source/Scripts/Combat/Projectile.h"
#include "Source/Scripts/Combat/StraightMove.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 星の杖から、星の弾を扇形にばらまく（Runs In は撃つステップに置く）
/// <para>ステップに入ってから First Volley Time 秒後に1回目、その後 Volley Interval 秒ごとに、Volley Count 回撃つ</para>
/// <para>1回おきに扇の中の弾の向きを Volley Shift だけずらす（同じすき間に立ち続けても、次の回で当たる）</para>
/// <para>弾は床から少し上を地面と平らに飛ぶ（回避のジャンプで跳び越えられる）。弾の Hitbox で Just を有効にしておけば、ジャスト回避もできる</para>
/// </summary>
class StarShot : public GroundAttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void OnUpdate(const AttackPartContext& context) override;
	void OnEnd(const AttackPartContext& context, AttackPartEnd reason) override;
	void Fields(ComponentUI& ui) override;

private:
	void FireVolley(const AttackPartContext& context); // 1回ぶん（扇の弾全部）を撃つ
	void FireBullet(const AttackPartContext& context, const Vector3& muzzle, float yaw) const; // 1発撃つ

	// ===== 攻撃表に出す値 =====
	int volleyCount_ = 3;            // 撃つ回数
	float firstVolleyTime_ = 0.0f;   // 1回目を撃つ時刻（ステップに入ってからの秒）
	float volleyInterval_ = 0.45f;   // 撃つ間の秒
	int bulletsPerVolley_ = 7;       // 1回に撃つ弾の数（扇の中に等しい間で並べる）
	float spreadAngle_ = 100.0f;     // 扇の広さ（度。端の弾から端の弾まで）
	float volleyShift_ = 0.5f;       // 1回おきに弾の向きをずらす量（弾と弾の間の何倍か。0.5 で、前の回のすき間を埋める）
	float bulletSpeed_ = 9.0f;       // 弾の速さ（m/s）
	float bulletLifeTime_ = 4.0f;    // 弾の寿命（秒。壁に当たればその前に消える）
	float muzzleHeight_ = 0.6f;      // 弾を出す高さ（ボスの足元から。プレイヤーの当たりの高さ）
	float muzzleForward_ = 2.5f;     // 弾を出す所（ボスの前へこれだけ）
	float turnSmoothTime_ = 0.2f;    // 撃つ間に相手の方へ向く速さ（0 ならすぐ向く）
	uint32_t bulletPrefab_ = 0;      // 星の弾（Hitbox の Sphere・Damage Source を付けた Prefab。動き方はこの部品が付ける）
	SoundCue shotSound_;             // 1回撃つたびに鳴らす音

	// ===== 実行中だけの値 =====
	int firedCount_ = 0; // もう撃った回数
};
ATTACK_PART(StarShot, "星の弾を扇形にばらまく（Runs In は撃つステップ）。Volley Interval 秒ごとに Volley Count 回、少しずつ向きをずらして撃つ");

namespace {
constexpr float kFullCircle = 360.0f; // Spread Angle がこれ以上なら、一周に並べる
} // namespace


//=============================================================================
// 始め・毎フレーム・終わり
//=============================================================================
// ===== 始め（ステップの始め）=====
void StarShot::OnBegin(const AttackPartContext& context) {
	firedCount_ = 0;
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); // 撃つ間はその場
	if (bulletPrefab_ == 0) {
		LogManager::Warning("StarShot：Bullet Prefab が選ばれていません（撃たずに終わります）");
	}
}

// ===== 毎フレーム =====
void StarShot::OnUpdate(const AttackPartContext& context) {
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});

	// --- 相手の方へ向き続ける ---
	Vector3 direction = {0.0f, 0.0f, 0.0f};
	float distance = 0.0f;
	if (CalcToTarget(context, direction, distance)) {
		TurnToward(context, direction, turnSmoothTime_);
	}

	// --- 時刻が来た回を撃つ（フレームが重くて2回ぶん過ぎていても、取りこぼさない）---
	while (firedCount_ < volleyCount_ && context.stepTime >= firstVolleyTime_ + volleyInterval_ * static_cast<float>(firedCount_)) {
		FireVolley(context);
		++firedCount_;
	}
}

// ===== 終わり =====
void StarShot::OnEnd(const AttackPartContext& context, AttackPartEnd reason) {
	// --- 撃ちきれなかった＝ステップが短すぎる（怯んで止められたときは、言わない）---
	if (reason == AttackPartEnd::Finished && firedCount_ < volleyCount_ && bulletPrefab_ != 0) {
		LogManager::Warning("StarShot：撃ちきる前にステップが終わりました（ステップの Seconds を長くしてください）");
	}
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
	// 撃った弾は消さない（怯ませても、飛んでいる星は残る）
}


//=============================================================================
// 撃つ
//=============================================================================
// ===== 1回ぶん =====
void StarShot::FireVolley(const AttackPartContext& context) {
	GameSound::Play(shotSound_);
	if (bulletPrefab_ == 0 || bulletsPerVolley_ <= 0) {
		return;
	}

	// --- 扇の真ん中は、相手の方（居なければ今向いている方）---
	const Vector3 self = GetWorldPosition(context.self.transform);
	const float selfYaw = GetEulerAngles(context.self.transform).y;
	Vector3 direction = MathUtility::YawToDirection(selfYaw);
	float distance = 0.0f;
	CalcToTarget(context, direction, distance);
	const float centerYaw = MathUtility::DirectionToYaw(direction);

	// --- 弾を出す所：ボスの前・足元から少し上（ボスの体の中から出すと、すぐ目の前の相手に届かないので前へ）---
	Vector3 muzzle = self + direction * muzzleForward_;
	muzzle.y = self.y + muzzleHeight_;

	// --- 扇に並べる：弾と弾の間の角度。1回おきに Volley Shift ぶんずらす（ずらしたままにしないので、片側へ寄り続けない）---
	// 一周（360 度）のときは、端と端の弾が同じ向きに重なるので、数で割る（扇のときは「数 - 1」で割って、端に弾を置く）
	const bool isFullCircle = spreadAngle_ >= kFullCircle;
	const int gapCount = isFullCircle ? bulletsPerVolley_ : bulletsPerVolley_ - 1;
	const float gap = (gapCount > 0) ? spreadAngle_ / static_cast<float>(gapCount) : 0.0f;
	const float shift = (firedCount_ % 2 == 1) ? gap * volleyShift_ : 0.0f;
	const float firstYaw = (bulletsPerVolley_ > 1) ? centerYaw - spreadAngle_ * 0.5f + shift : centerYaw; // 1発だけなら真ん中へ
	for (int i = 0; i < bulletsPerVolley_; ++i) {
		FireBullet(context, muzzle, firstYaw + gap * static_cast<float>(i));
	}
}

// ===== 1発 =====
void StarShot::FireBullet(const AttackPartContext& context, const Vector3& muzzle, float yaw) const {
	const GameObject bullet = GameObject::Instantiate(bulletPrefab_, muzzle);
	if (!bullet) {
		return; // Prefab が読めない
	}

	// --- 弾に共通の部分（Hitbox の撃った本人は、部品が付いた後に Projectile が書く）---
	Projectile projectile;
	projectile.instigator = EntityManager::RefOf(context.self.handle);
	projectile.lifeTime = bulletLifeTime_;
	bullet.AddComponent(projectile);

	// --- 動き方：まっすぐ ---
	StraightMove move;
	move.velocity = MathUtility::YawToDirection(yaw) * bulletSpeed_;
	bullet.AddComponent(move);
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void StarShot::Fields(ComponentUI& ui) {
	ui.Field("Volley Count###volleyCount", volleyCount_, AtLeast(0.0f).Tip("撃つ回数"));
	ui.Field("First Volley Time###firstVolleyTime", firstVolleyTime_, AtLeast(0.0f).Tip("1回目を撃つ時刻（ステップに入ってからの秒）"));
	ui.Field("Volley Interval###volleyInterval", volleyInterval_, AtLeast(0.0f).Tip("撃つ間の秒（ステップの Seconds は First Volley Time + これ × (Volley Count - 1) より長く）"));
	ui.Field("Bullets Per Volley###bulletsPerVolley", bulletsPerVolley_, AtLeast(1.0f).Tip("1回に撃つ弾の数（扇の中に等しい間で並べる）"));
	ui.Field("Spread Angle###spreadAngle", spreadAngle_, Range(0.0f, 360.0f).Tip("扇の広さ（度。端の弾から端の弾まで）。360 なら一周に等しく並べる"));
	ui.Field("Volley Shift###volleyShift", volleyShift_, Range(0.0f, 1.0f).Tip("1回おきに弾の向きをずらす量（弾と弾の間の何倍か。0.5 で前の回のすき間を埋める）"));
	ui.Field("Bullet Speed###bulletSpeed", bulletSpeed_, AtLeast(0.0f).Tip("弾の速さ（m/s）"));
	ui.Field("Bullet Life Time###bulletLifeTime", bulletLifeTime_, AtLeast(0.0f).Tip("弾の寿命（秒。壁に当たればその前に消える）"));
	ui.Field("Muzzle Height###muzzleHeight", muzzleHeight_, Tip("弾を出す高さ（ボスの足元から。プレイヤーの当たりの高さにそろえる。回避のジャンプで越えられる高さ）"));
	ui.Field("Muzzle Forward###muzzleForward", muzzleForward_, AtLeast(0.0f).Tip("弾を出す所（ボスの前へこれだけ）"));
	ui.Field("Turn Smooth Time###turnSmoothTime", turnSmoothTime_, AtLeast(0.0f).Tip("撃つ間に相手の方へ向く速さ（秒。残りの差が約 37% になるまで。0 ならすぐ向く）"));
	ui.AssetField("Bullet Prefab###bulletPrefab", bulletPrefab_, AssetType::Prefab, Tip("星の弾（Hitbox の Sphere・Damage Source を付けた Prefab。動き方はこの部品が付ける）"));
	GameSound::CueField(ui, "Shot Sound", "shotSound", shotSound_, "1回撃つたびに鳴らす音");
}
