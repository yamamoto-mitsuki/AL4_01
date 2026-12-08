#pragma once
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector3.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// 「とどめをさせ！」の表示（ボスを倒した後、とどめのボタンを押すまで出す）
//=============================================================================
// 一番上の Entity に Alpha Group と一緒に付け、子に次の名前の Entity を置く：
//   Icon（Image。finish_icons.png を横 2 コマ：0 Enter・1 右スティック押し込み）
//   Text（Text。「とどめをさせ！」）
// Show：大きな所からたたきつけるように縮んで出て、その後は大きさを脈打たせる（押すまで待っているのが分かるように）
// Hide：少し大きくなりながら消える
// 出す・消すは BattleDirector が呼ぶ。コントローラーがつながっていれば右スティック押し込み、無ければ Enter の絵


/// <summary>
/// 「とどめをさせ！」の表示
/// </summary>
class FinishPrompt : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	// ===== BattleDirector から呼ぶ =====
	void Show(); // 出す（たたきつけるように）
	void Hide(); // 消す（広がりながら）

private:
	// ===== 状態 =====
	enum class State {
		Hidden,  // 出していない
		Showing, // 出ている（出てくる途中も含む）
		Hiding,  // 消している途中
	};

	void ApplyIcon();                 // つながっている方のボタンの絵にする
	void ApplyLook(float scale, float alpha); // 大きさと透明度を書く

	// ===== Inspector で変える値 =====
	float startScale_ = 3.2f;       // 出始めの大きさ（元の大きさに掛ける。ここから 1 へ縮んで、たたきつけるように出る）
	float slamSeconds_ = 0.45f;     // 出始めの大きさから元の大きさへ縮むまでの秒
	float fadeInSeconds_ = 0.12f;   // 見えきるまでの秒（縮むより短く）
	float pulseAmount_ = 0.06f;     // 出た後に脈打つ大きさの幅（0.06 で ±6%）
	float pulseSeconds_ = 0.7f;     // 脈打つ1回の秒
	float iconBounce_ = 0.12f;      // ボタンの絵だけ余分に脈打つ幅（押すボタンに目が行くように）
	float hideSeconds_ = 0.25f;     // 消えきるまでの秒
	float hideScale_ = 1.5f;        // 消えるときに広がる大きさ
	SoundCue showSound_;            // 出た時の音（たたきつけた時）

	// ===== 実行中だけの値 =====
	State state_ = State::Hidden;            // 今の状態
	float elapsed_ = 0.0f;                   // 今の状態になってからの秒（止めない時間）
	float hideFromScale_ = 1.0f;             // 消し始めた時の大きさ（ここから広がる）
	Vector3 baseScale_ = {1.0f, 1.0f, 1.0f}; // 置いた時の大きさ
	Vector3 iconScale_ = {1.0f, 1.0f, 1.0f}; // ボタンの絵の置いた時の大きさ
	GameObject icon_;                        // 子の Icon
};
