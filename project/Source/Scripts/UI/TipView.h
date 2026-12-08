#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 遊び方の Tips を 1 つ出す（文は GameTips からランダムに選ぶ）
//=============================================================================
// 一番上の Entity に Alpha Group と一緒に付け、子に次の名前の Entity を置く：
//   Text（Text。選んだ Tips の文を書く）
// Show On Start：始めから出しておく（ゲームオーバーの画面。画面ごと出てくるので、すぐ見えるようにする）
// 外したとき：ほかの Script（BattleDirector）が Show を呼んだら出す。Show Seconds の後か、Hide を呼ばれたら消える
// ロード画面にも使う（子に全体を覆う背景・「ロード中」の文を足して置く。BattleDirector が Show → 決めた秒の後に Hide）


/// <summary>
/// 遊び方の Tips の表示
/// </summary>
class TipView : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== ほかの Script から呼ぶ =====
	void Show(); // 新しく 1 つ選んで出す（Show Seconds の後に消えていく。0 なら Hide まで出しておく）
	void Hide(); // 消していく（ロード画面を閉じる）

private:
	void PickText();             // GameTips から選んで、子の Text に書く
	void ApplyAlpha() const;     // Alpha Group に今の透明度を書く

	// ===== Inspector で変える値 =====
	bool showOnStart_ = false;    // 始めから出しておく（ゲームオーバーの画面）。外したら Show を呼ばれるまで隠す
	float showSeconds_ = 6.0f;    // Show で出してから、消し始めるまでの秒（0 なら消さない。Show On Start のときも使う）
	float fadeInSeconds_ = 0.3f;  // 見えきるまでの秒
	float fadeOutSeconds_ = 0.6f; // 消えきるまでの秒

	// ===== 実行中だけの値 =====
	GameObject text_;           // 文を書く子（Text）
	float alpha_ = 0.0f;        // 今の透明度
	float remaining_ = 0.0f;    // 消し始めるまでの残りの秒
	bool isShowing_ = false;    // 出している（消し始めたら false）
};
