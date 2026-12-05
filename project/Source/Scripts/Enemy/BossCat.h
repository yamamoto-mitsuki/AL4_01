#pragma once
#include <HTTEngine/Components/Gameplay/AttackTableComponent.h>
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// ボスの猫の体。顔の表情と怯み、フェーズの移行、撃破のアニメーション
//=============================================================================

// ===== 顔の表情 =====
enum class BossFace {
	Normal,    // 0 普通（半目）
	Angry,     // 1 怒り
	Sleep,     // 2 寝る
	Surprised, // 3 驚き
	MouthOpen, // 4 口を開ける
	Hurt,      // 5 当たった
	Dizzy,     // 6 目が回る
	Happy,     // 7 うれしい
};



/// <summary>
/// ボスの猫の体
/// </summary>
class BossCat : public Script {
public:
	void Start() override;
	void Update() override;
	void OnHitTaken(const HitInfo& hit) override; // 攻撃を受けた（怯む種類なら怯む）
	void Fields(ComponentUI& ui) override;

	// 顔の表情を変える
	void SetFace(BossFace face);

private:
	void OnStateChanged(AttackTableState state, float duration); // 攻撃表の状態が変わった瞬間（怯み・移行・撃破のアニメ）
	static BossFace ChooseFace(AttackTableState state);          // 状態ごとの顔

	// ===== Inspector で変える値 =====
	int staggerDamageType_ = 0;   // この種類の攻撃を受けたら、どの判定でも怯む（Settings の Damage Types の番号。0 の Default なら怯まない）
	float staggerSeconds_ = 1.5f; // 怯む秒

	// ===== 実行中だけの値 =====
	AttackTableState lastState_ = AttackTableState::Selecting; // 前のフレームの攻撃表の状態
	BossFace face_ = BossFace::Normal;                         // 今の顔
};