#include "HomingArc.h"

#include <algorithm>

#include "Projectile.h"

namespace {
constexpr float kMinLineLength = 0.001f;          // 始まりと終わりがこれより近いと、線の向きが決まらない（まっすぐ扱い）
constexpr float kArriveControlRate = 1.0f / 3.0f; // 2つ目の制御点を、終わりから まっすぐの線の長さ × これ だけ戻す（1/3 で、まっすぐの線と同じ入り方）
constexpr int kStepCount = 4;                     // 1フレームの進みを何回に分けて測るか
constexpr float kMinCurveSpeed = 0.001f;          // 弧の傾きがこれより小さい所で、進みが大きくなりすぎないように

// ===== 弧の4つの点 =====
struct ArcPoints {
	Vector3 p0; // 始まり
	Vector3 c1; // 1つ目の制御点
	Vector3 c2; // 2つ目の制御点
	Vector3 p1; // 終わり
};

// ===== 今の弧の4つの点を作る（終わりが動くので毎フレーム作り直す）=====
ArcPoints MakeArcPoints(const HomingArc& arc) {
	ArcPoints points{arc.start, arc.launchControl, arc.targetPoint, arc.targetPoint};
	const Vector3 line = arc.targetPoint - arc.start;
	const float length = Length(line);
	if (length < kMinLineLength) {
		return points; // ほぼ同じ所：2つ目の制御点は終わりのまま
	}
	// --- 着く向き ---
	Vector3 arrive = line / length;
	arrive.y = (std::min)(arrive.y, 0.0f);
	if (LengthSq(arrive) < kMinLineLength) {
		return points; // 真上へ向かう線：2つ目の制御点は終わりのまま
	}
	points.c2 = arc.targetPoint - Normalize(arrive) * (length * kArriveControlRate);
	return points;
}

// ===== 弧の上の位置 =====
Vector3 CalcArcPoint(const ArcPoints& points, float t) {
	const float u = 1.0f - t;
	return points.p0 * (u * u * u) + points.c1 * (3.0f * u * u * t) + points.c2 * (3.0f * u * t * t) + points.p1 * (t * t * t);
}

// ===== 弧の傾き =====
Vector3 CalcArcTangent(const ArcPoints& points, float t) {
	const float u = 1.0f - t;
	return (points.c1 - points.p0) * (3.0f * u * u) + (points.c2 - points.c1) * (6.0f * u * t) + (points.p1 - points.c2) * (3.0f * t * t);
}
} // namespace


//=============================================================================
// 見せ方（撃つ側が作るので、Inspector では様子を見るだけ）
//=============================================================================
COMPONENT(HomingArc, "Combat") {
	ui.Field("Target###target", value.target, Tip("追う相手"));
	ui.Field("Launch Control###launchControl", value.launchControl, Tip("1つ目の制御点"));
	ui.Field("Speed###speed", value.speed, AtLeast(0.0f).Tip("弧の上を進む速さ（m/s）"));
	ui.Field("Max Flight Time###maxFlightTime", value.maxFlightTime, AtLeast(0.0f).Tip("遅くてもこの秒のうちに着く"));
}


//=============================================================================
// 毎フレーム
//=============================================================================
void HomingArcUpdate(Handle<Entity> entity, HomingArc& arc, Projectile& projectile, TransformComponent& transform, float deltaTime) {
	// --- 早期リターン ---
	if (deltaTime <= 0.0f) {
		return; // ヒットストップ・ポーズ
	}

	// --- 着いた次のフレーム ---
	if (arc.hasArrived) {
		EntityManager::Destroy(entity);
		return;
	}

	// --- 追う相手の今の位置 ---
	const Handle<Entity> target = EntityManager::Find(arc.target);
	if (const TransformComponent* targetTransform = EntityManager::Get<TransformComponent>(target)) {
		arc.targetPoint = GetWorldPosition(*targetTransform);
	}
	const ArcPoints points = MakeArcPoints(arc);

	// --- 弧の上を Speed で進む ---
	const float before = arc.progress;
	const float stepDistance = arc.speed * deltaTime / static_cast<float>(kStepCount);
	for (int i = 0; i < kStepCount && arc.progress < 1.0f; ++i) {
		const float curveSpeed = (std::max)(Length(CalcArcTangent(points, arc.progress)), kMinCurveSpeed);
		arc.progress += stepDistance / curveSpeed;
	}

	// --- 遅くても Max Flight Time のうちに着く ---
	if (arc.maxFlightTime > 0.0f) {
		arc.progress = (std::max)(arc.progress, before + deltaTime / arc.maxFlightTime);
	} else {
		arc.progress = 1.0f; // 0秒：すぐ着く
	}
	arc.progress = (std::min)(arc.progress, 1.0f);

	// --- 動かす（止める物に当たったら、そこで消える）---
	const Vector3 next = (arc.progress >= 1.0f) ? arc.targetPoint : CalcArcPoint(points, arc.progress);
	if (!MoveProjectile(entity, transform, projectile, next)) {
		return;
	}
	arc.hasArrived = (arc.progress >= 1.0f);
}
SYSTEM(HomingArcUpdate);