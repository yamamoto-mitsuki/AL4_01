#pragma once
#include <array>

#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector4.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// クリアの画面の中身（クリアタイムとランキングを出す）
//=============================================================================
// Clear.uiscreen の Result に付ける。ClearRanking の今回の結果とランキングを読み、順に見せる：
//   ランキングの段が上から跳ねて出る → タイムが 0 から数え上がる → 止まったら弾む
//   → ランキングに入ったら札（NEW RECORD!・RANK IN!）が跳ねて出て、今回の段が光り続ける
// 選ぶ・決める（Retry・Title）は同じ画面の InGameMenu。ここは見せるだけ
// 子の名前：
//   Time（Value：数える Text・Badge：札（子に Label の Text））
//   Ranking（Rank1〜Rank3：それぞれ Plate（Vector Shape）・Time（Text））


/// <summary>
/// クリアの画面の中身
/// </summary>
class ClearView : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== ランキングの 1 段 =====
	struct RankRow {
		GameObject root;            // 段（跳ねさせる）
		GameObject plate;           // 段の板（今回の段は光らせる）
		GameObject time;            // タイムの文字
		Vector4 plateColor = {};    // 板の元の色
		Vector4 timeColor = {};     // 文字の元の色
		bool isShown = false;       // もう出たか（出た時に音を 1 回鳴らす）
	};

	void SetupRanking();               // ランキングの段に、タイムを書く
	void UpdateRows();                 // 段を順に跳ねて出す
	void UpdateCount();                // タイムを数え上げる
	void UpdateBadge();                // 札を出す・弾ませる
	void UpdateHighlight();            // 今回の段を光らせる
	float CountEndTime() const;        // 数え終わる時刻（画面を開いてからの秒）

	// ===== Inspector で変える値 =====
	// --- ランキングの段 ---
	float rowDelay_ = 0.25f;     // 画面を開いてから、1 段目が出るまでの秒
	float rowStagger_ = 0.12f;   // 次の段が遅れて出る秒
	float rowPopSeconds_ = 0.3f; // 段が跳ねて出る秒
	Vector4 emptyColor_ = {1.0f, 1.0f, 1.0f, 0.35f};   // 記録が無い段の文字の色
	// --- タイム ---
	float countDelay_ = 0.6f;    // 画面を開いてから、タイムを数え始めるまでの秒
	float countSeconds_ = 1.2f;  // 0 から今回のタイムまで数え上げる秒
	float tickInterval_ = 0.07f; // 数えている間の音の間隔（秒）
	float punchScale_ = 1.35f;   // 数え終わった時に、タイムの文字が弾む大きさ（倍率）
	float punchSeconds_ = 0.35f; // 弾んで元の大きさに戻る秒
	// --- 札・光る段 ---
	float badgePopSeconds_ = 0.4f;   // 札が跳ねて出る秒
	float pulseSpeed_ = 6.0f;        // 札・今回の段が脈打つ速さ（ラジアン／秒）
	float badgePulse_ = 0.06f;       // 札が脈打つ大きさ（倍率の幅）
	Vector4 highlightColor_ = {1.0f, 0.85f, 0.3f, 0.95f}; // 今回の段の板が光る色
	Vector4 highlightText_ = {1.0f, 0.92f, 0.45f, 1.0f};  // 今回の段の文字の色
	// --- 音 ---
	SoundCue rowSound_;       // 段が出た時
	SoundCue tickSound_;      // 数えている間
	SoundCue countEndSound_;  // 数え終わった時
	SoundCue newRecordSound_; // 1 位に入った時
	SoundCue rankInSound_;    // 2・3 位に入った時

	// ===== 実行中だけの値 =====
	std::array<RankRow, 3> rows_; // ランキングの段（1 位から）
	GameObject value_;            // 数えるタイムの文字
	GameObject badge_;            // NEW RECORD!・RANK IN! の札
	float seconds_ = 0.0f;        // 今回のタイム
	int rank_ = -1;               // 今回入った順位（0 が 1 位。入らなければ -1）
	float time_ = 0.0f;           // 画面を開いてからの秒
	float tickTimer_ = 0.0f;      // 次の数える音までの秒
	bool isCountEnded_ = false;   // 数え終わったか（終わった時に 1 回だけ音と札）
};
