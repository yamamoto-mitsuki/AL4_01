#pragma once
#include <cstdint>
#include <string>

#include <HTTEngine/ECS/Script.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// ボス戦の流れ（登場の演出 → 勝ち負けを決める → 終わりの演出 → 画面を出す）
//=============================================================================

// ===== 戦いの結果 =====
enum class BattleResult {
	None,     // まだ戦っている
	Clear,    // ボスを倒した
	GameOver, // プレイヤーが倒れた
};

// ===== 戦いの段階 =====
enum class BattlePhase {
	Intro,     // 登場の演出（Timeline を流している。プレイヤーの操作とボスの攻撃は止めている）
	Fighting,  // 戦っている（勝ち負けを見る）
	Finishing, // 勝ち負けが決まった（スロー → 倒れるアニメを見せている）
	Result,    // 結果の画面を出した
};

/// <summary>
/// ボス戦の流れ。シーンに1つ置く（Player と Boss を Inspector で指す）
/// <para>始め：Intro Timeline を自分の上で流す（カメラ・揺れ・ボスのアニメは .timeline に書く）。流し終わったら、プレイヤーの操作とボスの攻撃表を動かす</para>
/// <para>Player と Boss の Health を見て、先に倒れた方で勝ち負けを1回だけ決める（同じフレームならボスを倒した方＝勝ち）</para>
/// <para>決まったら：ポーズとプレイヤーの操作を止める → スロー → 普通の速さに戻して倒れるアニメを見せる → 結果の画面（UI Screen）を出す</para>
/// <para>体の動き（倒れるアニメ）は PlayerController・BossCat、画面の中の選ぶ・決めるは InGameMenu。ここは「いつ・どれを出すか」だけ</para>
/// <para>戦いの記録（タイム・ジャストの回数など）を足すときも、ここに置く</para>
/// </summary>
class BattleDirector : public Script {
public:
	void Start() override;     // 登場の演出を始める
	void Update() override;
	void OnDisable() override; // スローの途中で消えたら、速さを戻す
	void Fields(ComponentUI& ui) override;

	BattleResult GetResult() const { return result_; }
	BattlePhase GetPhase() const { return phase_; }

private:
	void UpdateIntro();   // 登場の演出が終わったか見る
	void StartFighting(); // 戦いを始める（プレイヤーの操作・ボスの攻撃表を動かす）

	BattleResult JudgeResult() const;           // 今のフレームの勝ち負け（まだなら None）
	void Finish(BattleResult result);           // 勝ち負けが決まった
	void UpdateFinishing(float seconds);        // スロー → 待つ → 画面を出す
	void EndSlow();                             // スローを戻す（スローの間だけ）
	void FadeInHud(float seconds);              // 体力のバーなどの HUD を出していく
	void SetHudAlpha(float alpha);              // HUD の透明度（Alpha Group）を書く
	const std::string& GetResultScreen() const; // 結果ごとの画面の名前

	// ===== Inspector で変える値 =====
	GameObject player_;                       // プレイヤー（Health を見る。倒れたらゲームオーバー）
	GameObject boss_;                         // ボス（Health を見る。倒れたらクリア。攻撃表は戦いを始めるときに動かす）
	GameObject hud_;                          // 体力のバーなどの HUD をまとめた親（Alpha Group を付ける。登場の演出の間は消し、戦いが始まったら出す）
	float hudFadeSeconds_ = 0.5f;             // HUD を出しきるまでの秒（止めない時間）
	uint32_t introTimeline_ = 0;              // 登場の演出の .timeline（自分の上で流す。トラックの対象はシーンの一番上からのパス。選ばなければ、すぐ戦う）
	float slowTimeScale_ = 0.3f;              // 決まった瞬間のスローの速さ（1 で普通）
	float slowSeconds_ = 1.0f;                // スローにしておく秒（止めない時間）
	float clearDelay_ = 3.0f;                 // ボスを倒してから、クリアの画面を出すまでの秒（止めない時間。スローの秒も入る）
	float gameOverDelay_ = 2.5f;              // プレイヤーが倒れてから、ゲームオーバーの画面を出すまでの秒（止めない時間。スローの秒も入る）
	std::string clearScreen_ = "Clear";       // クリアの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）
	std::string gameOverScreen_ = "GameOver"; // ゲームオーバーの画面の名前
	// --- 音 ---
	GameObject bgm_;                          // ボス戦の BGM（BgmPlayer。Play On Start を外しておき、戦いの始めに鳴らす）
	float bgmFadeInSeconds_ = 1.5f;           // 戦いの始めに BGM を上げきるまでの秒
	float bgmFadeOutSeconds_ = 1.0f;          // 勝ち負けが決まってから BGM を消しきるまでの秒
	SoundCue clearJingle_;                    // クリアの画面を出す時に鳴らす曲（BGM の音量が掛かる）
	SoundCue gameOverJingle_;                 // ゲームオーバーの画面を出す時に鳴らす曲（BGM の音量が掛かる）

	// ===== 実行中だけの値 =====
	BattlePhase phase_ = BattlePhase::Intro;    // 今の段階
	BattleResult result_ = BattleResult::None;  // 決まった結果
	float finishElapsed_ = 0.0f;                // 決まってからの秒（止めない時間）
	bool isSlowing_ = false;                    // スローにしている（戻すのはこの Script）
	float savedTimeScale_ = 1.0f;               // スローにする前のゲームの速さ（戻すときに使う）
};
