#pragma once
#include <string>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// Pause を押したらポーズ画面を開く
//=============================================================================

/// <summary>
/// Pause（Esc・Start）を押したら、ポーズ画面（UI Screen）を開く。ポーズできるシーンに1つ置く
/// <para>閉じるのは画面の中の InGameMenu（ポーズ中はゲームの Script が呼ばれないので、ここでは閉じない）</para>
/// <para>戦いが終わった後など、開かせたくない間は SetAllowed(false)。ほかの画面がゲームを止めている間・幕の間も開かない</para>
/// </summary>
class PauseInput : public Script {
public:
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ポーズ画面を開いてよいか（BattleDirector が、勝ち負けが決まったら false にする）
	void SetAllowed(bool isAllowed) { isAllowed_ = isAllowed; }
	bool IsAllowed() const { return isAllowed_; }

private:
	// ===== Inspector で変える値 =====
	std::string pauseScreen_ = "Pause"; // 開く画面の名前（resources/ui/〇〇.uiscreen の 〇〇）

	// ===== 実行中だけの値 =====
	bool isAllowed_ = true; // ポーズ画面を開いてよいか
};
