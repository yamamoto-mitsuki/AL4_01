#pragma once
#include <cstdint>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// 敵の攻撃の見た目（土ぼこり・斜めの線）
//=============================================================================
// 攻撃の当たり（Hitbox）と同じ Entity に付ける。当たりを動かすのは攻撃の部品（Pounce・PawStrike・HitboxWindow）のままで、これは見るだけ
// Active になった瞬間（攻撃の回の番号 attackSerial が増えた）：Burst Prefab を当たりの位置に出す。大きさは当たりの形の半径に合わせる
// Active の間：Trail Prefab を Trail Interval 秒ごとに出す（走り抜ける攻撃の足元の土ぼこり）


/// <summary>
/// 敵の攻撃が当たる瞬間・当たっている間に、エフェクトを出す
/// </summary>
class AttackEffect : public Script {
public:
	void Start() override;
	void Update() override;
	void Fields(ComponentUI& ui) override;

private:
	void SpawnBurst(float radius) const; // 当たった瞬間の物を出す
	void SpawnTrail() const;             // 当たっている間の物を出す

	// ===== Inspector で変える値 =====
	uint32_t burstPrefab_ = 0;          // Active になった瞬間に出す Prefab（土ぼこりの輪・斜めの線）
	float burstScalePerRadius_ = 1.0f;  // 出す物の大きさ＝当たりの形の半径 × これ（Prefab の形の半径 1 が、当たりの縁に来る）
	uint32_t trailPrefab_ = 0;          // Active の間、くり返し出す Prefab（無ければ出さない）
	float trailInterval_ = 0.06f;       // Trail Prefab を出す間隔（秒。ゲームの時間）

	// ===== 実行中だけの値 =====
	uint32_t lastSerial_ = 0; // 前のフレームの攻撃の回の番号（増えたら新しく当たり始めた）
	float trailTimer_ = 0.0f; // 次に Trail Prefab を出すまでの秒
};
