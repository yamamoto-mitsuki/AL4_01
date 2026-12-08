#pragma once
#include <HTTEngine/Sound/AudioBus.h>

//=============================================================================
// 遊ぶ人が設定画面で変える値（音量・照準の感度・フルスクリーン）
//=============================================================================
// 変えたらすぐ効かせて、UserData/Options.json に残す（次に起動したときも同じにする）
// 音量は AudioSystem の種類ごとの音量（BGM・SE）、感度は PlayerSettings の段階、フルスクリーンはメインのウィンドウへ伝える
// 保存したファイルが無いときは、今の値（Settings のウィンドウで決めた音量・感度の初めの段階・今のウィンドウ）のまま

/// <summary>
/// 遊ぶ人の設定（設定画面の OptionsMenu が変える）
/// </summary>
class GameOptions {
public:
	static constexpr int kVolumeLevelCount = 10; // 音量の段階の数（0〜10。0 で鳴らない）

	// 保存した設定を読んで効かせる（main で PlayerSettings::Initialize の後に1回）
	// フルスクリーンだけは、ここではまだ替えない（Update で数フレーム描いた後に替える）
	static void Initialize();

	// 毎フレーム（main のループで EndFrame の後に呼ぶ）。起動時のフルスクリーンを、数フレーム描いた後に効かせる
	// 描く前（Initialize の中）に替えると、時々 GPU の終わりを待ったまま止まる（音は鳴るが画面・操作が動かない）ため
	static void Update();

	// ===== 音量（0〜10）=====
	static int GetVolumeLevel(AudioBus bus);
	static void SetVolumeLevel(AudioBus bus, int level); // 範囲に丸めて、効かせて保存

	// ===== 照準の感度（1〜PlayerSettings::kSensitivityLevelCount。マウスとパッドの両方を同じ段階にする）=====
	static int GetAimSensitivityLevel();
	static void SetAimSensitivityLevel(int level); // 範囲に丸めて、効かせて保存

	// ===== フルスクリーン =====
	static bool IsFullscreen();               // 今フルスクリーンか（Alt+Enter で替えた後も正しい）
	static void SetFullscreen(bool isFullscreen); // 替えて保存

private:
	static void Save(); // UserData/Options.json に書く
};
