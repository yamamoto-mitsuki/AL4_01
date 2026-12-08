#pragma once
#include <array>
#include <optional>

#include <HTTEngine/Core/EnumTips.h>
#include <HTTEngine/ECS/Script.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// ジャスト反撃の流れを受け持つ（スロー・カメラ・縮む輪の判定・撃つ）
//=============================================================================
// 入口：PlayerController が回避ジャンプを始めた瞬間に HitSystem::TryConsumeJust し、ジャストなら Begin を呼ぶ
// Auto Counter（既定）：その場で Auto Judge の判定の弾を撃って終わる（スロー・反撃用のカメラ〈グレー〉・輪・頂点で止まる体は使わない）
// Auto Counter を外すと、頂点で止まってスローの中の輪に Fire を合わせる手動の反撃になる
// 体（跳ぶ・頂点で止まる・向く・アニメ・無敵）は PlayerController、輪と文字の見た目は JustCounterView が受け持つ

// ===== 反撃の流れの段階 =====
enum class JustCounterPhase {
	Idle,   // 反撃していない
	Rising, // 頂点へ上がっている（普通の速さ。カメラを切り替えている途中）
	Ring,   // 頂点で止まり、スローの中で輪が縮んでいる（Fire を押すのを待つ）
};

// ===== 判定 =====
enum class CounterJudge {
	Just,  // ぴったり
	Great, // 近い
	Good,  // 少しずれた
	Miss,  // 外した・早すぎ・押さなかった
};
inline constexpr size_t kCounterJudgeCount = 4; // 判定の数（CounterJudge の数）

// 選択肢ごとの説明（Inspector の Auto Judge で、選択肢にマウスを乗せると出る）
constexpr auto EnumTips(CounterJudge) {
	using enum CounterJudge;
	return MakeEnumTips<CounterJudge>({
	    {Just, "ぴったり"},
	    {Great, "近い"},
	    {Good, "少しずれた"},
	    {Miss, "外した"},
	});
}

// ===== 判定ごとに撃つ弾 =====
struct CounterReward {
	int bulletCount = 1;      // 弾の数
	float damageScale = 1.0f; // ダメージの倍率
};


/// <summary>
/// ジャスト反撃の流れ
/// </summary>
class JustCounter : public Script {
public:
	void Update() override;
	void OnDisable() override;
	void Fields(ComponentUI& ui) override;

	// ===== PlayerController から呼ぶ =====
	/// <summary>
	/// ジャスト反撃を始める
	/// </summary>
	/// <param name="just">よけた攻撃</param>
	/// <returns>始めたか（もう反撃の途中・Inspector の入れ忘れ・相手が居ないなら false。体は普通の回避のまま）
	/// <para>Auto Counter なら、true でもその場で撃ち終わっている（IsActive は false。体は普通の回避のまま）</para></returns>
	bool Begin(const JustCandidate& just);

	// ===== ゲッター（PlayerController・JustCounterView が読む）=====
	bool IsActive() const { return phase_ != JustCounterPhase::Idle; }    // 反撃の流れの途中か
	JustCounterPhase GetPhase() const { return phase_; }                  // 今の段階
	float GetRingProgress() const;                                        // 輪の進み（0：出た瞬間・1：押す時。その後は 1 より大きい）
	std::optional<CounterJudge> GetLastJudge() const { return lastJudge_; } // 最後の判定（まだ無い・次の反撃が始まったら無し）
	float GetTimeSinceResult() const { return timeSinceResult_; }         // 最後の判定からの秒（止めない時間）
	bool TryGetTargetPoint(Vector3& out) const;                           // 狙う点（反撃の途中だけ true）
	int GetJudgeCount(CounterJudge judge) const { return judgeCounts_[static_cast<size_t>(judge)]; } // その判定になった回数（シーンの始めから）

private:
	// ===== 段階ごとの処理 =====
	void StartRing();                   // 頂点に着いた：スローにして輪を出す
	void UpdateRing(float realDeltaTime); // 輪を進めて、Fire を押したか見る
	void Finish(CounterJudge judge);    // 判定が決まった：撃つ・元に戻す
	void End();                         // 反撃を終える（スロー・カメラ・体を元に戻す。途中で無効になったときも）

	// ===== 道具 =====
	CounterJudge Judge(float offset) const; // 押した時と押す時のずれ（秒。マイナスが早い）から判定を出す
	void UpdateCounterPoint();              // Counter Point を相手の狙う点に置く
	void SetCameraActive(bool isActive);    // 反撃用のカメラを有効・無効にする

	// ===== Inspectorで変える値 =====
	GameObject counterCamera_;         // 反撃用のカメラ（無効にして置く。反撃の間だけ有効にする）
	GameObject counterPoint_;          // 弾と反撃用のカメラが狙う点を書く Entity
	uint32_t counterBulletPrefab_ = 0; // 反撃で撃つ弾の Prefab
	bool autoCounter_ = true;                     // ジャスト回避したら、その場で自動で撃つ（スロー・カメラ・グレー・輪なし）
	CounterJudge autoJudge_ = CounterJudge::Just; // 自動で撃つときの判定（弾の数・倍率・音・文字はこの判定の物）
	float slowTimeScale_ = 0.2f;       // 輪の間のスローの速さ（1 で普通）
	float ringSeconds_ = 0.8f;         // 輪が出てから押す時までの秒（止めない時間。スローの速さで変わらない）
	float justWindow_ = 0.05f;         // 押す時からこの秒のずれまで Just
	float greatWindow_ = 0.1f;         // この秒のずれまで Great
	float goodWindow_ = 0.2f;          // この秒のずれまで Good（遅れてこの秒を過ぎたら、押さなくても Miss）
	std::array<CounterReward, kCounterJudgeCount> rewards_ = {{
	    {6, 2.5f}, // Just（自動の反撃もこれ。6 発 × 2.5 × 弾 2 = 30）
	    {6, 2.0f}, // Great
	    {4, 1.5f}, // Good
	    {2, 0.5f}, // Miss
	}}; // 判定ごとに撃つ弾（数・倍率）
	// --- 音 ---
	SoundCue justSound_;                                   // ジャスト回避できた時（反撃が始まった時）の音
	std::array<SoundCue, kCounterJudgeCount> judgeSounds_; // 判定ごとの音（Just・Great・Good・Miss の順）
	SoundCue counterShotSound_;                            // 反撃の弾を撃った時の音（弾が 0 発なら鳴らさない）

	// ===== 実行中だけの値 =====
	JustCounterPhase phase_ = JustCounterPhase::Idle; // 今の段階
	Handle<Entity> target_;                           // 狙う相手（AimTarget の持ち主。無ければよけた攻撃を撃った本人）
	float ringElapsed_ = 0.0f;                        // 輪が出てからの秒（止めない時間）
	float savedTimeScale_ = 1.0f;                     // スローにする前のゲームの時間の速さ（戻すときに使う）
	std::optional<CounterJudge> lastJudge_;           // 最後の判定
	float timeSinceResult_ = 0.0f;                    // 最後の判定からの秒（止めない時間）
	std::array<int, kCounterJudgeCount> judgeCounts_ = {}; // 判定ごとの回数（後で戦いの記録に使う）
};