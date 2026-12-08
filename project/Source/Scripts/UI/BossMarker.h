#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector2.h>

//=============================================================================
// 画面の外のボスの印（ボスがカメラに映っていない間、画面の端にアイコンと向きの印を出す）
//=============================================================================
// HUD に置き、Alpha Group を付ける（出す・消すをフェードする）。子に次の物を置く：
//   アイコンの丸（名前は自由。この Entity の真ん中に置く。Script は触らない）
//   Tip（ボスの方へ突き出る向きの印。Script が毎フレーム、位置と回転を書く）
// 位置は UI のピクセル（画面の真ん中が 0、上が＋）。ボスの方向は、画面の真ん中から見た向き（ボスがカメラの後ろでも正しい向き）


/// <summary>
/// 画面の外のボスの印
/// </summary>
class BossMarker : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 道具 =====
	bool CalcBossDirection(Vector2* direction, bool* isOnScreen) const; // ボスの方向（画面の真ん中から。長さは決まっていない）と、映っているか
	Vector2 CalcEdgePosition(const Vector2& direction) const;          // その向きで、画面の端（Edge Margin だけ内側）に当たる所
	void UpdateAlpha(bool isShown, float deltaTime);                    // 出す・消すのフェード
	void PlaceTip(const Vector2& unit);                                 // 向きの印を、ボスの方へ置いて回す

	// ===== Inspector で変える値 =====
	GameObject boss_;               // 印で示すボス
	float heightOffset_ = 2.5f;     // ボスの足元から、この高さ（m）の点を見る（体の真ん中くらい）
	float visibleMargin_ = 40.0f;   // その点が画面の端からこれだけ内側（ピクセル）に入っていれば「映っている」として印を消す
	float edgeMargin_ = 70.0f;      // 印を、画面の端からこれだけ内側（ピクセル）に置く（アイコンの丸と向きの印が切れないくらい）
	float tipDistance_ = 40.0f;     // 向きの印を、丸の真ん中からボスの方へこれだけ離す（ピクセル）
	float bobAmount_ = 6.0f;        // 印全体がボスの方へ揺れる幅（ピクセル。気づきやすく）
	float bobSpeed_ = 8.0f;         // 揺れる速さ（ラジアン／秒）
	float fadeSeconds_ = 0.15f;     // 出す・消すのフェードの秒

	// ===== 実行中だけの値 =====
	GameObject tip_;        // ボスの方へ突き出る向きの印（Start で子の Tip を探す）
	float alpha_ = 0.0f;    // 今の透明度（0〜1）
	float bobTime_ = 0.0f;  // 揺れの時間
};
