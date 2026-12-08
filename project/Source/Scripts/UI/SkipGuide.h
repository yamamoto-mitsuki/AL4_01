#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector3.h>

//=============================================================================
// ムービーのスキップの案内（ふだんは出さず、ムービーの間にボタンを押すと出る）
//=============================================================================
// 一番上の Entity に Alpha Group と一緒に付け、子に次の名前の Entity を置く：
//   Icon A・Icon B（Image。skip_icons.png を横 4 コマ：0 Shift・1 Enter・2 LB・3 RB）
// コントローラーがつながっていれば LB・RB、無ければ Shift・Enter の絵を出す
// 押しているボタンの絵は少しへこんで明るくなる（2つを同時に押すと分かるように）
// 出す・消すは BattleDirector が呼ぶ。出した後、Show Seconds の間ボタンを押さなければ消える


/// <summary>
/// ムービーのスキップの案内
/// </summary>
class SkipGuide : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== BattleDirector から呼ぶ =====
	void Show(); // 出す（出ていれば、消えるまでの秒を戻す）
	void Hide(); // すぐ消していく（スキップした・ムービーが終わった）

private:
	// ===== 1つのボタンの絵 =====
	struct Icon {
		GameObject object;                 // 絵の Entity
		Vector3 scale = {1.0f, 1.0f, 1.0f}; // 置いた時の大きさ
	};

	void SetupIcon(Icon& icon, const char* name);                      // 子を探して大きさを覚える
	void ApplyIcon(Icon& icon, int frame, bool isPressed) const;       // コマと押した見た目を書く

	// ===== Inspector で変える値 =====
	float showSeconds_ = 3.0f;    // 最後にボタンを押してから、出しておく秒
	float fadeInSeconds_ = 0.15f; // 見えきるまでの秒
	float fadeOutSeconds_ = 0.4f; // 消えきるまでの秒
	float pressScale_ = 0.85f;    // 押している間の絵の大きさの倍率（へこむ）

	// ===== 実行中だけの値 =====
	Icon iconA_;              // 先に押さえるボタン（Shift・LB）
	Icon iconB_;              // 一緒に押すボタン（Enter・RB）
	float alpha_ = 0.0f;      // 今の透明度
	float remaining_ = 0.0f;  // 消し始めるまでの残りの秒（0 なら消していく）
};
