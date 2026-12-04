#include <format>
#include <string>

#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/MathUtility.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "GroundAttackPart.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 飛びかかり（Runs In は Whole Attack に置く）
/// <para>着地点の当たりを攻撃の始めに作り、終わりに消す。Leap Step のステップの間、相手の所へ弧を描いて跳ぶ</para>
/// <para>着地点の当たりは、跳んだ後のステップの種類（Stage）に合わせる：跳んでいる間は予告、Active で当たる、Recovery で閉じる</para>
/// <para>かがむ・向く・アニメは、ほかの部品（FaceTarget・PlayAnimation）をステップに置く</para>
/// </summary>
class Pounce : public GroundAttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void OnStep(const AttackPartContext& context) override;
	void OnUpdate(const AttackPartContext& context) override;
	void OnEnd(const AttackPartContext& context, AttackPartEnd reason) override;
	void Fields(ComponentUI& ui) override;

private:
	bool IsLeapStep(const AttackPartContext& context) const; // 今が跳ぶステップか
	void StartLeap(const AttackPartContext& context);        // 跳ぶ
	void UpdateLeap(const AttackPartContext& context);       // 空中
	void RestoreGravity(const AttackPartContext& context);   // 切った重力を戻す
	Vector3 CalcLeapPosition(float elapsed) const;           // 跳んでからelapsed秒の位置

	// ===== 攻撃表に出す値 =====
	std::string leapStep_ = "Leap"; // 跳ぶステップの名前（このステップの Seconds が空中にいる秒になる）
	float leapHeight_ = 3.0f;       // 跳ぶ一番高い所
	float maxLeapDistance_ = 14.0f; // 届く距離
	uint32_t impactPrefab_ = 0;     // 着地点に置く当たり（Hitbox の Circle・Damage Source・Hitbox Telegraph を付けた Prefab）

	// ===== 実行中だけの値 =====
	GameObject impact_;                      // 着地点の当たり（OnBegin で Prefab から作り、OnEnd で消す）
	bool hasLeapt_ = false;                  // もう跳んだか
	bool isGravityOff_ = false;              // 重力を切っているか（戻し忘れないように覚える）
	bool savedUseGravity_ = true;            // 切る前の Use Gravity
	Vector3 leapStart_ = {0.0f, 0.0f, 0.0f}; // 跳んだ所（ワールド）
	Vector3 leapEnd_ = {0.0f, 0.0f, 0.0f};   // 着地点（ワールド。高さは跳んだ床と同じ）
	float leapDuration_ = 0.0f;              // 空中の秒（跳ぶステップの Seconds）
	float leapElapsed_ = 0.0f;               // 跳んでからの秒
};
ATTACK_PART(Pounce, "飛びかかり（Whole Attack に置く）。Leap Step のステップの間、相手の所へ跳ぶ。着地点の当たりを作って消す");

namespace {
constexpr float kMinLeapDistance = 0.01f; // これより近ければ、その場で跳ぶ（向きは今のまま）
} // namespace


//=============================================================================
// 始め・ステップ・毎フレーム・終わり
//=============================================================================
// ===== 始め（攻撃の始め）=====
void Pounce::OnBegin(const AttackPartContext& context) {
	hasLeapt_ = false;
	isGravityOff_ = false;
	impact_ = {};
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); // 跳ぶまではその場
	if (impactPrefab_ == 0) {
		LogManager::Warning("Pounce：Impact Prefab が選ばれていません（当たりなしで、跳ぶだけ）");
		return;
	}
	impact_ = GameObject::Instantiate(impactPrefab_, GetWorldPosition(context.self.transform));
}

// ===== ステップに入った =====
void Pounce::OnStep(const AttackPartContext& context) {
	if (IsLeapStep(context)) {
		StartLeap(context);
		return;
	}
	RestoreGravity(context); // 着地した
	// --- 着地点の当たり：跳んだ後だけ、ステップの種類に合わせる（跳ぶ前の Windup で、ボスの足元に予告を出さない）---
	if (hasLeapt_ && impact_) {
		SyncHitbox(impact_, context); // Active → 当たる（新しい攻撃の回）、Recovery・None → 閉じる
	}
}

// ===== 毎フレーム =====
void Pounce::OnUpdate(const AttackPartContext& context) {
	if (IsLeapStep(context)) {
		UpdateLeap(context);
		return;
	}
	if (hasLeapt_) {
		SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); // 着地の後は動かない
	}
}

// ===== 終わり（攻撃の終わり。途中で止められたときも呼ばれる）=====
void Pounce::OnEnd(const AttackPartContext& context, AttackPartEnd reason) {
	if (!hasLeapt_ && reason == AttackPartEnd::Finished) {
		LogManager::Warning(std::format("Pounce：\"{}\" という名前のステップがありません（跳ばずに終わりました）", leapStep_));
	}
	RestoreGravity(context); // 空中で怯んだら、ここから重力で落ちる
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
	if (impact_) {
		HitSystem::Deactivate(impact_.handle);
		EntityManager::Destroy(impact_.handle); // 攻撃のたびに作るので、終わったら消す
	}
	impact_ = {};
}


//=============================================================================
// 跳ぶ・空中
//=============================================================================
// ===== 今が跳ぶステップか =====
bool Pounce::IsLeapStep(const AttackPartContext& context) const { return context.stepName == leapStep_; }

// ===== 跳ぶ =====
void Pounce::StartLeap(const AttackPartContext& context) {
	hasLeapt_ = true;

	// --- 着地点 ---
	leapStart_ = GetWorldPosition(context.self.transform);
	Vector3 direction = MathUtility::YawToDirection(GetEulerAngles(context.self.transform).y); // 相手が居ない・真上に居るときは前へ
	float distance = 0.0f;
	CalcToTarget(context, direction, distance);
	distance = (std::min)(distance, maxLeapDistance_);
	leapEnd_ = leapStart_ + direction * distance;

	// --- 空中の秒：跳ぶステップの長さ（ステップに入った次のフレームから、時間が来るフレームまで）---
	leapDuration_ = context.stepDuration;
	leapElapsed_ = 0.0f;

	// --- 着地点の向きへぴったり向く（空中では回らない）---
	if (distance > kMinLeapDistance) {
		SetEulerAngles(context.self.transform, {0.0f, MathUtility::DirectionToYaw(direction), 0.0f});
	}

	// --- 予告：着地点の当たりを動かして、空中の間 Warning（Just Lead Time 秒前から、ジャスト判定の範囲が有効）---
	if (impact_) {
		impact_.transform.translation = leapEnd_; // 一番上の Entity なので、translation がそのままワールドの位置
		if (HitboxComponent* hitbox = impact_.GetComponent<HitboxComponent>()) {
			hitbox->instigator = EntityManager::RefOf(context.self.handle); // 撃った本人＝この敵（敵とその子には当たらない・知らせが敵に届く）
		}
		HitSystem::Warn(impact_.handle, leapDuration_);
	}

	// --- 重力を切る（縦もこの部品が書く）---
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		savedUseGravity_ = controller->useGravity;
		controller->useGravity = false;
		isGravityOff_ = true;
	}
}

// ===== 空中 =====
void Pounce::UpdateLeap(const AttackPartContext& context) {
	CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>();
	if (controller == nullptr || context.deltaTime <= 0.0f) {
		return;
	}
	const float next = (std::min)(leapElapsed_ + context.deltaTime, leapDuration_);
	controller->velocity = (CalcLeapPosition(next) - CalcLeapPosition(leapElapsed_)) / context.deltaTime;
	leapElapsed_ = next;
}

// ===== 跳んでから elapsed 秒の位置 =====
Vector3 Pounce::CalcLeapPosition(float elapsed) const {
	const float s = (leapDuration_ > 0.0f) ? (std::min)(elapsed / leapDuration_, 1.0f) : 1.0f;
	Vector3 position = Lerp(leapStart_, leapEnd_, s);
	position.y += 4.0f * leapHeight_ * s * (1.0f - s);
	return position;
}

// ===== 切った重力を戻す =====
void Pounce::RestoreGravity(const AttackPartContext& context) {
	if (!isGravityOff_) {
		return;
	}
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		controller->useGravity = savedUseGravity_;
	}
	isGravityOff_ = false;
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void Pounce::Fields(ComponentUI& ui) {
	ui.Field("Leap Step###leapStep", leapStep_, Tip("跳ぶステップの名前（このステップの Seconds が空中にいる秒になる）"));
	ui.Field("Leap Height###leapHeight", leapHeight_, AtLeast(0.0f).Tip("跳ぶ一番高い所"));
	ui.Field("Max Leap Distance###maxLeapDistance", maxLeapDistance_, AtLeast(0.0f).Tip("届く距離"));
	ui.AssetField("Impact Prefab###impactPrefab", impactPrefab_, AssetType::Prefab, Tip("着地点に置く当たり（Hitbox の Circle・Damage Source・Hitbox Telegraph を付けた Prefab）"));
}