#include "GroundAttackPart.h"

#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/Math/MathUtility.h>

namespace {
constexpr float kMinDirectionLengthSq = 0.0001f; // これより短い向き（ほぼ真上・真下に居る）は、向きが決まらないとみなす
} // namespace


//=============================================================================
// 相手・向き
//=============================================================================
// ===== 相手への向きと距離 =====
bool GroundAttackPart::CalcToTarget(const AttackPartContext& context, Vector3& direction, float& distance) {
	if (!context.target) {
		return false;
	}
	Vector3 toTarget = GetWorldPosition(context.target.transform) - GetWorldPosition(context.self.transform);
	toTarget.y = 0.0f; // 地面に平らに（相手が跳んでいても、上を向かない）
	distance = Length(toTarget);
	if (distance * distance > kMinDirectionLengthSq) {
		direction = toTarget / distance;
	}
	return true;
}

// ===== なめらかに向く =====
void GroundAttackPart::TurnToward(const AttackPartContext& context, const Vector3& direction, float smoothTime) {
	if (LengthSq(Vector3{direction.x, 0.0f, direction.z}) <= kMinDirectionLengthSq) {
		return; // 向きが決まらない
	}
	TransformComponent& transform = context.self.transform;
	const float yaw = GetEulerAngles(transform).y;
	const float targetYaw = MathUtility::DirectionToYaw(direction);
	const float rate = MathUtility::CalcSmoothRate(context.deltaTime, smoothTime);
	SetEulerAngles(transform, {0.0f, yaw + MathUtility::DeltaAngle(yaw, targetYaw) * rate, 0.0f});
}


//=============================================================================
// 動き
//=============================================================================
// ===== 横の速さを書く =====
void GroundAttackPart::SetHorizontalVelocity(const AttackPartContext& context, const Vector3& velocity) {
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		controller->velocity.x = velocity.x;
		controller->velocity.z = velocity.z;
	}
}