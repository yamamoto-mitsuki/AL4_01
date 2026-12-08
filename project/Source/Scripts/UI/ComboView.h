#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector4.h>

//=============================================================================
// コンボの UI（数・ダメージの倍率・切れるまでのゲージ）
//=============================================================================
// PlayerCombo を読んで、子の UI を出す・消す・書き換えるだけ（数える・倍率を決めるのは PlayerCombo）
// 一番上の Entity に付け、子に次の名前の UI を置く：
//   Count Text（Text。「12 HITS」）・Scale Text（Text。「DAMAGE x1.2」）・Keep Gauge（Vector Shape の Linear。切れるまでの残り）

// 前方宣言
class PlayerCombo;


/// <summary>
/// コンボの UI
/// </summary>
class ComboView : public Script {
public:
	void Start() override;
	void LateUpdate() override;
	void Fields(ComponentUI& ui) override;

private:
	void UpdateCount(const PlayerCombo& combo, float deltaTime); // 数の文字と、増えた時に弾む動き
	void UpdateScale(const PlayerCombo& combo);                  // 倍率の文字と色
	void SetVisible(bool isVisible);                             // 子の UI をまとめて出す・消す

	// ===== Inspector で変える値 =====
	GameObject player_;                              // PlayerCombo を付けたプレイヤー
	int minShowCount_ = 2;                           // コンボの数がこれ以上の時だけ出す（1 発目から出すとうるさい）
	float popScale_ = 1.35f;                         // 数が増えた瞬間の文字の大きさの倍率
	float popSeconds_ = 0.12f;                       // 弾んだ大きさから元に戻るまでの秒（止めない時間）
	Vector4 lowColor_ = {1.0f, 1.0f, 1.0f, 1.0f};    // 倍率が上がっていない時の色
	Vector4 highColor_ = {1.0f, 0.75f, 0.2f, 1.0f};  // 倍率が上限の時の色（間は段階で混ぜる）

	// ===== 実行中だけの値 =====
	GameObject countText_;          // 数の文字
	GameObject scaleText_;          // 倍率の文字
	GameObject keepGauge_;          // 切れるまでのゲージ
	Vector3 countBaseScale_ = {};   // 数の文字のふつうの大きさ（Start で Transform の Scale を覚える）
	int shownCount_ = 0;            // 前のフレームに出した数（増えたかを見る）
	float popTimer_ = 0.0f;         // 弾む動きの残りの秒
};
