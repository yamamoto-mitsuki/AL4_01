参考：
- HTTEngine `Docs/Reference.md`（Timeline・Camera の章）／`HTTEngine/Systems/Animation/TimelineSystem.h`（PlayLayer・GetStatus）／`HTTEngine/Timeline/Camera/TimelineCameraTrack.h`
- Unity Timeline（PlayableDirector・Signal）：https://docs.unity3d.com/Packages/com.unity.timeline@1.8/manual/index.html
- magic_enum（enum_cast）：https://github.com/Neargye/magic_enum

# ボスの登場の演出と、平らなステージ（GameScene）

期限（12/9 10:00）に合わせて、**やることを2つだけ**にした。

1. **ステージ**：仮の台（Boss Plateau）・坂（Boss Slope）・西の壁2枚を消し、平らな床 1 枚（34m 四方）と、見えない壁 4 枚にする。床の外へ出られなくなる。
2. **ボスの登場の演出**：始めはボスが寝ている → 起きる（驚き顔）→ 吠える（怒り顔・揺れ・パッドの振動）→ カメラがプレイヤーへ戻る → 戦い開始。全部で 6.5 秒。

やらないこと（後で）：演出を飛ばすボタン・床の見た目（壁の見た目・端の飾り）・タイトルの仮のロゴ。

---

## 決めたこと（理由）

| 何を | どこに | 理由 |
|---|---|---|
| 演出の中身（カメラ・揺れ・振動・いつ起きるか） | `resources/timelines/BossIntro.timeline`（エンジンの Timeline） | 時間に沿った演出はデータに書く。秒を変えるのにビルドが要らず、Timeline ウィンドウで見ながら直せる |
| いつ流すか・終わったら戦いを始める | `BattleDirector`（Intro の段階を足す） | ボス戦の流れ（始め → 勝ち負け → 結果）はもう BattleDirector の責任。始めもここに足すだけ |
| ボスのアニメ・顔を変える | `BossCat::OnTimelineEvent` | ボスの体はもう BossCat の責任。Timeline は「Face を Angry に」と言うだけで、顔のマスの計算は BossCat が持つ |
| 演出の間に止める | `PlayerController::SetControlEnabled`・`AttackTableSystem::SetEnabled` | どちらも前に作った入口（勝ち負け・チュートリアルで使っている）をそのまま使う |
| カメラ | シーンに `Intro Camera`（Priority -10）を置き、Timeline の Camera トラックで写す | 普段は Priority が低いので選ばれない。Timeline が終わると Exit の Ease で通常のカメラへ戻る（戻る秒も Timeline の長さに入るので、戻りきってから戦いが始まる） |

エンジンは変えない（Timeline の Camera・Event・Tween・Camera Shake・Vibration トラックで全部足りた）。

---

## パート A：BossCat（顔の始めの値・Timeline のイベント）

### A-1 `BossCat.h`

include を1つ足す。

```cpp
// 前
#include <HTTEngine/Components/Gameplay/AttackTableComponent.h>
#include <HTTEngine/ECS/Script.h>
```
```cpp
// 後
#include <HTTEngine/Components/Gameplay/AttackTableComponent.h>
#include <HTTEngine/Core/EnumTips.h>
#include <HTTEngine/ECS/Script.h>
```

`enum class BossFace { ... };` のすぐ下に足す（Inspector の選択肢の説明）。

```cpp
// 選択肢ごとの説明（Inspector の Start Face で、選択肢にマウスを乗せると出る）
constexpr auto EnumTips(BossFace) {
	using enum BossFace;
	return MakeEnumTips<BossFace>({
	    {Normal, "普通（半目）"},
	    {Angry, "怒り"},
	    {Sleep, "寝る（登場の演出の始め）"},
	    {Surprised, "驚き"},
	    {MouthOpen, "口を開ける"},
	    {Hurt, "当たった"},
	    {Dizzy, "目が回る"},
	    {Happy, "うれしい"},
	});
}
```

クラスの説明と public を差し替える。

```cpp
// 前
/// <summary>
/// ボスの猫の体
/// </summary>
class BossCat : public Script {
public:
	void Start() override;
	void Update() override;
	void OnHitTaken(const HitInfo& hit) override; // 攻撃を受けた（怯む種類なら怯む）
	void Fields(ComponentUI& ui) override;
```
```cpp
// 後
/// <summary>
/// ボスの猫の体
/// <para>登場の演出（Timeline）からは、イベントでアニメと顔を変える（OnTimelineEvent）</para>
/// </summary>
class BossCat : public Script {
public:
	void Start() override;
	void Update() override;
	void OnHitTaken(const HitInfo& hit) override;               // 攻撃を受けた（怯む種類なら怯む）
	void OnTimelineEvent(const TimelineEvent& event) override; // 登場の演出のイベント（Animation・AnimationLoop・Face）
	void Fields(ComponentUI& ui) override;
```

Inspector の値に1行足す。

```cpp
// 前
	float staggerSeconds_ = 1.5f; // 怯む秒
```
```cpp
// 後
	float staggerSeconds_ = 1.5f; // 怯む秒
	BossFace startFace_ = BossFace::Normal; // 始めの顔（ボス戦は登場の演出で寝ているので Sleep）
```

### A-2 `BossCat.cpp`

include を差し替える。

```cpp
// 前
#include <string_view>

#include <HTTEngine/Combat/DamageTypes.h>
#include <HTTEngine/Components/Rendering3D/ModelRendererComponent.h>
#include <HTTEngine/Systems/Animation/AnimationSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
```
```cpp
// 後
#include <format>
#include <string_view>

#include <externals/magic_enum/magic_enum.hpp>

#include <HTTEngine/Combat/DamageTypes.h>
#include <HTTEngine/Components/Rendering3D/ModelRendererComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Systems/Animation/AnimationSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
```

無名 namespace の最後（`kFaceCellHeight` の下、`} // namespace` の前）に足す。

```cpp
// --- Timeline のイベントの名前（登場の演出の .timeline の Event トラックに書く）---
constexpr std::string_view kEventAnimation = "Animation";         // Value のアニメを1回流す（WakeUp・PhaseChange など）
constexpr std::string_view kEventAnimationLoop = "AnimationLoop"; // Value のアニメを繰り返す（Sleep・Idle など）
constexpr std::string_view kEventFace = "Face";                   // Value の顔にする（BossFace の名前：Sleep・Surprised・Angry など）
constexpr float kEventBlendTime = 0.2f;                           // イベントでアニメを変えるときの混ぜる秒
```

Start を差し替える。

```cpp
// 前
void BossCat::Start() { SetFace(BossFace::Normal); }
```
```cpp
// 後
void BossCat::Start() { SetFace(startFace_); }
```

「Inspector に出す・保存する値」の大見出しの**前**に、登場の演出の部分を足し、Fields に1行足す。

```cpp
//=============================================================================
// 登場の演出（Timeline のイベント）
//=============================================================================
// ===== イベントの名前で、アニメ・顔を変える =====
// いつ・どれにするかは .timeline に書く（ここは「言われた物にする」だけ）。攻撃表が動き出した後は、攻撃表の状態の方が勝つ
void BossCat::OnTimelineEvent(const TimelineEvent& event) {
	const Handle<Entity> self = gameObject.handle;
	if (event.name == kEventAnimation || event.name == kEventAnimationLoop) {
		const bool isLoop = (event.name == kEventAnimationLoop);
		if (!AnimationSystem::Play(self, event.value, isLoop, 1.0f, kEventBlendTime)) {
			LogManager::Warning(std::format("BossCat：アニメを流せません: {}", event.value));
			return;
		}
		AnimationSystem::Restart(self, kEventBlendTime); // 同じアニメでも最初から
		return;
	}
	if (event.name == kEventFace) {
		// magic_enum::enum_cast：enum の名前の文字から値にする（名前が違えば空の optional）
		if (const std::optional<BossFace> face = magic_enum::enum_cast<BossFace>(event.value)) {
			SetFace(*face);
		} else {
			LogManager::Warning(std::format("BossCat：知らない顔の名前です: {}", event.value));
		}
	}
}
```

```cpp
// Fields の最後に足す
	ui.Field("Start Face###startFace", startFace_, Tip("始めの顔。ボス戦は登場の演出で寝ているので Sleep（攻撃表が動き出したら、状態ごとの顔になる）"));
```

> **magic_enum の解説**：エンジンが持っている外部ライブラリ（`PlayerSettings.cpp` でも使っている）。`magic_enum::enum_cast<BossFace>("Angry")` は、enum の**宣言に書いた名前の文字**から値を作る（無い名前なら空の `std::optional`）。`switch` で文字を1つずつ比べる表を書かずに済み、顔を足しても直す所が enum だけになる。

> **顔について**：`BossCat::Update` は、攻撃表が動いていない間は早く return する。だから演出の間は Timeline のイベントで変えた顔のまま、戦いが始まると状態ごとの顔（Selecting なら Normal）に替わる。

---

## パート B：BattleDirector（Intro の段階）

### B-1 `BattleDirector.h`

```cpp
// 前
#pragma once
#include <string>
```
```cpp
// 後
#pragma once
#include <cstdint>
#include <string>
```

大見出しのコメント：`ボス戦の流れ（勝ち負けを決める → …` を `ボス戦の流れ（登場の演出 → 勝ち負けを決める → 終わりの演出 → 画面を出す）` にする。

```cpp
// 前
enum class BattlePhase {
	Fighting,  // 戦っている（勝ち負けを見る）
```
```cpp
// 後
enum class BattlePhase {
	Intro,     // 登場の演出（Timeline を流している。プレイヤーの操作とボスの攻撃は止めている）
	Fighting,  // 戦っている（勝ち負けを見る）
```

クラスの説明の `<para>Player と Boss の Health を見て…` の**上**に1行足す。

```cpp
/// <para>始め：Intro Timeline を自分の上で流す（カメラ・揺れ・ボスのアニメは .timeline に書く）。流し終わったら、プレイヤーの操作とボスの攻撃表を動かす</para>
```

```cpp
// 前
public:
	void Update() override;
	void OnDisable() override; // スローの途中で消えたら、速さを戻す
	void Fields(ComponentUI& ui) override;

	BattleResult GetResult() const { return result_; }
	BattlePhase GetPhase() const { return phase_; }

private:
```
```cpp
// 後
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

```

```cpp
// 前
	GameObject boss_;                         // ボス（Health を見る。倒れたらクリア）
```
```cpp
// 後
	GameObject boss_;                         // ボス（Health を見る。倒れたらクリア。攻撃表は戦いを始めるときに動かす）
	uint32_t introTimeline_ = 0;              // 登場の演出の .timeline（自分の上で流す。トラックの対象はシーンの一番上からのパス。選ばなければ、すぐ戦う）
```

```cpp
// 前
	BattlePhase phase_ = BattlePhase::Fighting; // 今の段階
```
```cpp
// 後
	BattlePhase phase_ = BattlePhase::Intro;    // 今の段階
```

### B-2 `BattleDirector.cpp`

```cpp
// 前
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Time/EngineTime.h>
```
```cpp
// 後
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Systems/Animation/TimelineSystem.h>
#include <HTTEngine/Systems/Gameplay/AttackTableSystem.h>
#include <HTTEngine/Time/EngineTime.h>
```

無名 namespace の後、「更新」の大見出しの**前**に足す。

```cpp
//=============================================================================
// 登場の演出
//=============================================================================
// ===== 始め：操作と攻撃を止めて、演出を流す =====
void BattleDirector::Start() {
	// --- 演出の間は、プレイヤーは動かず（照準も消える）、ボスは攻撃しない ---
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(false);
	}
	AttackTableSystem::SetEnabled(boss_.handle, false);

	// --- 流す（選んでいない・読めないなら、すぐ戦う）---
	// Script の層で流す：Timeline Component を置かずに、この Script が「いつ流すか」を決める
	TimelinePlaySettings settings;
	settings.timeline = introTimeline_;
	if (introTimeline_ == 0 || !TimelineSystem::PlayLayer(gameObject.handle, TimelineLayer::Script, settings)) {
		StartFighting();
	}
}

// ===== 演出が終わったか見る（カメラが戻りきったら終わり。Exit の Ease の秒も Timeline の長さに入る）=====
void BattleDirector::UpdateIntro() {
	const TimelineStatus status = TimelineSystem::GetStatus(gameObject.handle, TimelineLayer::Script);
	if (status.state == TimelinePlayState::Playing || status.state == TimelinePlayState::Paused) {
		return;
	}
	StartFighting();
}

// ===== 戦いを始める =====
void BattleDirector::StartFighting() {
	phase_ = BattlePhase::Fighting;
	if (PlayerController* controller = player_.GetComponent<PlayerController>()) {
		controller->SetControlEnabled(true);
	}
	AttackTableSystem::SetEnabled(boss_.handle, true);
}


```

Update の switch の先頭に足す。

```cpp
// 前
	switch (phase_) {
	case BattlePhase::Fighting:
```
```cpp
// 後
	switch (phase_) {
	case BattlePhase::Intro:
		UpdateIntro();
		break;
	case BattlePhase::Fighting:
```

Fields：Boss の行を差し替え、下に Intro を足す。

```cpp
// 前
	ui.Field("Boss###boss", boss_, Tip("ボス（Health を見る。倒れたらクリア）"));
```
```cpp
// 後
	ui.Field("Boss###boss", boss_, Tip("ボス（Health を見る。倒れたらクリア）。攻撃表は登場の演出の後に動かす"));
	ui.Separator("Intro");
	ui.AssetField("Intro Timeline###introTimeline", introTimeline_, AssetType::Timeline, Tip("登場の演出（.timeline）。この Entity の上で流し、終わったら戦いを始める。トラックの対象は / で始まるシーンの一番上からのパス（/Boss など）。選ばなければ、すぐ戦う"));
```

> **解説：Timeline の「層」**：`TimelineSystem::PlayLayer(owner, TimelineLayer::Script, …)` は、Timeline Component を置かずにコードから流す入口。Component の再生・UI の再生と層が分かれているので、同じ Entity で別の Timeline が流れていてもぶつからない。終わったかは `GetStatus(owner, TimelineLayer::Script)` の `state` で見る（Loop でなければ最後に `Finished`）。Time Mode は Game なので、ポーズ中は演出も止まる。

---

## パート C：`resources/timelines/BossIntro.timeline`（新しいファイル）

Project ウィンドウの Create → Timeline で作り、Timeline ウィンドウで下の表のとおりに置く（または、このファイルをそのまま `project/Resources/timelines/BossIntro.timeline` に作る）。

| 秒 | トラック | 中身 |
|---|---|---|
| 0.0〜5.5 | Camera（Target 空） | `/Intro Camera` を写す。Exit＝Ease・Exit Time 1.0（→ 6.5 秒でプレイヤーのカメラに戻りきる） |
| 0.0〜5.5 | Tween（`/Intro Camera` の Transform.translation） | (-6, 2, 6) → (-4, 1.5, 3.5)。ゆっくり寄る |
| 1.5 | Event（Target `/Boss`） | Face=Surprised、Animation=WakeUp（1.5 秒） |
| 3.0 | Event | Face=Angry、Animation=PhaseChange（3 秒。吠える代わり） |
| 3.4 | Camera Shake | Strength 0.5 |
| 3.4〜4.0 | Vibration | Left 0.8・Right 0.4・Fade Out 0.4 |
| 5.8 | Event | AnimationLoop=Idle |

```json
{
	"settings": {
		"length": 6.5
	},
	"tracks": [
		{
			"type": "TimelineCameraTrack",
			"settings": {
				"name": "登場のカメラ",
				"target": "",
				"isMuted": false
			},
			"clips": [
				{
					"start": 0.0,
					"duration": 5.5,
					"blendIn": 0.0,
					"blendEase": "InOutCubic",
					"exit": "Ease",
					"exitTime": 1.0,
					"exitEase": "InOutCubic",
					"camera": "/Intro Camera"
				}
			]
		},
		{
			"type": "TimelineTweenTrack",
			"settings": {
				"name": "カメラを寄せる",
				"target": "/Intro Camera",
				"isMuted": false,
				"component": "Transform",
				"property": "translation"
			},
			"clips": [
				{
					"start": 0.0,
					"duration": 5.5,
					"from": {"mode": "Value", "value": [-6.0, 2.0, 6.0, 0.0]},
					"to": {"mode": "Value", "value": [-4.0, 1.5, 3.5, 0.0]}
				}
			]
		},
		{
			"type": "TimelineEventTrack",
			"settings": {
				"name": "ボスのアニメと顔",
				"target": "/Boss",
				"isMuted": false
			},
			"clips": [
				{"start": 1.5, "name": "Face", "value": "Surprised"},
				{"start": 1.5, "name": "Animation", "value": "WakeUp"},
				{"start": 3.0, "name": "Face", "value": "Angry"},
				{"start": 3.0, "name": "Animation", "value": "PhaseChange"},
				{"start": 5.8, "name": "AnimationLoop", "value": "Idle"}
			]
		},
		{
			"type": "TimelineCameraShakeTrack",
			"settings": {
				"name": "Camera Shake",
				"target": "",
				"isMuted": false
			},
			"clips": [
				{"start": 3.4, "strength": 0.5, "useDirection": false, "direction": [1.0, 0.0, 0.0]}
			]
		},
		{
			"type": "TimelineVibrationTrack",
			"settings": {
				"name": "パッドの振動",
				"target": "",
				"isMuted": false,
				"gamepad": 0
			},
			"clips": [
				{"start": 3.4, "duration": 0.6, "left": 0.8, "right": 0.4, "fadeIn": 0.0, "fadeOut": 0.4}
			]
		}
	]
}
```

---

## パート D：GameScene（エディタで）

### D-1 ステージを平らにする
1. **消す**：`Boss Plateau`・`Boss Slope`・`Boss Wall W (+Z)`・`Boss Wall W (-Z)`。
2. **Ground**：Scale を (34, 1, 34)（床の端が壁の外側にそろう）。
3. **壁の名前と位置**（Collider だけ。見えない壁。Bullet Blocker はそのまま）：

| 名前（変える） | Position | Collider Size |
|---|---|---|
| `Boss Wall N` → `Stage Wall N` | (0, 2, 16.5) | (34, 4, 1) |
| `Boss Wall S` → `Stage Wall S` | (0, 2, -16.5) | (34, 4, 1) |
| `Boss Wall E` → `Stage Wall E` | (16.5, 2, 0) | (1, 4, 34) |
| （新しく）`Stage Wall W` | (-16.5, 2, 0) | (1, 4, 34)。`Stage Wall E` を複製して直すと早い |

4. **Player**：Position (-12, 0, 0)。
5. **Boss**：Position (6, **0**, 0)（台が無くなったので床へ）。

### D-2 ボスを寝かせておく
- Boss の **Animator**：Clip を `Sleep`（Loop・Play On Start はそのまま）。
- Boss の **Attack Table**：Enabled を外す（BattleDirector が演出の後に入れる。チュートリアルと同じ）。
- Boss の **BossCat**：Start Face を `Sleep`。

### D-3 登場のカメラ
新しい Entity `Intro Camera`（一番上。親なし）：
- Transform：Position (-6, 2, 6)（Timeline が動かすので、ここは始めの位置）
- **Camera**：Fov Y 50・Priority **-10**（普段は選ばれない）・Time Mode Game
- **Camera Look At**：Target＝Boss・Offset (0, 3, 0)・Screen Position (0, 0)・Smooth Time 0

> Entity は**有効のまま**にする（Counter Camera のように無効で隠す形にはしない）。普段写らないのは Priority が低いから。カメラの系は無効な Entity を飛ばす所があるので、有効にしておけば Camera Look At も確かに動く。

### D-4 Battle
- `Battle` の **BattleDirector**：Intro Timeline に `BossIntro.timeline` をドラッグ。

---

## パート E：ステージのモデル（2026-12-08 に直接入れた）

世界観は**家の中（リビング）**。ボスのネコ（高さ約 4.9m）を本物のネコとすると約 15 倍なので、家具も約 15 倍で作り、プレイヤーは小人の大きさになる。

`project/Resources/Model/Stage/`（Stage.blend・Stage.gltf・Stage.bin）を Blender で作った。原点は床の真ん中、上が +Y。色はマテリアルの Base Color だけ（テクスチャ無し）、UV は上から見た位置（1m で 1）。

| 物 | ゲームの向き | 中身 |
|---|---|---|
| Floor | 全体 | フローリング。幅 1.2m・長さ 6〜10.5m の板を互い違いに、木の色3つ。±60m まで |
| Rug | 真ん中 | 丸いラグ（半径 12m・縁 0.6m）。床から 0.02m 上 |
| Sofa | 北（+Z・奥） | 座面の前の面が 16m。座面の高さ 7m、背 14m |
| TVStand | 東（+X） | テレビ台（高さ 6.6m）と、上に立てた本6冊。前の面が 16m。登場の演出のカメラの奥に映る |
| Wall | 西（-X） | 部屋の壁と幅木（幅木の前の面が 16m）。±60m に部屋の壁4面（高さ 60m。外の空を隠す） |
| South | 南（-Z・手前） | 床のクッションと寝かせた本。**高さ 2m まで**（上からのカメラはプレイヤーの後ろ上にあるので、手前が高いとプレイヤーが隠れる） |

> **向きの注意**：Blender の +X は、エンジンでは **-X** になる（読み込みで左右が反転する）。Blender の -Y がエンジンの +Z。Blender で東西を置き直すときは逆に置く。

家具の前の面は全部 ±16m にそろえた。だから当たりは今の見えない壁（Stage Wall N/S/E/W）のまま変えなくてよい。家具の形どおりの当たりにはしていない（ソファの上には乗れない＝見えない壁で止まる）。

シーン：
- `Ground` は **Primitive Renderer を外し**、Collider（当たり）と Bullet Blocker だけにした（Scale 34×1×34 のままなので、ここにモデルを付けると伸びる）。
- 新しい Entity `Stage Model`（原点・Scale 1）に **Model Renderer**：Model＝`resources/Model/Stage/Stage.gltf`・Receives Decals＝オン（攻撃の予告の円が床に出るように）。

> 見た目（Model Renderer）と当たり（Collider）を別の Entity に分けたのは、当たりは箱1つで十分なのに、見た目は家具と形が違うから。広さを変えるときは、Blender の家具の前の面と、Ground の Scale・Stage Wall の位置をそろえる。

---

## 確かめたこと（作業用コピーで Debug・Release のビルド OK）
Release の GameScene で画面を撮った：
- 1 秒：低いカメラでボスが寝ている。
- 4 秒：起きて立ち、6 秒：怒り顔で吠える（揺れる）。
- 8.5 秒：上からのプレイヤーのカメラに戻り、照準が出る。
- 10 秒〜：ボスが歩いて来て攻撃が始まる。床の端（-17）の外は空。
- 警告のログは無し（`BossIntro.timeline` を読んだログだけ）。

気づいたこと（今回は直していない）：
- プレイヤーのモデルが上からのカメラでほとんど見えない（照準の下の小さい点）。**元の GameScene でも同じ**だったので、今回の変更のせいではない。
- 演出の間もポーズは開ける（開くと演出も止まる）。飛ばすボタンは無い。
- 床の外は、パート E のリビングのモデル（家具と部屋の壁）で隠した。空は見えない。

> 2026-12-08：パート A〜E を全部、本物に直接入れた（作業用コピーで Debug・Release のビルドと Release の画面で確かめた物と同じ中身）。

## 遊んで調整する値
- `BossIntro.timeline`：各イベントの秒・カメラの始め／終わりの位置・Shake の Strength。
- `Intro Camera` の Camera Look At の Offset（どこを見るか）。
- 壁の位置（ステージの広さ）を変えたら、Ground の Scale も合わせる。
