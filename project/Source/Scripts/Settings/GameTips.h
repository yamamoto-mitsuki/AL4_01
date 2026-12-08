#pragma once
#include <string>

//=============================================================================
// 遊び方の Tips（ゲームオーバーの画面・ゲームの始まりに 1 つ出す）
//=============================================================================

/// <summary>
/// 遊び方の Tips の文。ゲームオーバーの画面とゲームの始まりの両方で同じ文を使うため、
/// 画面ごとの Inspector ではなく、Settings のウィンドウ（Parameters/GameTips/）の1か所で決める
/// <para>Tips 1 つは「Text（キーボードで遊ぶとき）」と「Pad Text（コントローラーがつながっているとき。空なら Text）」の組</para>
/// <para>Tips を足すときは GameTips.cpp の kDefaults に 1 行足す（Settings のウィンドウには、その数だけ並ぶ）</para>
/// </summary>
class GameTips {
public:
	// Settings のウィンドウに項目を登録する（main で Engine::Initialize の後に1回）
	static void Initialize();

	// ランダムに 1 つ選んだ文（前に選んだ物は続けて選ばない。コントローラーがつながっていれば Pad Text）
	static std::string PickRandom();
};
