#pragma once
#include <HTTEngine/ECS/Script.h>

//=============================================================================
// コンボ（攻撃を当て続けるほど、与えるダメージが上がる）
//=============================================================================
// プレイヤーの弾（普通の弾・ジャスト反撃の弾）が当たるたびに 1 つ数え、Hits Per Level ごとに段階を 1 つ上げる
// 段階 1 つで、ダメージの倍率が Scale Per Level だけ上がる（Max Level で止まる）
// Keep Seconds のあいだ当てないと切れる。攻撃を受けても切れる
// 倍率は PlayerShooter::Fire が、撃った時に弾の Damage Scale へ掛ける（飛んでいる弾は撃った時の倍率のまま）


/// <summary>
/// コンボ
/// </summary>
class PlayerCombo : public Script {
public:
	void Update() override;
	void OnHitDealt(const HitInfo& hit) override; // 自分の弾が当たった（撃った本人として来る）
	void OnHitTaken(const HitInfo& hit) override; // 攻撃を受けた
	void Fields(ComponentUI& ui) override;

	// ===== ゲッター（PlayerShooter・ComboView が読む）=====
	int GetCount() const { return count_; }          // 今のコンボの数
	int GetBestCount() const { return bestCount_; }  // 一番続いたコンボの数（シーンの始めから。後で結果の画面に出す）
	int GetLevel() const;                            // 今の段階（0 で倍率なし。Max Level まで）
	int GetMaxLevel() const { return maxLevel_; }    // 段階の上限
	float GetDamageScale() const;                    // 今のダメージの倍率（1 ＋ 段階 × Scale Per Level）
	float GetKeepRatio() const;                      // 切れるまでの残りの割合（1：当てた瞬間・0：切れた）

private:
	void ResetCombo(); // コンボを切る

	// ===== Inspector で変える値 =====
	int hitsPerLevel_ = 10;       // この数当てるごとに段階が 1 つ上がる
	float scalePerLevel_ = 0.1f;  // 段階 1 つで上がるダメージの倍率（0.1 で 10% ずつ）
	int maxLevel_ = 10;           // 段階の上限（10 段・0.1 ずつなら 2 倍で止まる）
	float keepSeconds_ = 2.0f;    // 最後に当ててからこの秒のうちに当てないと切れる（ゲームの時間。スロー・ヒットストップ・ポーズの間は減りが遅い・止まる）
	bool resetOnDamaged_ = true;  // true：攻撃を受けたら切れる

	// ===== 実行中だけの値 =====
	int count_ = 0;          // 今のコンボの数
	int bestCount_ = 0;      // 一番続いたコンボの数
	float keepTimer_ = 0.0f; // 切れるまでの残りの秒
};
