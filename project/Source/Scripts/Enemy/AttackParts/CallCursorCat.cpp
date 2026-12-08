#include <HTTEngine/AI/AttackPart.h>
#include <HTTEngine/Diagnostics/LogManager.h>

#include "Source/Scripts/UI/CursorCat.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// ステップに入ったら、待っている画面の猫（CursorCat の Wait For Call）を1匹呼ぶ
/// <para>HP が半分になった後の最初の攻撃「Cat Call」で使う（BattleDirector の Phase Up Attack）。待っている猫がいなければ何もしない</para>
/// </summary>
class CallCursorCat : public AttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void Fields(ComponentUI& ui) override;
};
ATTACK_PART(CallCursorCat, "ステップに入ったら、待っている画面の猫（CursorCat の Wait For Call）を1匹呼ぶ");


//=============================================================================
// 始まった
//=============================================================================
void CallCursorCat::OnBegin(const AttackPartContext& /*context*/) {
	for (CursorCat* cat : Script::FindObjectsOfType<CursorCat>()) {
		if (cat->IsWaitingForCall()) {
			cat->Call();
			return;
		}
	}
	LogManager::Warning("CallCursorCat：呼ばれるのを待っている猫がいません（HUD の Cursor Cat 2 の Wait For Call を入れる）");
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void CallCursorCat::Fields(ComponentUI& ui) { ui.Label("値はありません（待っている猫を1匹呼ぶだけ）"); }
