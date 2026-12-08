#pragma once

//=============================================================================
// ボス戦の中間地点（第二形態に着いたか・次は第二形態から始めるか）
//=============================================================================
// シーンを読み直しても残るように static で持つ（ゲームを閉じると消える）
// 着く：BattleDirector がボスの本気になる演出を始めた時
// 使う：ゲームオーバーの画面の「第二形態から」（InGameMenu）→ 次のシーンの BattleDirector::Start
// 消す：「最初から」「タイトルへ」（InGameMenu）・タイトルの GameStart（TitleMenu）
// リトライの印：「最初から」「第二形態から」で付ける → BattleDirector::Start が演出の代わりに Retry Timeline を流す


/// <summary>
/// ボス戦の中間地点
/// </summary>
class BattleCheckpoint {
public:
	static void ReachPhase2() { hasPhase2_ = true; }                 // 第二形態に着いた
	static bool HasPhase2() { return hasPhase2_; }                  // 第二形態に着いたことがあるか（ゲームオーバーで「第二形態から」を出すか）
	static void RequestPhase2Start() { isPhase2Start_ = hasPhase2_; } // 次のシーンは第二形態から始める（着いていなければ最初から）

	// 第二形態から始めるか（読んだら消える。続けて倒れたら、また「第二形態から」を選ぶ）
	static bool ConsumePhase2Start() {
		const bool result = isPhase2Start_;
		isPhase2Start_ = false;
		return result;
	}

	// 最初からにする（中間地点を消す。リトライの印も消す）
	static void Clear() {
		hasPhase2_ = false;
		isPhase2Start_ = false;
		isRetry_ = false;
	}

	// 次のシーンはリトライ（登場・本気になる演出を流さない）。Clear の後に呼ぶ
	static void RequestRetry() { isRetry_ = true; }
	// リトライか（読んだら消える）
	static bool ConsumeRetry() {
		const bool result = isRetry_;
		isRetry_ = false;
		return result;
	}

private:
	static inline bool hasPhase2_ = false;     // 第二形態に着いた
	static inline bool isPhase2Start_ = false; // 次のシーンは第二形態から
	static inline bool isRetry_ = false;       // 次のシーンはリトライ（演出を飛ばす）
};
