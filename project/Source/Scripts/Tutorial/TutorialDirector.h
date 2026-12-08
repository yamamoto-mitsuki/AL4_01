#pragma once
#include <array>
#include <string>
#include <vector>

#include <HTTEngine/Combat/HitInfo.h>
#include <HTTEngine/ECS/Script.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// チュートリアルの流れ（練習を1つずつ出す → できたら次へ → 終わりの画面）
//=============================================================================

// ===== 練習の段階（上から順に進む）=====
enum class TutorialStep {
	Move,     // 歩く
	Dodge,    // 回避ジャンプ
	Shoot,    // 照準を合わせて、ボスに弾を当てる
	Counter,  // ボスの攻撃をジャスト回避して、反撃する
	Finished, // 全部できた（終わりの画面を出す）
};
inline constexpr size_t kTutorialLessonCount = 4; // 練習の数（Finished の前まで）


/// <summary>
/// チュートリアルの流れ。チュートリアルのシーンに1つ置く（Player・Boss・説明の Text を Inspector で指す）
/// <para>練習ごとに説明を出し、プレイヤーがした数（歩いた距離・回避の回数・当てた数・反撃の回数）を数える。決めた数に届いたら「OK!」を見せて次へ</para>
/// <para>ボスの攻撃表は、反撃の練習から動かす（それまでは、シーンで Attack Table の Enabled を外しておく。撃つ練習の的になる）</para>
/// <para>全部できたら：ポーズとプレイヤーの操作を止める → 少し待つ → 終わりの画面（UI Screen）を出す</para>
/// <para>数は PlayerController・JustCounter・HitSystem から読むだけ。体の動き・反撃の流れは書き換えない</para>
/// </summary>
class TutorialDirector : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

	TutorialStep GetStep() const { return step_; }

private:
	// ===== 段階 =====
	void BeginStep(TutorialStep step);   // 練習を始める（数を 0 に・説明を書く・ボスを動かすか決める）
	void UpdateLesson();                 // 練習の数を進め、届いたら「OK!」にする
	void UpdateStepClear(float seconds); // 「OK!」を見せてから、次の練習へ
	void UpdateFinished(float seconds);  // 少し待ってから、終わりの画面を出す
	void Finish();                       // 全部できた（ポーズと操作を止める）

	// ===== 数える =====
	float CountProgress();                      // 今の練習の数（歩いた距離 m・回数）
	float CountMoveDistance();                  // 前のフレームから歩いた距離（m。横だけ）
	int CountBossHits();                        // このフレームに、プレイヤーの攻撃がボスに当たった数
	int GetCounterSuccessCount() const;         // Good 以上の反撃の回数（シーンの始めから）
	float GetRequired(TutorialStep step) const; // その練習で「できた」にする数
	Vector3 GetPlayerPosition() const;          // プレイヤーの位置

	// ===== 文字 =====
	void WriteProgress();                                              // 進み（「3 / 5」・「OK!」）を書く
	static void WriteText(const GameObject& target, std::string_view text); // Text の文字を書く（Text が無ければ何もしない）

	// ===== Inspector で変える値 =====
	GameObject player_;       // プレイヤー（PlayerController・JustCounter を読む）
	GameObject boss_;         // ボス（撃つ的。反撃の練習から攻撃表を動かす）
	GameObject messageText_;  // 説明を書く Text
	GameObject progressText_; // 進み（「3 / 5」・「OK!」）を書く Text
	// --- できたことにする数 ---
	float moveDistance_ = 6.0f; // 歩く：この距離（m）歩いたら
	int dodgeCount_ = 3;        // 回避：この回数跳んだら
	int shootHitCount_ = 10;    // 撃つ：ボスにこの数当てたら
	int counterCount_ = 1;      // 反撃：Good 以上でこの回数反撃したら
	// --- 説明（練習の順。Text の文字。255 バイト＝日本語で85文字くらいまで）---
	std::array<std::string, kTutorialLessonCount> messages_ = {
	    "WASD・左スティックで歩こう",
	    "Space・A で回避ジャンプ",
	    "マウス・右スティックで照準を合わせて、左クリック・RT でボスを撃とう",
	    "攻撃が当たる直前に回避（ジャスト回避）→ 輪が重なったら 左クリック・RT",
	};
	std::string finishedMessage_ = "チュートリアル完了！"; // 全部できたときの説明
	std::string clearText_ = "OK!";                       // 1つできたときに、進みの所に出す文字
	// --- 間 ---
	float stepClearSeconds_ = 1.2f; // 「OK!」を見せてから次の練習へ移るまでの秒（止めない時間）
	float finishDelay_ = 1.5f;      // 全部できてから、終わりの画面を出すまでの秒（止めない時間）
	// --- 画面 ---
	std::string endScreen_ = "TutorialEnd"; // 終わりの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）
	// --- 音 ---
	GameObject bgm_;                 // チュートリアルの BGM（BgmPlayer。全部できたら消す）
	float bgmFadeOutSeconds_ = 1.0f; // 全部できてから BGM を消しきるまでの秒
	SoundCue stepClearSound_;        // 練習が1つできた（「OK!」を出した）時の音
	SoundCue finishJingle_;          // 全部できた時に鳴らす曲（BGM の音量が掛かる）

	// ===== 実行中だけの値 =====
	TutorialStep step_ = TutorialStep::Move;     // 今の練習
	float progress_ = 0.0f;                      // 今の練習の数（歩いた距離 m・回数）
	bool isStepCleared_ = false;                 // 今の練習ができた（「OK!」を見せている）
	float elapsed_ = 0.0f;                       // 「OK!」・全部できてからの秒（止めない時間）
	bool isEndScreenOpened_ = false;             // 終わりの画面を出した（何度も出さない）
	int dodgeBase_ = 0;                          // 回避の練習を始めたときの、回避の回数
	int counterBase_ = 0;                        // 反撃の練習を始めたときの、反撃の回数
	Vector3 lastPlayerPosition_ = {0.0f, 0.0f, 0.0f}; // 前のフレームのプレイヤーの位置（歩いた距離に使う）
	std::vector<HitInfo> hits_;                  // 当たりの知らせを受け取る入れ物（毎フレーム作り直さないように持っておく）
};
