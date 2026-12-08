#pragma once
#include <vector>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 画面（UI Screen）の後ろをぼかし、下の UI を薄くする
//=============================================================================
// UI Screen の一番上の Entity に、Post Effect Renderer（マテリアルは ScreenBlur）と一緒に付ける
// 出ている間：Post Effect Renderer の Weight を 0 → 1（ぼかしが広がる）、ほかの UI（HUD・照準など）を 1 → Under Alpha へ薄くする
// 消している間：逆へ戻す。戻しきったら、下の UI の透明度を出す前の値に戻す
// 下の UI は、一番上の Entity のうち、自分か子に Image・Text・Vector Shape・Polyline を持つ物（ほかの画面は除く）
// 薄くするのは、その一番上の Entity の Alpha Group（無ければ付ける）。BattleDirector の HUD の出し方とぶつからないよう、出す前の値に掛ける


/// <summary>
/// 画面の後ろのぼかしと、下の UI のフェード
/// </summary>
class ScreenBackdrop : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void OnDestroy() override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 薄くする UI =====
	struct FadeTarget {
		GameObject object;        // 一番上の Entity（Alpha Group を持つ）
		float savedAlpha = 1.0f;  // 出す前の Alpha（戻すときの値・薄くするときに掛ける値）
	};

	bool IsShowing() const;           // 自分の画面が出ているか（消している途中は false）
	void CollectTargets();            // 下の UI を集める（出し始めに1回）
	void ApplyCover(float rate);      // ぼかしと下の UI の透明度を、覆った割合 rate（0〜1）で書く
	void RestoreTargets();            // 下の UI の透明度を出す前に戻す

	// ===== Inspector で変える値 =====
	float fadeInSeconds_ = 0.25f;  // ぼかしきる・下の UI が消えきるまでの秒（止めない時間）
	float fadeOutSeconds_ = 0.15f; // 消すとき、元へ戻りきるまでの秒（UI Screen の Hide Duration に合わせる）
	float underAlpha_ = 0.0f;      // 出しきった時の下の UI の透明度（0 で見えない・1 で薄くしない）
	bool fadeOtherScreens_ = false; // 先に出ている画面（ポーズなど）も一緒に薄くする（重ねて開く設定画面で入れる）

	// ===== 実行中だけの値 =====
	std::vector<FadeTarget> targets_; // 薄くしている UI
	float cover_ = 0.0f;              // 覆った割合（0：出す前 → 1：出しきった）
	bool isRestored_ = false;         // もう元へ戻したか（2回戻さない）
};
