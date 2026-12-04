#pragma once

//=============================================================================
// 遊ぶ人の設定
//=============================================================================

// ===== 照準を動かす入力 =====
enum class AimInput {
	Mouse, // マウス
	Pad,   // パッド
};


/// <summary>
/// 遊ぶ人との設定。オプションの画面・保存は後で作り、そこから SetSensitivityLevel を呼ぶ
/// </summary>
class PlayerSettings {
public:
	static constexpr int kSensitivityLevelCount = 5; // 感度の段階の数（1〜5）

	// Settings のウィンドウに項目を登録する（main で Engine::Initialize の後に1回）
	static void Initialize();

	// ===== 照準の感度 =====
	// 今の段階（1〜5。遊ぶ人が選んでいなければ初めの段階）
	static int GetSensitivityLevel(AimInput input);
	// 遊ぶ人が選んだ段階にする（1〜5 に丸める。オプションの画面から）
	static void SetSensitivityLevel(AimInput input, int level);
	// 今の段階の値（Mouse：マウスが1つ数えたら照準を何ピクセル動かすか／Pad：倒しきったときの照準の速さ ピクセル／秒）
	static float GetSensitivity(AimInput input);
};