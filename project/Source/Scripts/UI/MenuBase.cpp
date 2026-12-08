#include "MenuBase.h"

#include <algorithm>
#include <format>
#include <iterator>

#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/ECS/EntityManager.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Scene/SceneManager.h>
#include <HTTEngine/Scene/SceneTransition.h>
#include <HTTEngine/Systems/Animation/TimelineSystem.h>
#include <HTTEngine/Components/UI/UIStateComponent.h>
#include <HTTEngine/Systems/UI/UIStateSystem.h>

#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/Settings/MenuSounds.h"


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 有効になった：カーソルを出す =====
// 照準（AimReticle・PlayerAim）が隠して閉じ込めていても、ポーズ中は照準の Script が動かないので、ここで出す
// 前の頼みを覚えておき、OnDisable で戻す（メニューを閉じたら、照準の頼みのままに戻る）
void MenuBase::OnEnable() {
	savedCursorVisible_ = InputManager::IsCursorVisible();
	savedCursorConfined_ = InputManager::IsCursorConfined();
	InputManager::SetCursorVisible(true);
	InputManager::SetCursorConfined(false);
}

// ===== 始め =====
void MenuBase::Start() {
	isReady_ = false; // 最初の Update では入力を受けない
	isDecided_ = false;
	lastHovered_ = -1;
	isMouseIgnored_ = false;
	lastMousePosition_ = InputManager::GetMousePositionInWindow(); // 始めは「動いていない」にする
	OnStart();
}

// ===== 毎フレーム =====
void MenuBase::Update() {
	const std::vector<Handle<Entity>> items = CollectItems();
	if (items.empty()) {
		return;
	}
	selected_ = std::clamp(selected_, 0, static_cast<int>(std::ssize(items)) - 1); // 項目が減ったとき

	// --- 入力を受けるか（最初の1フレーム・決めた後・幕の間・上に画面を重ねている間は受けない）---
	// 重ねた画面が閉じたフレームも受けない（閉じたボタンで、下のメニューまで戻る・決めるにならないように。isReady_ を次のフレームまで false にしておく）
	const bool isBlocked = IsInputBlocked();
	const bool canInput = isReady_ && !isBlocked && !isDecided_ && !SceneTransition::IsBusy();
	isReady_ = !isBlocked;
	if (canInput && !HandleMouse(items)) {
		HandleKeys(items);
	}

	// --- マウスの Hover を使うか（キーで選んだ後は、止まったマウスの下の項目が光らないように切る）---
	ApplyMouseUse(items);

	// --- 見た目：選んでいる項目にだけ Selected の印（UI State が Selected の Timeline を再生する）---
	for (int i = 0; i < static_cast<int>(std::ssize(items)); ++i) {
		UIStateSystem::SetSelected(items[i], i == selected_);
	}

	// --- 派生クラスの毎フレーム（設定画面の左右など）---
	const Entity* selectedItem = EntityManager::Get(items[selected_]);
	OnMenuUpdate((selectedItem != nullptr) ? std::string(selectedItem->name) : std::string(), canInput && !isDecided_);
}

// ===== 無効になった・消える：カーソルを元の頼みに戻す =====
void MenuBase::OnDisable() {
	InputManager::SetCursorVisible(savedCursorVisible_);
	InputManager::SetCursorConfined(savedCursorConfined_);
}

// ===== Inspector =====
void MenuBase::Fields(ComponentUI& ui) {
	ui.Label("子の Items の子が項目（有効な物だけ。上から順）。項目には UI State と Vector Shape（マウスの当たり）を付ける");
	ui.Label("選んだ見た目は、項目の UI State の Selected と Hover に同じ Timeline を入れて作る");
	ui.AssetField("Decide Timeline###decideTimeline", decideTimeline_, AssetType::Timeline, Tip("決めたときに、決めた項目の上で1回流す .timeline（止めない時間で流す）。トラックの対象は項目からのパス（Flash など）。選ばなければ流さない"));
}


//=============================================================================
// 入力
//=============================================================================
// ===== マウス =====
bool MenuBase::HandleMouse(const std::vector<Handle<Entity>>& items) {
	// --- マウスを動かしたか（キーで選んだ後に切っていたマウスは、動かしたら戻す）---
	const Vector2 mouse = InputManager::GetMousePositionInWindow();
	const bool isMouseMoved = (mouse.x != lastMousePosition_.x) || (mouse.y != lastMousePosition_.y);
	lastMousePosition_ = mouse;
	if (isMouseMoved) {
		isMouseIgnored_ = false;
	}
	if (isMouseIgnored_) {
		lastHovered_ = -1; // 戻したとき、乗っている項目をすぐ選べるように
		return false;
	}

	int hovered = -1;
	for (int i = 0; i < static_cast<int>(std::ssize(items)); ++i) {
		// --- クリックした項目を決める（クリックは UI State が、上で押して上で離したのを見ている）---
		if (UIStateSystem::IsClicked(items[i])) {
			selected_ = i;
			TryDecide(items, i);
			return true;
		}
		const UIElementState state = UIStateSystem::GetState(items[i]);
		if (state == UIElementState::Hover || state == UIElementState::Pressed) {
			hovered = i;
		}
	}
	// --- 乗った項目を選ぶ（乗る項目が変わったときだけ。止まったマウスが、キーで選んだ所を取り戻さないように）---
	// 音はマウスを動かしたときだけ（項目が出てくる動きで、止まったマウスの下の項目が変わったときは鳴らさない）
	if (hovered >= 0 && hovered != lastHovered_ && hovered != selected_) {
		selected_ = hovered;
		if (isMouseMoved) {
			MenuSounds::Play(MenuSound::Move);
		}
	}
	lastHovered_ = hovered;
	return false;
}

// ===== キー・パッド =====
void MenuBase::HandleKeys(const std::vector<Handle<Entity>>& items) {
	const int count = static_cast<int>(std::ssize(items));
	// --- 選ぶ：端から反対の端へ回る（% は負の数だと負になるので、count を足してから割る）---
	const int previous = selected_;
	if (GameInput::IsTriggered(InputActionNames::kUIUp)) {
		selected_ = (selected_ - 1 + count) % count;
	}
	if (GameInput::IsTriggered(InputActionNames::kUIDown)) {
		selected_ = (selected_ + 1) % count;
	}
	if (selected_ != previous) {
		MenuSounds::Play(MenuSound::Move); // 項目が1つで動かなかったときは鳴らさない
		isMouseIgnored_ = true;            // マウスを動かすまで、マウスの下の項目を Hover で光らせない（選んでいる印が2つにならないように）
	}
	// --- 決める・戻る ---
	if (GameInput::IsTriggered(InputActionNames::kUISubmit)) {
		TryDecide(items, selected_);
	} else if (IsCancelTriggered() && OnCancel()) {
		isDecided_ = true; // 閉じた（もう入力を受けない）
		MenuSounds::Play(MenuSound::Back);
	}
}

// ===== 項目の UI State の Use Mouse を書く =====
// UI State は Hover を Selected より強く見せる。キーで選んだのにマウスが別の項目の上に止まっていると、
// その項目も Hover の見た目になり、光る項目が2つになる。キーで選んだ後は、マウスを動かすまで Use Mouse を切る
void MenuBase::ApplyMouseUse(const std::vector<Handle<Entity>>& items) const {
	for (const Handle<Entity> item : items) {
		if (UIStateComponent* state = EntityManager::Get<UIStateComponent>(item)) {
			state->useMouse = !isMouseIgnored_;
		}
	}
}

// ===== 戻るを押したか =====
bool MenuBase::IsCancelTriggered() const { return GameInput::IsTriggered(InputActionNames::kUICancel); }


//=============================================================================
// 決める・項目
//=============================================================================
// ===== 決める =====
void MenuBase::TryDecide(const std::vector<Handle<Entity>>& items, int index) {
	const Entity* item = EntityManager::Get(items[index]);
	if (item != nullptr && Decide(item->name)) {
		isDecided_ = true;
		MenuSounds::Play(MenuSound::Decide); // 決められなかった（シーンが無いなど）ときは鳴らさない
		PlayDecideTimeline(items[index]);
	}
}

// ===== 決めた項目の上で、決めたときの Timeline を流す =====
// Script の層で流す（UI State の層より先に書かれるので、Selected・Hover の Timeline と同じ項目を動かすと負ける。
// 決めたときの Timeline は、子の Flash など、選んだ見た目の Timeline が触らない物だけを動かす）
// 止めない時間で流す（ポーズ・クリア画面はゲームを止めているので、ゲームの時間だと動かない）
void MenuBase::PlayDecideTimeline(Handle<Entity> item) const {
	if (decideTimeline_ == 0) {
		return;
	}
	TimelineSystem::PlayLayer(item, TimelineLayer::Script, {.timeline = decideTimeline_, .timeMode = TimeMode::Real});
}

// ===== 選ぶ項目を決める =====
void MenuBase::Select(int index) { selected_ = (std::max)(index, 0); }

// ===== 項目の並び =====
std::vector<Handle<Entity>> MenuBase::CollectItems() const {
	std::vector<Handle<Entity>> children;
	std::vector<Handle<Entity>> items;
	if (const GameObject list = gameObject.FindChild("Items")) {
		EntityManager::GetChildren(list.handle, children);
	}
	// 有効な子だけ（SetActive(false) にした項目は選べない。余裕ができたら足す Settings など）
	for (const Handle<Entity> child : children) {
		if (EntityManager::IsActiveInHierarchy(child)) {
			items.push_back(child);
		}
	}
	return items;
}


//=============================================================================
// シーンを替える（派生クラスから使う）
//=============================================================================
// ===== 別のシーンへ =====
bool MenuBase::OpenScene(const std::string& sceneName) {
	if (!SceneManager::HasScene(sceneName)) {
		LogManager::Warning(std::format("メニュー：シーンがありません: {}", sceneName));
		return false; // まだ作っていないシーン。メニューはそのまま使える
	}
	return SceneTransition::LoadScene(sceneName);
}

// ===== 今のシーンをやり直す =====
bool MenuBase::RestartScene() { return SceneTransition::ReloadScene(); }
