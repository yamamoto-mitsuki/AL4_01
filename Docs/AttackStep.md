参考：
- エンジン 2deeaae「攻撃表をステップの並びで書けるようにする」と、`HTTEngine/Docs/Reference/25-HitDamage.md` の「攻撃表の AI（Attack Table）」「攻撃の中身を書く（攻撃部品 AttackPart）」
- エンジンの `HTTEngine/project/HTTEngine/AI/AttackPart.h`・`AttackTableManager.h`・`BuiltInAttackParts.cpp`（HitboxWindow・PlayAnimation）
- エンジンの見本 `HTTEngine/project/Sandbox/Source/AttackParts/`（FaceTarget・DashToTarget）と `Sandbox/Resources/AttackTables/AttackStepTest.attacktable`
- エンジンの `HTTEngine/Docs/Tasks/GameInput.md` の「0.8 GetMoveAxis」（AL4_01 の移し方）と `Docs/Reference/11-Input.md` の「Action の名前で読む」
- 前の md：`Docs/BossAttack.md`

# エンジンを最新（821fedd）に進めて、ボスの攻撃を「ステップの並び」に移す

エンジンのサブモジュールを `14e183b` から `821fedd`（origin/master）へ進めます。進めると、攻撃表が「予備動作・攻撃・硬直の3つ固定」から「ステップを好きな数だけ並べる」形に変わり、`InputManager::GetMoveAxis` が無くなるので、ゲームの方をそれに合わせます。

---

## 0. 決まったこと

| 話 | 決まり |
|---|---|
| しっぽの薙ぎ払い | ゲームの部品 **StationaryAttack を消し**、エンジンの部品（PlayAnimation・HitboxWindow）を攻撃表に並べて作る。同じことをする処理を、エンジンとゲームの2か所に持たない |
| 飛びかかり | ステップを **Crouch → Leap → Land → Recovery** の4つに分ける。かがむ間に向くのは新しい部品 **FaceTarget**、アニメは **PlayAnimation**、跳ぶ・着地点の当たりは **Pounce**（Runs In を Whole Attack） |
| Pounce が Whole Attack の理由 | 着地点の当たり（Prefab から作った Entity）と、切った重力は、Leap・Land・Recovery の3つのステップをまたいで持つ物だから（エンジンの Reference の「ステップをまたぐ物（向き・片付け）に使う」） |
| 空中の秒 | Pounce の Leap Seconds を消し、**Leap ステップの Seconds** にする（かがむ秒も Crouch の Seconds）。前の「予備動作 1.2 秒 − 空中 0.8 秒＝かがむ 0.4 秒」の引き算が無くなる |
| しっぽの当たりの撃った本人 | 前は StationaryAttack がコードで Boss に書いていた。HitboxWindow は書かないので、**シーンの Tail Sweep Hitbox の Instigator に Boss を選ぶ**（子と親の決まった関係なので、シーンのデータに持つ） |
| PlayFitted | 使う所が無くなるので GroundAttackPart から消す（アニメは PlayAnimation の Fit To Step） |
| 移動の入力 | エンジンから `InputManager::GetMoveAxis` が消えたので、`GameInput::GetVector2("Move")` にする。割り当ては新しいファイル `Parameters/Input/InputActions.json` の Move（今までと同じ WASD・矢印・左スティック） |
| ほかの入力 | 回避（Space・A）・射撃（RT・右クリック）・照準はこの md では変えない（次の md で GameInput の Action に移す） |
| Attack 3・Attack 4 | 部品の無い行（Inspector で足した物）は、前の秒（0.5・0.5・1.0）のまま3つのステップにして残す |

---

## 1. エンジンで変わったこと

| | 前（14e183b） | 今（821fedd） |
|---|---|---|
| 攻撃の中の流れ | 予備動作 → 攻撃 → 硬直 の3つ固定 | 攻撃の行ごとに **Steps** を好きな数だけ並べる。1つずつ 名前・Stage（Windup・Active・Recovery・None の目印）・Seconds・Next・On Fail |
| 部品の置き方 | 攻撃の行に部品1つ（`part`） | 攻撃の行に部品を何個でも（`parts`）。1つずつ **Runs In**（どのステップで動くか。空なら Whole Attack＝攻撃の間ずっと） |
| 待ちの部品 | フェーズに1つ（`idlePart`） | フェーズに何個でも（`idleParts`） |
| 段階に入った | `OnStage`（`context.stage` で分ける） | ステップの部品は **そのステップの OnBegin〜OnEnd**、Whole Attack の部品は **OnStep**（ステップに入るたび） |
| 時間 | `stageTime`・`stageDuration` | `stepTime`・`stepDuration`・`attackTime`（攻撃の始めから） |
| 部品からの頼み | 無し | `FinishStep()`（Next へ）・`FailStep()`（On Fail へ） |
| エンジンの部品 | 無し | **HitboxWindow**（子の Hitbox の窓をそのステップの間だけ開ける）・**PlayAnimation**（ステップに入ったらアニメを流す。Fit To Step で長さに合わせる） |
| 古い表 | ― | `windupSeconds` などは**読まれない**（移し替えは無い）。そのまま開くと、どの攻撃も既定の3ステップ・部品なしになる → パート F で表を書き直す |

ほかに、`InputManager::GetMoveAxis` が消えた（`GameInput::GetVector2("Move")` を使う）。アニメの切り替えを混ぜる **Blend Time**（Animator の既定は 0＝今まで通りすぐ切り替える）、影、ディゾルブなども入ったが、この md では使わない。

### 呼ばれる順番（Pounce の書き方に関わる所）

```
攻撃を選んだフレーム
  Whole Attack の部品の OnBegin
  → 1つ目のステップに入る：Whole Attack の部品の OnStep → そのステップの部品の OnBegin

次のフレームから毎フレーム
  時間を進める（stepTime += deltaTime）
  → Whole Attack の部品の OnUpdate → そのステップの部品の OnUpdate
  → stepTime が Seconds に届いた（か FinishStep）なら
       そのステップの部品の OnEnd → 次のステップに入る（OnStep → OnBegin）

最後のステップが終わった・怯んだ
  そのステップの部品の OnEnd → Whole Attack の部品の OnEnd
```

ステップに入るのは「前のステップの最後のフレームの終わり」なので、入ったフレームには OnUpdate は来ません。Leap の Seconds が 0.8 なら、跳ぶ動き（OnUpdate）は次のフレームから 0.8 秒ぶん来ます。

---

## パート 0：エンジンを進める

先に、今の射撃の作業（AimShoot・AimShoot2 の分）をコミットしておくと、この md の差分だけが見えて分かりやすいです。

VS を閉じてから、AL4_01 の一番上のフォルダで：

```powershell
git -C HTTEngine fetch
```

```powershell
git -C HTTEngine checkout 821fedd
```

この後、パート A〜H を全部写すまでビルドは通りません（`OnStage` が無い・`GetMoveAxis` が無い）。

---

## パート A：GroundAttackPart（PlayFitted を消す）

### GroundAttackPart.h（全部差し替え）

`AnimatorComponent.h` は Chase だけが使うので、Chase へ移します（パート B）。

```cpp
#pragma once
#include <HTTEngine/AI/AttackPart.h>


/// <summary>
/// 地面を動く敵の部品の基底
/// </summary>
class GroundAttackPart : public AttackPart {
protected:
	/// <summary>
	/// 相手への向きと距離
	/// </summary>
	/// <returns>相手がいるか</returns>
	static bool CalcToTarget(const AttackPartContext& context, Vector3& direction, float& distance);

	// directionの方へ、なめらかに向く。smoothTime 秒で残りの差が約 37% になる（0 ならすぐ向く）
	static void TurnToward(const AttackPartContext& context, const Vector3& direction, float smoothTime);

	// 横の速さ（X・Z）を書く。縦（Y）は Character Controller の重力のまま
	static void SetHorizontalVelocity(const AttackPartContext& context, const Vector3& velocity);
};
```

### GroundAttackPart.cpp（前/後）

**前**（頭の include）

```cpp
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/Math/MathUtility.h>
#include <HTTEngine/Systems/Animation/AnimationSystem.h>
```

**後**

```cpp
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/Math/MathUtility.h>
```

**前**（下の大見出しから最後まで）

```cpp
//=============================================================================
// 動き・アニメ
//=============================================================================
// ===== 横の速さを書く =====
void GroundAttackPart::SetHorizontalVelocity(const AttackPartContext& context, const Vector3& velocity) {
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		controller->velocity.x = velocity.x;
		controller->velocity.z = velocity.z;
	}
}

// ===== アニメを seconds 秒で流しきる =====
// 前の段階・前の攻撃と同じ名前のアニメが流れていると、Play は速さしか変えない（最初に戻らない）。段階の頭から流したいので Restart も呼ぶ
void GroundAttackPart::PlayFitted(const AttackPartContext& context, std::string_view clip, float seconds) {
	if (clip.empty()) {
		return; // アニメを付けない段階
	}
	const Handle<Entity> self = context.self.handle;
	AnimationSystem::Play(self, clip, false, AnimationSystem::CalcSpeedToFit(self, clip, seconds));
	AnimationSystem::Restart(self);
}
```

**後**

```cpp
//=============================================================================
// 動き
//=============================================================================
// ===== 横の速さを書く =====
void GroundAttackPart::SetHorizontalVelocity(const AttackPartContext& context, const Vector3& velocity) {
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		controller->velocity.x = velocity.x;
		controller->velocity.z = velocity.z;
	}
}
```

---

## パート B：Chase.cpp（前/後）

中身は変わりません（待ちの部品の OnBegin・OnUpdate・OnEnd は前と同じ呼ばれ方）。`AnimationClipName` を使うので、include を1行足します。

**前**

```cpp
#include <HTTEngine/Systems/Animation/AnimationSystem.h>

#include "GroundAttackPart.h"
```

**後**

```cpp
#include <HTTEngine/Components/Animation/AnimatorComponent.h>
#include <HTTEngine/Systems/Animation/AnimationSystem.h>

#include "GroundAttackPart.h"
```

---

## パート C：FaceTarget.cpp【新しいファイル】

`project/Source/Scripts/Enemy/AttackParts/FaceTarget.cpp` を作ります（VS への入れ方はパート H）。前の Pounce がかがむ間にしていた「相手の方へ向く」を、1つの部品にした物です。置いたステップの間だけ向くので、ほかの攻撃（予備動作の間だけ向く薙ぎ払いなど）にもそのまま使えます。

```cpp
#include "GroundAttackPart.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 相手の方をなめらかに向く
/// <para>Runs In で選んだステップの間だけ向き続ける（飛びかかりのかがむ間など）。Whole Attack なら攻撃の間ずっと</para>
/// </summary>
class FaceTarget : public GroundAttackPart {
public:
	void OnUpdate(const AttackPartContext& context) override;
	void Fields(ComponentUI& ui) override;

private:
	// ===== 攻撃表に出す値 =====
	float turnSmoothTime_ = 0.15f; // 相手の方へ向く速さ
};
ATTACK_PART(FaceTarget, "相手の方をなめらかに向く（Runs In のステップの間だけ）");


//=============================================================================
// 毎フレーム
//=============================================================================
void FaceTarget::OnUpdate(const AttackPartContext& context) {
	Vector3 direction = {0.0f, 0.0f, 0.0f};
	float distance = 0.0f;
	if (CalcToTarget(context, direction, distance)) {
		TurnToward(context, direction, turnSmoothTime_);
	}
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void FaceTarget::Fields(ComponentUI& ui) {
	ui.Field("Turn Smooth Time###turnSmoothTime", turnSmoothTime_, AtLeast(0.0f).Tip("相手の方へ向く速さ（秒。残りの差が約 37% になるまで。0 ならすぐ向く）"));
}
```

### 解説：エンジンの Sandbox にも FaceTarget があるが

Sandbox の FaceTarget はエンジンの見本（Sandbox のプロジェクトにだけ入っている）で、AL4_01 には入りません。こちらは GroundAttackPart の `TurnToward`（地面に平らに向く・Chase と同じ回し方）を使うので、ゲームに置きます。部品の名前は登録した所（このゲーム）の中で1つなら、エンジンの見本と同じでもぶつかりません。

---

## パート D：Pounce.cpp（全部差し替え）

```cpp
#include <format>
#include <string>

#include <HTTEngine/Components/Combat/HitboxComponent.h>
#include <HTTEngine/Components/Physics/CharacterControllerComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/MathUtility.h>
#include <HTTEngine/Systems/Combat/HitSystem.h>

#include "GroundAttackPart.h"

//=============================================================================
// 攻撃部品は他のファイル使わない（攻撃表が名前から作る）
//=============================================================================


/// <summary>
/// 飛びかかり（Runs In は Whole Attack に置く）
/// <para>着地点の当たりを攻撃の始めに作り、終わりに消す。Leap Step のステップの間、相手の所へ弧を描いて跳ぶ</para>
/// <para>着地点の当たりは、跳んだ後のステップの種類（Stage）に合わせる：跳んでいる間は予告、Active で当たる、Recovery で閉じる</para>
/// <para>かがむ・向く・アニメは、ほかの部品（FaceTarget・PlayAnimation）をステップに置く</para>
/// </summary>
class Pounce : public GroundAttackPart {
public:
	void OnBegin(const AttackPartContext& context) override;
	void OnStep(const AttackPartContext& context) override;
	void OnUpdate(const AttackPartContext& context) override;
	void OnEnd(const AttackPartContext& context, AttackPartEnd reason) override;
	void Fields(ComponentUI& ui) override;

private:
	bool IsLeapStep(const AttackPartContext& context) const; // 今が跳ぶステップか
	void StartLeap(const AttackPartContext& context);        // 跳ぶ
	void UpdateLeap(const AttackPartContext& context);       // 空中
	void RestoreGravity(const AttackPartContext& context);   // 切った重力を戻す
	Vector3 CalcLeapPosition(float elapsed) const;           // 跳んでからelapsed秒の位置

	// ===== 攻撃表に出す値 =====
	std::string leapStep_ = "Leap"; // 跳ぶステップの名前（このステップの Seconds が空中にいる秒になる）
	float leapHeight_ = 3.0f;       // 跳ぶ一番高い所
	float maxLeapDistance_ = 14.0f; // 届く距離
	uint32_t impactPrefab_ = 0;     // 着地点に置く当たり（Hitbox の Circle・Damage Source・Hitbox Telegraph を付けた Prefab）

	// ===== 実行中だけの値 =====
	GameObject impact_;                      // 着地点の当たり（OnBegin で Prefab から作り、OnEnd で消す）
	bool hasLeapt_ = false;                  // もう跳んだか
	bool isGravityOff_ = false;              // 重力を切っているか（戻し忘れないように覚える）
	bool savedUseGravity_ = true;            // 切る前の Use Gravity
	Vector3 leapStart_ = {0.0f, 0.0f, 0.0f}; // 跳んだ所（ワールド）
	Vector3 leapEnd_ = {0.0f, 0.0f, 0.0f};   // 着地点（ワールド。高さは跳んだ床と同じ）
	float leapDuration_ = 0.0f;              // 空中の秒（跳ぶステップの Seconds）
	float leapElapsed_ = 0.0f;               // 跳んでからの秒
};
ATTACK_PART(Pounce, "飛びかかり（Whole Attack に置く）。Leap Step のステップの間、相手の所へ跳ぶ。着地点の当たりを作って消す");

namespace {
constexpr float kMinLeapDistance = 0.01f; // これより近ければ、その場で跳ぶ（向きは今のまま）
} // namespace


//=============================================================================
// 始め・ステップ・毎フレーム・終わり
//=============================================================================
// ===== 始め（攻撃の始め）=====
void Pounce::OnBegin(const AttackPartContext& context) {
	hasLeapt_ = false;
	isGravityOff_ = false;
	impact_ = {};
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); // 跳ぶまではその場
	if (impactPrefab_ == 0) {
		LogManager::Warning("Pounce：Impact Prefab が選ばれていません（当たりなしで、跳ぶだけ）");
		return;
	}
	impact_ = GameObject::Instantiate(impactPrefab_, GetWorldPosition(context.self.transform));
}

// ===== ステップに入った =====
void Pounce::OnStep(const AttackPartContext& context) {
	if (IsLeapStep(context)) {
		StartLeap(context);
		return;
	}
	RestoreGravity(context); // 着地した
	// --- 着地点の当たり：跳んだ後だけ、ステップの種類に合わせる（跳ぶ前の Windup で、ボスの足元に予告を出さない）---
	if (hasLeapt_ && impact_) {
		SyncHitbox(impact_, context); // Active → 当たる（新しい攻撃の回）、Recovery・None → 閉じる
	}
}

// ===== 毎フレーム =====
void Pounce::OnUpdate(const AttackPartContext& context) {
	if (IsLeapStep(context)) {
		UpdateLeap(context);
		return;
	}
	if (hasLeapt_) {
		SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f}); // 着地の後は動かない
	}
}

// ===== 終わり（攻撃の終わり。途中で止められたときも呼ばれる）=====
void Pounce::OnEnd(const AttackPartContext& context, AttackPartEnd reason) {
	if (!hasLeapt_ && reason == AttackPartEnd::Finished) {
		LogManager::Warning(std::format("Pounce：\"{}\" という名前のステップがありません（跳ばずに終わりました）", leapStep_));
	}
	RestoreGravity(context); // 空中で怯んだら、ここから重力で落ちる
	SetHorizontalVelocity(context, {0.0f, 0.0f, 0.0f});
	if (impact_) {
		HitSystem::Deactivate(impact_.handle);
		EntityManager::Destroy(impact_.handle); // 攻撃のたびに作るので、終わったら消す
	}
	impact_ = {};
}


//=============================================================================
// 跳ぶ・空中
//=============================================================================
// ===== 今が跳ぶステップか =====
bool Pounce::IsLeapStep(const AttackPartContext& context) const { return context.stepName == leapStep_; }

// ===== 跳ぶ =====
void Pounce::StartLeap(const AttackPartContext& context) {
	hasLeapt_ = true;

	// --- 着地点 ---
	leapStart_ = GetWorldPosition(context.self.transform);
	Vector3 direction = MathUtility::YawToDirection(GetEulerAngles(context.self.transform).y); // 相手が居ない・真上に居るときは前へ
	float distance = 0.0f;
	CalcToTarget(context, direction, distance);
	distance = (std::min)(distance, maxLeapDistance_);
	leapEnd_ = leapStart_ + direction * distance;

	// --- 空中の秒：跳ぶステップの長さ（ステップに入った次のフレームから、時間が来るフレームまで）---
	leapDuration_ = context.stepDuration;
	leapElapsed_ = 0.0f;

	// --- 着地点の向きへぴったり向く（空中では回らない）---
	if (distance > kMinLeapDistance) {
		SetEulerAngles(context.self.transform, {0.0f, MathUtility::DirectionToYaw(direction), 0.0f});
	}

	// --- 予告：着地点の当たりを動かして、空中の間 Warning（Just Lead Time 秒前から、ジャスト判定の範囲が有効）---
	if (impact_) {
		impact_.transform.translation = leapEnd_; // 一番上の Entity なので、translation がそのままワールドの位置
		if (HitboxComponent* hitbox = impact_.GetComponent<HitboxComponent>()) {
			hitbox->instigator = EntityManager::RefOf(context.self.handle); // 撃った本人＝この敵（敵とその子には当たらない・知らせが敵に届く）
		}
		HitSystem::Warn(impact_.handle, leapDuration_);
	}

	// --- 重力を切る（縦もこの部品が書く）---
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		savedUseGravity_ = controller->useGravity;
		controller->useGravity = false;
		isGravityOff_ = true;
	}
}

// ===== 空中 =====
void Pounce::UpdateLeap(const AttackPartContext& context) {
	CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>();
	if (controller == nullptr || context.deltaTime <= 0.0f) {
		return;
	}
	const float next = (std::min)(leapElapsed_ + context.deltaTime, leapDuration_);
	controller->velocity = (CalcLeapPosition(next) - CalcLeapPosition(leapElapsed_)) / context.deltaTime;
	leapElapsed_ = next;
}

// ===== 跳んでから elapsed 秒の位置 =====
Vector3 Pounce::CalcLeapPosition(float elapsed) const {
	const float s = (leapDuration_ > 0.0f) ? (std::min)(elapsed / leapDuration_, 1.0f) : 1.0f;
	Vector3 position = Lerp(leapStart_, leapEnd_, s);
	position.y += 4.0f * leapHeight_ * s * (1.0f - s);
	return position;
}

// ===== 切った重力を戻す =====
void Pounce::RestoreGravity(const AttackPartContext& context) {
	if (!isGravityOff_) {
		return;
	}
	if (CharacterControllerComponent* controller = context.self.GetComponent<CharacterControllerComponent>()) {
		controller->useGravity = savedUseGravity_;
	}
	isGravityOff_ = false;
}


//=============================================================================
// 攻撃表に出す値
//=============================================================================
void Pounce::Fields(ComponentUI& ui) {
	ui.Field("Leap Step###leapStep", leapStep_, Tip("跳ぶステップの名前（このステップの Seconds が空中にいる秒になる）"));
	ui.Field("Leap Height###leapHeight", leapHeight_, AtLeast(0.0f).Tip("跳ぶ一番高い所"));
	ui.Field("Max Leap Distance###maxLeapDistance", maxLeapDistance_, AtLeast(0.0f).Tip("届く距離"));
	ui.AssetField("Impact Prefab###impactPrefab", impactPrefab_, AssetType::Prefab, Tip("着地点に置く当たり（Hitbox の Circle・Damage Source・Hitbox Telegraph を付けた Prefab）"));
}
```

### 前の Pounce から変わった所

| 前 | 今 |
|---|---|
| `OnStage` で 予備動作・攻撃・硬直 を分けた | `OnStep` で「Leap Step の名前か」と、跳んだ後は Stage（`SyncHitbox`）で分ける |
| 予備動作の途中（かがむ秒が過ぎたフレーム）に跳んだ。空中の秒は `stageDuration - stageTime + deltaTime` で出していた | Leap ステップに入ったときに跳ぶ。空中の秒は `stepDuration` そのまま |
| かがむ間に向く（Turn Smooth Time） | Crouch ステップに置いた FaceTarget |
| アニメ4つ（Crouch・Leap・Active・Recovery Clip）を流した | 4つのステップに置いた PlayAnimation（Fit To Step） |
| Leap Seconds | 消した（Leap ステップの Seconds） |

### 解説：跳ぶステップを名前で選ぶ理由

Crouch も Leap も「予備動作」なので、Stage（Windup）では見分けられません。エンジンの HitboxWindow が子の名前（Child）で Hitbox を選ぶのと同じく、ステップは名前で選びます。名前を間違えると跳ばずに終わるので、そのときはログに警告を出します（`OnEnd` の頭）。

`context.stepName` は `std::string_view`、`leapStep_` は `std::string` です。`==` でそのまま中身（文字）を比べられます（`std::string` は `std::string_view` に変わってから比べられる）。

### 解説：着地点の当たりを「跳んだ後だけ」Stage に合わせる理由

`SyncHitbox` は Windup なら予告にするので、Crouch（Windup）でも呼ぶと、跳ぶ前に**ボスの足元**に予告が出てしまいます（着地点はまだ決まっていない）。そこで、予告は StartLeap が着地点へ動かしてから自分で出し（`HitSystem::Warn`）、`SyncHitbox` は跳んだ後のステップ（Land → 当たる、Recovery → 閉じる）だけで呼びます。

---

## パート E：StationaryAttack.cpp を消す

しっぽの薙ぎ払いは、エンジンの部品だけで同じ動きになります（パート F の表）。

| 前の StationaryAttack がしていたこと | 今 |
|---|---|
| 段階ごとにアニメを長さに合わせて流す | PlayAnimation（Fit To Step）を Windup・Active・Recovery に1つずつ |
| Hitbox の窓を段階に合わせる（予告 → 当たる → 閉じる） | HitboxWindow を Windup（Window：Warning）と Active（Window：Active）に1つずつ。ステップが終わると閉じる |
| 怯んだら窓を閉じる | HitboxWindow の OnEnd が閉じる（途中で止められても呼ばれる） |
| Hitbox の Instigator を Boss にする | シーンで Tail Sweep Hitbox の Instigator に Boss を選ぶ（パート I） |
| 段階に入るたびに止まる | Chase の OnEnd（攻撃を選ぶ前に必ず来る）が止めている |
| 予備動作の間に向く（Face Target In Windup） | 使っていなかった（false）。向かせたくなったら FaceTarget を Windup に置く |

VS のソリューションエクスプローラーで `StationaryAttack.cpp` を右クリック →「削除」→「削除」（ファイルも消す）。

---

## パート F：攻撃表 Boss.attacktable（全部差し替え）

`project/Resources/attackTable/Boss.attacktable` を下の中身にします（VS かメモ帳で開いて全部置き換える）。エンジンを進めた後のエディタで開くと、前の秒と部品の値は読まれずに消えるので、**エディタで開く前に**置き換えてください。

前と同じ値を、新しい形に並べ直しただけです（`sampleAnimation` はエンジンが読まなくなったので消しています。クリップの候補は、シーンの Boss の Animator から出ます）。

| 攻撃 | ステップ（Stage・Seconds） | 部品（Runs In） |
|---|---|---|
| Pounce | Crouch（Windup 0.4）→ Leap（Windup 0.8）→ Land（Active 0.1）→ Recovery（Recovery 1.0） | Pounce（Whole Attack）、FaceTarget（Crouch）、PlayAnimation ×4（各ステップ） |
| Tail Sweep | Windup（0.9）→ Active（0.3）→ Recovery（0.8） | PlayAnimation ×3、HitboxWindow（Windup：Warning、Active：Active） |
| Attack 3・4 | Windup（0.5）→ Active（0.5）→ Recovery（1.0） | なし（前と同じ） |

部品の値のキーは、ゲームの部品は `###` の後ろ（`leapStep` など）、エンジンの部品はラベルそのまま（`Clip`・`Fit To Step` など。エンジンの方に `###` が無いため）です。

```json
{
	"settings": {
		"maxRepeat": 2
	},
	"phases": [
		{
			"name": "Phase 1",
			"minIdleSeconds": 0.8,
			"idleParts": [
				{
					"name": "Chase",
					"fields": {
						"moveSpeed": 5.0,
						"stopDistance": 5.0,
						"resumeMargin": 0.5,
						"turnSmoothTime": 0.3,
						"idleClip": "Idle",
						"walkClip": "Walk",
						"walkAnimSpeed": 1.0
					}
				}
			]
		}
	],
	"attacks": [
		{
			"name": "Pounce",
			"weight": 1.0,
			"minDistance": 6.0,
			"maxDistance": 0.0,
			"cooldown": 3.0,
			"phase0": true,
			"parts": [
				{
					"name": "Pounce",
					"step": "",
					"fields": {
						"leapStep": "Leap",
						"leapHeight": 3.0,
						"maxLeapDistance": 14.0,
						"impactPrefab": "resources/prefabs/PounceImpact.prefab"
					}
				},
				{
					"name": "FaceTarget",
					"step": "Crouch",
					"fields": {
						"turnSmoothTime": 0.15
					}
				},
				{
					"name": "PlayAnimation",
					"step": "Crouch",
					"fields": {
						"Clip": "Pounce_Windup",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				},
				{
					"name": "PlayAnimation",
					"step": "Leap",
					"fields": {
						"Clip": "Pounce_Leap",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				},
				{
					"name": "PlayAnimation",
					"step": "Land",
					"fields": {
						"Clip": "Pounce_Active",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				},
				{
					"name": "PlayAnimation",
					"step": "Recovery",
					"fields": {
						"Clip": "Pounce_Recovery",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				}
			],
			"steps": [
				{
					"name": "Crouch",
					"stage": "Windup",
					"seconds": 0.4,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Leap",
					"stage": "Windup",
					"seconds": 0.8,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Land",
					"stage": "Active",
					"seconds": 0.1,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Recovery",
					"stage": "Recovery",
					"seconds": 1.0,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				}
			]
		},
		{
			"name": "Tail Sweep",
			"weight": 1.0,
			"minDistance": 0.0,
			"maxDistance": 7.0,
			"cooldown": 2.0,
			"phase0": true,
			"parts": [
				{
					"name": "PlayAnimation",
					"step": "Windup",
					"fields": {
						"Clip": "TailSweep_Windup",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				},
				{
					"name": "HitboxWindow",
					"step": "Windup",
					"fields": {
						"Child": "Tail Sweep Hitbox",
						"Window": "Warning"
					}
				},
				{
					"name": "PlayAnimation",
					"step": "Active",
					"fields": {
						"Clip": "TailSweep_Active",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				},
				{
					"name": "HitboxWindow",
					"step": "Active",
					"fields": {
						"Child": "Tail Sweep Hitbox",
						"Window": "Active"
					}
				},
				{
					"name": "PlayAnimation",
					"step": "Recovery",
					"fields": {
						"Clip": "TailSweep_Recovery",
						"Loop": false,
						"Fit To Step": true,
						"Speed": 1.0,
						"Override Blend Time": false,
						"Blend Time": 0.1
					}
				}
			],
			"steps": [
				{
					"name": "Windup",
					"stage": "Windup",
					"seconds": 0.9,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Active",
					"stage": "Active",
					"seconds": 0.3,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Recovery",
					"stage": "Recovery",
					"seconds": 0.8,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				}
			]
		},
		{
			"name": "Attack 3",
			"weight": 1.0,
			"minDistance": 0.0,
			"maxDistance": 0.0,
			"cooldown": 0.0,
			"phase0": true,
			"parts": [],
			"steps": [
				{
					"name": "Windup",
					"stage": "Windup",
					"seconds": 0.5,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Active",
					"stage": "Active",
					"seconds": 0.5,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Recovery",
					"stage": "Recovery",
					"seconds": 1.0,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				}
			]
		},
		{
			"name": "Attack 4",
			"weight": 1.0,
			"minDistance": 0.0,
			"maxDistance": 0.0,
			"cooldown": 0.0,
			"phase0": true,
			"parts": [],
			"steps": [
				{
					"name": "Windup",
					"stage": "Windup",
					"seconds": 0.5,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Active",
					"stage": "Active",
					"seconds": 0.5,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				},
				{
					"name": "Recovery",
					"stage": "Recovery",
					"seconds": 1.0,
					"next": {
						"jump": "Next",
						"step": ""
					},
					"fail": {
						"jump": "End",
						"step": ""
					}
				}
			]
		}
	]
}
```

`Boss.attacktable.bak`（git に入っていない、前の形の写し）は、エディタの保存で作られた物です。要らなければ消してかまいません。

---

## パート G：移動の入力を GameInput にする

### G-1. `project/Parameters/Input/InputActions.json`【新しいファイル・新しいフォルダ】

ゲームの操作の割り当て（チームで1つ・git に入れる）。今は Move だけです。中身は今までの `GetMoveAxis` と同じ（WASD・矢印キー・左スティック。斜めでも長さ1まで＝`clampLength`）。

```json
{
    "version": 1,
    "actions": [
        {
            "name": "Move",
            "label": "移動",
            "group": "動き",
            "context": "Gameplay",
            "tooltip": "プレイヤーを歩かせる（W・スティックの上＝画面の奥）",
            "type": "Vector2",
            "clampLength": true,
            "bindings": [
                "Key.W:+Y",
                "Key.Up:+Y",
                "Key.S:-Y",
                "Key.Down:-Y",
                "Key.A:-X",
                "Key.Left:-X",
                "Key.D",
                "Key.Right",
                "Pad.LeftStickX",
                "Pad.LeftStickY:+Y"
            ]
        }
    ]
}
```

後で直すときは、エディタの **Settings → Project → Input** で直して Save します（このファイルに書かれる）。

### G-2. PlayerController.cpp（前/後）

`CalcMoveDirection` の1行目。`GameInput` は `Script.h` に入っているので、include は要りません（`InputManager.h` は回避のボタンでまだ使うので残す）。

**前**

```cpp
	const Vector2 input = InputManager::GetMoveAxis();
```

**後**

```cpp
	const Vector2 input = GameInput::GetVector2("Move"); // WASD・矢印キー・左スティック（割り当ては Parameters/Input/InputActions.json）
```

### G-3. `.gitignore`（前/後）

遊ぶ人がキーコンフィグで変えた割り当ては `project/UserData/` に保存されます（人ごとの物なので git に入れない）。

**前**

```
# エディタだけの人ごとの設定（Keymap・Scene ビューのカメラ・前回開いたシーン）。git に入れると、人ごとに違う値でぶつかる
/project/Parameters/Editor/
```

**後**

```
# エディタだけの人ごとの設定（Keymap・Scene ビューのカメラ・前回開いたシーン）。git に入れると、人ごとに違う値でぶつかる
/project/Parameters/Editor/

# 遊ぶ人のデータ（キーコンフィグで変えた割り当てなど。人ごと。エンジンの UserDataPath.h）
/project/UserData/
```

---

## パート H：VS のプロジェクト

1. `StationaryAttack.cpp` を消す（パート E）
2. `Source/Scripts/Enemy/AttackParts/` に `FaceTarget.cpp` を作り（パート C）、ソリューションエクスプローラーの AttackParts のフィルターに「既存の項目を追加」で入れる（入れ忘れると、攻撃表の部品の一覧に FaceTarget が出ず、表を読んだときに知らない部品の警告が出る）

ここまででビルドが通ります（Debug・Development・Release）。

---

## パート I：エディタでの作業

### I-1. Tail Sweep Hitbox の撃った本人

1. GameScene の Hierarchy で Boss の子の **Tail Sweep Hitbox** を選ぶ
2. Inspector の Hitbox → **Instigator** に **Boss** を選ぶ
3. シーンを保存

これが空だと、撃った本人が Tail Sweep Hitbox 自身になり、当たりの知らせ（`OnHitDealt`）やジャストの「誰の攻撃か」がボスになりません（当たる・当たらないは変わらない）。

### I-2. 攻撃表を見る

Project で `resources/attackTable/Boss.attacktable` を選ぶと、Inspector に攻撃の行ごとの **Steps** と **Parts**（Runs In）が出ます。Play 中は Attack Table ウィンドウで今の攻撃とステップの名前が見えます。

---

## J. 確かめたこと

作業用コピー（本物とは別のフォルダ）で、エンジンを 821fedd にして、この md の通りに直して：

- Debug・Development・Release のビルドが通る（ゲームの警告は、前からある PlayerSettings.cpp の C4244 だけ）
- Release で GameScene を動かして、ボスの攻撃表の流れをログで見た：
  - Pounce：Crouch（0.4）→ Leap（0.8）→ Land（0.1）→ Recovery（1.0）の順に進む。届く距離 14 m で着地し、台地の外なら重力が戻って落ちる
  - プレイヤーを近く（-8, 3.2, 0）に置いたとき、着地点の当たり（PounceImpact）が当たり、撃った本人は Boss
  - Tail Sweep：Windup → Active → Recovery で当たり、撃った本人は Boss（I-1 をした後）
  - 攻撃表・部品の値の読み込みで警告が出ない
- 移動（Move）の Action が読まれる（ログ：`[GameInput] Action: 1 個`）

## 確かめていないこと

- 本物のキー・パッドで歩くこと（ログで Action が読めたことだけ）
- エディタの Inspector で表を開いた見た目、保存し直した後の並び（エディタで保存すると、キーの並びが少し変わる）
- 空中で怯んだとき（OnEnd で重力が戻ること）

## 後で

- 回避・射撃・照準の入力を GameInput の Action に移す（次の md。そうすると、撃つボタンを左クリックにするかは割り当てを変えるだけになる）
- ジャスト反撃（Docs/JustCounter.md。エンジンに頼んだ3つは、この 821fedd でそろった）
- Attack 3・Attack 4 は部品が無いので、選ばれると 2 秒立ち止まるだけ（前と同じ）。使わないなら Weight を 0 にするか消す
