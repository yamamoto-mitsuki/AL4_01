#pragma once
#include <cstdint>
#include <string>

#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Math/Vector3.h>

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
	Loading,   // ゲームの始め：ロード画面（Tips）を見せている（この後に登場の演出。操作と攻撃は止めている）
	Intro,     // 登場の演出（Timeline を流している。プレイヤーの操作とボスの攻撃は止めている）
	Fighting,  // 戦っている（勝ち負けを見る）
	PhaseUp,   // ボスが本気になる演出（HP が減って攻撃表のフェーズが進んだ。Timeline を流し、操作と攻撃は止めている）
	Finishing, // 勝ち負けが決まった（スロー → 倒れるアニメを見せている）
	FinishPrompt, // ボスを倒した：「とどめをさせ！」を出して、とどめのボタンを待っている
	FinishMovie,  // とどめの演出（Finish Timeline）を流している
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
	void OnTimelineEvent(const TimelineEvent& event) override; // 演出のイベント（Place：ボスとプレイヤーを決めた位置へ）
	void Fields(ComponentUI& ui) override;

	BattleResult GetResult() const { return result_; }
	BattlePhase GetPhase() const { return phase_; }
	float GetFightSeconds() const { return fightSeconds_; } // 戦い始めてからの秒（クリアタイム。ポーズの間は数えない）

private:
	void UpdateLoading(); // ロード画面を見せる秒が過ぎたら、登場の演出を流す
	void PlayIntro(uint32_t timeline); // 登場の演出（またはリトライの短い演出）を流す（無ければ、すぐ戦う）
	void UpdateIntro();   // 登場の演出が終わったか見る
	void StartFighting(); // 戦いを始める（プレイヤーの操作・ボスの攻撃表を動かす）
	void SetBattleFrozen(bool isFrozen); // 演出の間：プレイヤーの操作・無敵・ボスの攻撃表を止める／戻す
	static void PlaceAt(const GameObject& target, const Vector3& position, float yaw); // 決めた位置・向きへ動かす（速さも消す）

	bool CheckPhaseUp();     // ボスの攻撃表のフェーズが進んだら、本気になる演出を始める（始めたら true）
	void UpdatePhaseUp();    // 本気になる演出が終わったか見る（終わったら戦いに戻り、次の攻撃を Phase Up Attack にする）

	BattleResult JudgeResult() const;           // 今のフレームの勝ち負け（まだなら None）
	void Finish(BattleResult result);           // 勝ち負けが決まった
	void UpdateFinishing(float seconds);        // スロー → 待つ → 画面を出す
	void StartFinishPrompt();                   // 「とどめをさせ！」を出して、とどめのボタンを待つ
	void UpdateFinishPrompt();                  // とどめのボタンを押したら、とどめの演出を流す
	void UpdateFinishMovie();                   // とどめの演出が終わったら、クリアの画面を出す
	void OpenResultScreen();                    // 結果の画面を出す（ジングルも鳴らす）
	bool IsMoviePhase() const;                  // ムービー（登場・本気になる・とどめ）を流している段階か
	bool UpdateMovieSkip();                     // ボタンでスキップの案内を出し、同時押しで飛ばす（飛ばしたら true）
	bool FinishMovieSkip();                     // 飛ばした後、呼ばれなかったイベントの分を補う（補う Timeline を流したら true）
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
	uint32_t retryTimeline_ = 0;              // リトライのときに演出の代わりに流す短い .timeline（選ばなければ、すぐ戦う）
	uint32_t phaseUpTimeline_ = 0;            // ボスが本気になる演出の .timeline（攻撃表のフェーズが進んだら流す。選ばなければ流さない）
	std::string phaseUpAttack_ = "Cat Call";  // 本気になる演出の後、ボスが最初にする攻撃（攻撃表の攻撃の名前。空ならいつも通り選ぶ）
	float phase2StartHealthRate_ = 0.5f;      // 「第二形態から」で始めたときのボスの HP の割合（攻撃表の Phase 2 の Health Threshold 以下）
	Vector3 bossPlacePosition_ = {4.0f, 0.0f, 0.0f};      // 演出の Place イベントで、ボスを置く位置（ワールド）
	float bossPlaceYaw_ = -90.0f;                         // その時のボスの向き（Y の回転、度。-90 で -X を向く）
	Vector3 playerPlacePosition_ = {-12.0f, 0.0f, -8.0f}; // 演出の Place イベントで、プレイヤーを置く位置（ワールド。カメラに映らない所）
	float playerPlaceYaw_ = 90.0f;                        // その時のプレイヤーの向き（Y の回転、度）
	float slowTimeScale_ = 0.3f;              // 決まった瞬間のスローの速さ（1 で普通）
	float slowSeconds_ = 1.0f;                // スローにしておく秒（止めない時間）
	float clearDelay_ = 3.0f;                 // ボスを倒してから、クリアの画面を出すまでの秒（止めない時間。スローの秒も入る）
	float gameOverDelay_ = 2.5f;              // プレイヤーが倒れてから、ゲームオーバーの画面を出すまでの秒（止めない時間。スローの秒も入る）
	GameObject skipGuide_;                    // ムービーのスキップの案内（SkipGuide）。ムービーの間にボタンを押すと出る
	GameObject loadingScreen_;                // ゲームの始め（Game Start から来たとき）に、登場の演出の前に見せるロード画面（TipView。真ん中に Tips・右下にロード中）。リトライでは出さない
	float loadingSeconds_ = 3.5f;             // ロード画面を見せておく秒（止めない時間。過ぎたら登場の演出を流す）
	// --- とどめ ---
	GameObject finishPrompt_;                 // 「とどめをさせ！」の表示（FinishPrompt）。指していなければ、とどめは出さずにクリアの画面へ
	float finishPromptDelay_ = 2.2f;          // ボスを倒してから「とどめをさせ！」を出すまでの秒（止めない時間。スローの秒も入る。ボスが倒れきってから）
	uint32_t finishTimeline_ = 0;             // とどめの演出の .timeline（自分の上で流す。終わったらクリアの画面。選ばなければ、とどめは出さない）
	Vector3 finishPlayerPosition_ = {-4.0f, 0.0f, 0.0f}; // とどめの演出の PlaceFinish イベントで、プレイヤーを置く位置（ボスは Boss Place Position）
	float finishPlayerYaw_ = 90.0f;           // その時のプレイヤーの向き（Y の回転、度。90 で ＋X＝ボスの方）
	std::string clearScreen_ = "Clear";       // クリアの画面の名前（resources/ui/〇〇.uiscreen の 〇〇）
	std::string gameOverScreen_ = "GameOver"; // ゲームオーバーの画面の名前
	// --- 音 ---
	GameObject bgm_;                          // ボス戦の BGM（BgmPlayer。Play On Start を外しておき、戦いの始めに鳴らす）
	float bgmFadeInSeconds_ = 1.5f;           // 戦いの始めに BGM を上げきるまでの秒
	float bgmFadeOutSeconds_ = 1.0f;          // 勝ち負けが決まってから BGM を消しきるまでの秒
	SoundCue clearJingle_;                    // クリアの画面を出す時に鳴らす曲（BGM の音量が掛かる）
	SoundCue gameOverJingle_;                 // ゲームオーバーの画面を出す時に鳴らす曲（BGM の音量が掛かる）
	SoundCue skipSound_;                      // ムービーを飛ばした時の音

	// ===== 実行中だけの値 =====
	BattlePhase phase_ = BattlePhase::Intro;    // 今の段階
	BattleResult result_ = BattleResult::None;  // 決まった結果
	float finishElapsed_ = 0.0f;                // 決まってからの秒（止めない時間）
	float fightSeconds_ = 0.0f;                 // 戦い始めてから決まるまでの秒（止めない時間。クリアタイムにする。HP が 0 になった時に止まり、とどめの間は数えない）
	uint32_t pendingTimeline_ = 0;              // ロード画面の後に流す登場の演出（Loading の間だけ使う）
	float loadingElapsed_ = 0.0f;               // ロード画面を出してからの秒（止めない時間）
	bool isMovieSkipped_ = false;               // ムービーを飛ばした（Jump To End の終わりを待っている。終わったら FinishMovieSkip で補う）
	bool isSlowing_ = false;                   // スローにしている（戻すのはこの Script）
	int lastBossPhase_ = 0;                     // 最後に見たボスの攻撃表のフェーズの番号（進んだら本気になる演出）
	bool isPhase2Start_ = false;                // 「第二形態から」で始めた（戦いの始めに Phase Up Attack を頼む）
	float savedTimeScale_ = 1.0f;               // スローにする前のゲームの速さ（戻すときに使う）
};
