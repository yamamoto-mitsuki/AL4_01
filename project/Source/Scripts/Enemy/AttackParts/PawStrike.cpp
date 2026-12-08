#include <format>
#include <vector>

#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/MathUtility.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "GroundAttackPart.h"
#include "Source/Scripts/Audio/GameSound.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 猫パンチの連打（Runs In は Whole Attack に置く）
/// <para>1発ごとに、その時の相手の足元へ小さい円の予告を出し、Warning Seconds 後にたたく（先に出した円は動かない＝走って逃げられる）</para>
/// <para>たたく時刻は「攻撃の始めからの秒」で決める（First Hit Time・Hit Interval）。アニメの前足が床に着く時刻にそろえる</para>
/// <para>予告を出してからたたくまでは、その円の方へ向く。円を出す前は相手の方へ向く</para>
/// </summary>
class PawStrike : public GroundAttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void OnUpdate(const AttackPartContext& context) override;
	void OnEnd(const AttackPartContext& context, AttackPartEnd reason) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 1発ぶん =====
	struct Strike {
		float hitTime = 0.0f;     // たたく時刻（攻撃の始めからの秒）
		GameObject mark;          // 予告の円（攻撃の始めに作り、出すまでは Off で見えない）
		bool isPlaced = false;    // 円を置いたか
		bool isStruck = false;    // たたいたか（音を鳴らしたか）
		Vector3 position = {};    // 円の位置（ワールド）
	};

	void PlaceMark(const AttackPartContext& context, Strike& strike); // 予告の円を置く（部品がまだ付いていなければ何もしない）
	Vector3 CalcMarkPosition(const AttackPartContext& context) const; // 円を置く位置（届く距離までに縮める）
	void TurnToNextStrike(const AttackPartContext& context);          // 次にたたく円（無ければ相手）の方へ向く

	// ===== 攻撃表に出す値 =====
	int hitCount_ = 3;              // たたく回数
	float firstHitTime_ = 0.85f;    // 1発目をたたく時刻（攻撃の始めからの秒）
	float hitInterval_ = 0.5f;      // たたく間の秒
	float warningSeconds_ = 0.6f;   // 予告を出してから、たたくまでの秒（Hitbox の Just Lead Time より長く）
	float activeSeconds_ = 0.1f;    // たたいた後、当たる窓を開けておく秒
	float reach_ = 7.0f;            // 前足が届く距離（相手がこれより遠ければ、相手の方へこの距離の所に置く）
	float turnSmoothTime_ = 0.08f;  // 円・相手の方へ向く速さ
	uint32_t markPrefab_ = 0;       // 予告の円（Hitbox の Circle・Damage Source・Hitbox Telegraph を付けた Prefab）
	SoundCue hitSound_;             // たたいた時の音

	// ===== 実行中だけの値 =====
	std::vector<Strike> strikes_; // 1発ずつ（OnBegin で円ごと作り、OnEnd で円を消す）
};
ATTACK_PART(PawStrike, "猫パンチの連打（Whole Attack に置く）。1発ごとに相手の足元へ小さい円を出し、少し後にたたく");


//=============================================================================
// 始め・毎フレーム・終わり
//=============================================================================
// ===== 始め（攻撃の始め）=====
void PawStrike::OnBegin(const AttackPartContext& context) {
	strikes_.clear();
	if (markPrefab_ == 0) {
		LogManager::Warning("PawStrike：Mark Prefab が選ばれていません（当たりなしで、アニメだけ）");
		return;
	}
	// --- たたく時刻を先に全部決め、円も先に作っておく ---
	// Prefab から作った物は、作ったフレームではまだ部品が付いていない（位置・当たりを書けない）。出す時には付いているように、攻撃の始めに作る（Off なので見えない）
	const Vector3 self = GetWorldPosition(context.self.transform);
	for (int i = 0; i < hitCount_; ++i) {
		Strike strike;
		strike.hitTime = firstHitTime_ + hitInterval_ * static_cast<float>(i);
		strike.mark = GameObject::Instantiate(markPrefab_, self);
		strikes_.push_back(strike);
	}
}

// ===== 毎フレーム =====
void PawStrike::OnUpdate(const AttackPartContext& context) {
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); // たたいている間は動かない

	for (Strike& strike : strikes_) {
		// --- 予告：たたく Warning Seconds 前に、その時の相手の足元へ ---
		if (!strike.isPlaced && !strike.isStruck && context.attackTime >= strike.hitTime - warningSeconds_) {
			PlaceMark(context, strike); // 部品がまだ付いていなければ、次のフレームにもう一度
		}
		// --- たたく：当たりはエンジン（Warn の続き）が開けるので、ここは音だけ（円を出せなかった回も、アニメに合わせて鳴らす）---
		if (!strike.isStruck && context.attackTime >= strike.hitTime) {
			strike.isStruck = true;
			GameSound::Play(hitSound_);
		}
	}
	TurnToNextStrike(context);
}

// ===== 終わり（攻撃の終わり。途中で止められたときも呼ばれる）=====
void PawStrike::OnEnd(const AttackPartContext& context, AttackPartEnd reason) {
	// --- 置けなかった円がある＝攻撃が短すぎる（表のステップの秒が足りない）---
	if (reason == AttackPartEnd::Finished) {
		for (const Strike& strike : strikes_) {
			if (!strike.isStruck) {
				LogManager::Warning(std::format("PawStrike：{:.2f} 秒にたたく前に攻撃が終わりました（ステップの Seconds の合計を長くしてください）", strike.hitTime));
				break;
			}
		}
	}
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
	// --- 円は攻撃のたびに作るので、終わったら全部消す（怯んだら、まだたたいていない円も消える）---
	for (Strike& strike : strikes_) {
		if (strike.mark) {
			HitSystem::Deactivate(strike.mark.handle);
			EntityManager::Destroy(strike.mark.handle);
		}
	}
	strikes_.clear();
}


//=============================================================================
// 円を置く・向く
//=============================================================================
// ===== 予告の円を置く =====
void PawStrike::PlaceMark(const AttackPartContext& context, Strike& strike) {
	if (!strike.mark) {
		strike.isPlaced = true; // 作れなかった（Prefab が壊れているなど）。当たりなしで進める
		return;
	}
	HitboxComponent* hitbox = strike.mark.GetComponent<HitboxComponent>();
	if (hitbox == nullptr) {
		return; // まだ部品が付いていない（作ったばかり）
	}
	strike.isPlaced = true;
	strike.position = CalcMarkPosition(context);
	strike.mark.transform.translation = strike.position; // 一番上の Entity なので、translation がそのままワールドの位置
	hitbox->instigator = EntityManager::RefOf(context.self.handle); // 撃った本人＝この敵（敵とその子には当たらない・知らせが敵に届く）
	// 遅れて置いたとき（フレームが重い）も、たたく時刻はずらさない
	const float warning = (std::max)(strike.hitTime - context.attackTime, 0.0f);
	HitSystem::Warn(strike.mark.handle, warning, activeSeconds_); // 予告 → Active → 閉じる、をエンジンが進める
}

// ===== 円を置く位置 =====
Vector3 PawStrike::CalcMarkPosition(const AttackPartContext& context) const {
	const Vector3 self = GetWorldPosition(context.self.transform);
	Vector3 direction = MathUtility::YawToDirection(GetEulerAngles(context.self.transform).y); // 相手が居ないときは前へ
	float distance = reach_;
	CalcToTarget(context, direction, distance);
	distance = (std::min)(distance, reach_);
	Vector3 position = self + direction * distance;
	position.y = self.y; // 高さはボスの床（相手が回避で跳んでいても、円は床に置く）
	return position;
}

// ===== 次にたたく円の方へ向く =====
void PawStrike::TurnToNextStrike(const AttackPartContext& context) {
	Vector3 direction = {0.0f, 0.0f, 0.0f};
	for (const Strike& strike : strikes_) {
		if (strike.isPlaced && !strike.isStruck) {
			direction = strike.position - GetWorldPosition(context.self.transform);
			direction.y = 0.0f;
			TurnToward(context, direction, turnSmoothTime_); // 長さ 0（真下）なら TurnToward が何もしない
			return;
		}
	}
	// --- 置いた円が無い（1発目の前・最後をたたいた後）：相手の方へ ---
	float distance = 0.0f;
	if (strikes_.empty() || !strikes_.back().isStruck) {
		if (CalcToTarget(context, direction, distance)) {
			TurnToward(context, direction, turnSmoothTime_);
		}
	}
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void PawStrike::Fields(ComponentUI& ui) {
	ui.Field("Hit Count###hitCount", hitCount_, AtLeast(0.0f).Tip("たたく回数"));
	ui.Field("First Hit Time###firstHitTime", firstHitTime_, AtLeast(0.0f).Tip("1発目をたたく時刻（攻撃の始めからの秒）。アニメの前足が床に着く時刻にそろえる"));
	ui.Field("Hit Interval###hitInterval", hitInterval_, AtLeast(0.0f).Tip("たたく間の秒"));
	ui.Field("Warning Seconds###warningSeconds", warningSeconds_, AtLeast(0.0f).Tip("予告の円を出してから、たたくまでの秒（円の Prefab の Just Lead Time より長く）"));
	ui.Field("Active Seconds###activeSeconds", activeSeconds_, AtLeast(0.0f).Tip("たたいた後、当たる窓を開けておく秒"));
	ui.Field("Reach###reach", reach_, AtLeast(0.0f).Tip("前足が届く距離（相手がこれより遠ければ、相手の方へこの距離の所に円を置く）"));
	ui.Field("Turn Smooth Time###turnSmoothTime", turnSmoothTime_, AtLeast(0.0f).Tip("円・相手の方へ向く速さ（秒。残りの差が約 37% になるまで。0 ならすぐ向く）"));
	ui.AssetField("Mark Prefab###markPrefab", markPrefab_, AssetType::Prefab, Tip("予告の円（Hitbox の Circle・Damage Source・Hitbox Telegraph を付けた Prefab）"));
	GameSound::CueField(ui, "Hit Sound", "hitSound", hitSound_, "たたいた時の音（resources/sounds/se/boss の下）");
}
