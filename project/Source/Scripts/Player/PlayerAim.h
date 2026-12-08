#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// プレイヤーの照準
//=============================================================================

/// <summary>
/// プレイヤーの照準
/// </summary>
class PlayerAim : public Script {
public:
	void OnEnable() override;
	void OnDisable() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター =====
	Vector2 GetScreenPosition() const { return screenPosition_; } // 照準の画面の位置
	GameObject GetAimPointObject() const { return aimPoint_; }    // 照準のワールドの点を書く Entity
	Handle<Entity> GetAimTarget() const { return aimTarget_; }    // 照準が高さを合わせている相手
	float GetMaxAimHeight() const { return maxAimHeight_; }       // 杖の先から、高さを合わせる上限（弾が当たる高さの上限にも使う）

	// ===== CursorCat から呼ぶ =====
	void SetMoveScale(float scale) { moveScale_ = scale; } // 照準の動きの倍率（猫がしがみついている間だけ 1 より小さい。離れたら 1 に戻す）

private:
	void UpdateScreenPosition();       // マウス・右スティックで、照準の画面の位置を動かす
	void UpdateAimPoint();             // 照準の画面の位置から、ワールドの点を出す
	Vector3 GetMuzzlePosition() const; // 杖の先（PlayerShooter が無ければ自分の位置）

	// ===== Inspectorで変える値 =====
	GameObject aimPoint_; // 照準のワールドの点を書く Entity
	float maxAimHeight_ = 1.0f; // 高さを合わせる上限

	// ===== 実行中だけの値 =====
	Vector2 screenPosition_ = {0.0f, 0.0f}; // 標準の画面の位置
	Handle<Entity> aimTarget_;              // 標準が高さを合わせている相手
	float moveScale_ = 1.0f;                // 照準の動きの倍率（CursorCat が書く）
};