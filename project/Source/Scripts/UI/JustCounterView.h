#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// ジャスト反撃の UI（縮む輪・目印の輪・Just!・Push!・判定の文字）
//=============================================================================
// JustCounter の段階を読んで、子の UI を出す・消す・大きさを変えるだけ（判定や時間は JustCounter が持つ）
// 一番上の Entity に付け、子に次の名前の UI を置く：
//   Ring（Vector Shape の Ring。縮む輪）・Ring Target（Vector Shape の Ring。押す時の大きさの目印）
//   Just Text・Push Text・Result Text（Text）

// 前方宣言
class JustCounter;


/// <summary>
/// ジャスト反撃の UI
/// </summary>
class JustCounterView : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	void UpdateRing(const JustCounter* counter, bool isRing); // 輪の大きさ・出す消す
	void UpdateResult(const JustCounter* counter);           // 判定の文字

	// ===== Inspector で変える値 =====
	GameObject player_;             // JustCounter を付けたプレイヤー
	float ringStartSize_ = 360.0f;  // 輪が出た時の直径（ピクセル）
	float ringTargetSize_ = 120.0f; // 押す時の直径（ピクセル。目印の輪もこの大きさ）
	float resultSeconds_ = 0.8f;    // 判定の文字を出しておく秒（止めない時間）

	// ===== 実行中だけの値 =====
	GameObject ring_;       // 縮む輪
	GameObject ringTarget_; // 目印の輪
	GameObject justText_;   // 「Just!」（上がっている間）
	GameObject pushText_;   // 「Push!」（輪の間）
	GameObject resultText_; // 判定の文字
};