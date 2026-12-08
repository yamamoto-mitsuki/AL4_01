#pragma once
#include <string>
#include <string_view>

#include "MenuBase.h"

//=============================================================================
// 設定画面のメニュー（音量・照準の感度・フルスクリーン）
//=============================================================================

/// <summary>
/// 設定画面（resources/ui/Options.uiscreen）の一番上の Entity に付ける。タイトルの Settings の項目で開く
/// <para>項目の名前：BGM・SE（音量 0〜10）・AimSpeed（照準の感度 1〜5）・Fullscreen（ON・OFF）・Back（閉じる）</para>
/// <para>値の項目は、左右（UILeft・UIRight）で上げ下げ、決める（クリック）で 1 つ上げる（いっぱいなら一番下へ回る）。変えたらすぐ効いて、保存される（GameOptions）</para>
/// <para>値は項目の子の Value（Text）に文字で、Gauge（Vector Shape。Gauge を Linear にする）に割合で出す。どちらも無ければ出さない</para>
/// </summary>
class OptionsMenu : public MenuBase {
protected:
	bool Decide(const std::string& itemName) override;
	bool OnCancel() override { return CloseScreen(); } // 戻るで閉じる
	void OnMenuUpdate(const std::string& selectedName, bool canInput) override;

private:
	// 値の項目を step（+1・-1）だけ変える。isWrap なら端から反対の端へ回る。変えたら true（音を鳴らす）
	bool ChangeValue(std::string_view itemName, int step, bool isWrap);
	// 全部の値の項目の、Value と Gauge を今の値にする
	void RefreshView() const;
	// 1つの項目の見た目を変える
	void SetItemView(std::string_view itemName, const std::string& text, float gaugeAmount) const;
	// この Script が入っている画面を閉じる（閉じられたら true）
	bool CloseScreen();
};
