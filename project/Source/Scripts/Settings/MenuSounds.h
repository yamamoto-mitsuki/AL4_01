#pragma once

//=============================================================================
// メニューの音
//=============================================================================

// ===== メニューで鳴らす音の種類 =====
enum class MenuSound {
	Move,   // 選ぶ項目を動かした
	Decide, // 決めた
	Back,   // 戻った・閉じた
	Open,   // ポーズ画面を開いた
};


/// <summary>
/// メニューの音。どの画面（タイトル・ポーズ・結果・チュートリアルの終わり）でも同じ音にするため、
/// 画面ごとの Inspector ではなく、Settings のウィンドウ（Parameters/MenuSounds/）の1か所で決める
/// </summary>
class MenuSounds {
public:
	// Settings のウィンドウに項目を登録する（main で Engine::Initialize の後に1回）
	static void Initialize();

	// 鳴らす（Settings の Path が空・読めないなら鳴らさない）
	static void Play(MenuSound sound);
};
