#pragma once
#include <array>
#include <string_view>

#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector3.h>
#include <HTTEngine/Math/Vector4.h>

//=============================================================================
// 操作説明（画面の右下。発射・回避のボタンの絵と名前）
//=============================================================================
// コントローラーがつながっていれば RT・A、つながっていなければ左クリック・Space の絵を出す
// つなぐ・外すで絵が替わる時は、札が小さくなってから跳ねて出てくる
// ボタンを押している間は、絵がへこんで札が黄色に光り、名前が光る（どのボタンが何かを、押して覚えられるように）
// 一番上の Entity に付け、子に次の名前の Entity を置く：
//   Fire・Dodge（1 段ずつの札。この Entity の大きさを跳ねさせる）
//     その子に Plate（Vector Shape の板）・Icon（Image。input_icons.png を横 4 コマ）・Label（Text）
// 出す・隠すは HUD の Alpha Group に任せる（BattleDirector が戦いの間だけ出す）


/// <summary>
/// 操作説明
/// </summary>
class ControlGuide : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 1 段の札 =====
	struct Row {
		GameObject root;                  // 札（大きさを跳ねさせる）
		GameObject plate;                 // 板
		GameObject icon;                  // ボタンの絵
		GameObject label;                 // 名前
		std::string_view action;          // 読む Action（InputActionNames）
		int keyboardFrame = 0;            // キーボード・マウスの時の絵のコマ
		int padFrame = 0;                 // コントローラーの時の絵のコマ
		Vector3 rootScale = {1, 1, 1};    // 札の元の大きさ
		Vector3 iconScale = {1, 1, 1};    // 絵の元の大きさ
		float iconY = 0.0f;               // 絵の元の高さ（押すと下がる）
		Vector4 plateColor = {};          // 板の元の色
		Vector4 plateGradient = {};       // 板の元のグラデーションの色
		float labelGlow = 0.0f;           // 名前の元の光の広さ
		float popTime = 0.0f;             // 跳ねて出てきてからの秒（マイナスの間は待っている）
		float flashTimer = 0.0f;          // 押した瞬間の光の残りの秒
	};

	void SetupRow(Row& row, const char* name, std::string_view action, int keyboardFrame, int padFrame); // 子を探して元の見た目を覚える
	void ApplyDevice(bool isPad, bool withPop);                // 絵のコマを替える（withPop なら跳ねさせる）
	void UpdateRow(Row& row, float deltaTime);                 // 跳ねる・押す・光るを書く

	// ===== Inspector で変える値 =====
	float popSeconds_ = 0.35f;                          // 絵が替わる時に、札が跳ねて出てくる秒
	float popStagger_ = 0.08f;                          // 下の段が遅れて跳ねる秒（上から順に出てくる）
	float pressScale_ = 0.82f;                          // ボタンを押している間の、絵の大きさの倍率（へこむ）
	float pressSink_ = 4.0f;                            // ボタンを押している間に、絵が下がるピクセル
	float flashSeconds_ = 0.25f;                        // 押した瞬間に札が光ってから、元の色へ戻る秒
	Vector4 pressColor_ = {1.0f, 0.85f, 0.3f, 0.95f};   // 押している間の板の色（グラデーションの両方をこの色へ寄せる）
	float pressGlow_ = 10.0f;                           // 押している間の名前の光の広さ（ピクセル）

	// ===== 実行中だけの値 =====
	std::array<Row, 2> rows_; // 発射・回避の札
	bool isPad_ = false;      // 今コントローラーの絵を出しているか
};
