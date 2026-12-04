#pragma once
#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 弾の動き方
//=============================================================================

// ===== 追う相手へ、膨らみながらホーミングする =====
struct HomingArc {
	EntityRef target;                           // 追う相手
	Vector3 start = {0.0f, 0.0f, 0.0f};         // 弾の開始位置
	Vector3 launchControl = {0.0f, 0.0f, 0.0f}; // 1つ目の制御点
	Vector3 targetPoint = {0.0f, 0.0f, 0.0f};   // 着くところ
	float speed = 20.0f;                        // 弧の上を進む速さ
	float maxFlightTime = 1.5f;                 // 遅くてもこの秒のうちに着く
	float progress = 0.0f;                      // 弧のどこまで進んだか
	bool hasArrived = false;                    // 着いたか
};