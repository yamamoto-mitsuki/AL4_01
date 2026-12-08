#include "PlayerCombo.h"

#include <algorithm>

#include <HTTEngine/Combat/HitInfo.h>

SCRIPT(PlayerCombo, "Player");


//=============================================================================
// 更新
//=============================================================================
// ===== 毎フレーム：切れるまでの時間を減らす =====
void PlayerCombo::Update() {
	// --- 早期リターン ---
	if (count_ <= 0) {
		return; // コンボしていない
	}

	// --- 切れるまでの時間 ---
	keepTimer_ -= Time::GetDeltaTime(); // ヒットストップ・ポーズ中は 0 なので減らない
	if (keepTimer_ <= 0.0f) {
		ResetCombo();
	}
}


//=============================================================================
// 当たり
//=============================================================================
// ===== 自分の弾が当たった：1 つ数える =====
// OnHitDealt は Hitbox の Entity（弾）と、撃った本人（Instigator ＝ プレイヤー）に来る。これはプレイヤーに来た分
void PlayerCombo::OnHitDealt(const HitInfo& hit) {
	// --- 早期リターン ---
	if (hit.result != HitResult::Hit) {
		return; // 防がれた・断られた（無敵など）は数えない
	}
	if (hit.receiver == gameObject.handle) {
		return; // 自分に当たった（念のため）
	}

	// --- 数える ---
	++count_;
	bestCount_ = (std::max)(bestCount_, count_);
	keepTimer_ = keepSeconds_; // 当てるたびに、切れるまでの時間を戻す
}

// ===== 攻撃を受けた：切る =====
void PlayerCombo::OnHitTaken(const HitInfo& hit) {
	if (resetOnDamaged_ && hit.result == HitResult::Hit) {
		ResetCombo();
	}
}


//=============================================================================
// ゲッター
//=============================================================================
// ===== 今の段階 =====
int PlayerCombo::GetLevel() const {
	// --- 早期リターン ---
	if (hitsPerLevel_ <= 0) {
		return 0; // 段階が上がらない設定（0 で割らない）
	}
	return std::clamp(count_ / hitsPerLevel_, 0, (std::max)(maxLevel_, 0));
}

// ===== 今のダメージの倍率 =====
float PlayerCombo::GetDamageScale() const { return 1.0f + static_cast<float>(GetLevel()) * scalePerLevel_; }

// ===== 切れるまでの残りの割合 =====
float PlayerCombo::GetKeepRatio() const {
	// --- 早期リターン ---
	if (count_ <= 0 || keepSeconds_ <= 0.0f) {
		return 0.0f;
	}
	return std::clamp(keepTimer_ / keepSeconds_, 0.0f, 1.0f);
}


//=============================================================================
// 道具
//=============================================================================
// ===== コンボを切る =====
void PlayerCombo::ResetCombo() {
	count_ = 0;
	keepTimer_ = 0.0f;
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerCombo::Fields(ComponentUI& ui) {
	ui.Field("Hits Per Level###hitsPerLevel", hitsPerLevel_, AtLeast(1.0f).Tip("この数当てるごとに段階が 1 つ上がる"));
	ui.Field("Scale Per Level###scalePerLevel", scalePerLevel_, AtLeast(0.0f).Tip("段階 1 つで上がるダメージの倍率（0.1 で 10% ずつ）"));
	ui.Field("Max Level###maxLevel", maxLevel_, AtLeast(0.0f).Tip("段階の上限（倍率の上限 ＝ 1 ＋ Max Level × Scale Per Level）"));
	ui.Field("Keep Seconds###keepSeconds", keepSeconds_, AtLeast(0.0f).Tip("最後に当ててからこの秒のうちに当てないと切れる（ゲームの時間）"));
	ui.Field("Reset On Damaged###resetOnDamaged", resetOnDamaged_, Tip("true：攻撃を受けたら切れる"));
}
