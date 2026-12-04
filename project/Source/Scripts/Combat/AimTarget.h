#pragma once
#include <HTTEngine/ECS/GameComponent.h>

//=============================================================================
// 照準が高さを合わせる相手の印
//=============================================================================

// ===== 標準が高さを合わせる相手 =====
struct AimTarget {
	bool enabled = true;                      // 有効か
	Vector3 pointOffset = {0.0f, 1.0f, 0.0f}; // 狙う点
};

// ===== 道具 =====
// entityか、その親のどれかに付いている有効なAimTargetの持ち主を探す
Handle<Entity> FindAimTargetOwner(Handle<Entity> entity);
// AimTargetの狙う点を出す
bool TryGetAimPoint(Handle<Entity> rntity, Vector3& out);