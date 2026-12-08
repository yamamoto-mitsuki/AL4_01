#include "ScreenBackdrop.h"

#include <algorithm>

#include <HTTEngine/Components/Rendering3D/PostEffectRendererComponent.h>
#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Components/UI/ImageComponent.h>
#include <HTTEngine/Components/UI/PolylineComponent.h>
#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/UIScreenComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/MathUtility.h>
#include <HTTEngine/Time/EngineTime.h>
#include <HTTEngine/UI/UIScreen.h>

SCRIPT(ScreenBackdrop, "UI");

namespace {
// ===== entity か、その子のどれかが UI を描くか =====
bool HasUI(Handle<Entity> entity) {
	if (EntityManager::Get<ImageComponent>(entity) || EntityManager::Get<TextComponent>(entity) || EntityManager::Get<VectorShapeComponent>(entity) ||
		EntityManager::Get<PolylineComponent>(entity)) {
		return true;
	}
	std::vector<Handle<Entity>> children;
	EntityManager::GetChildren(entity, children);
	return std::ranges::any_of(children, HasUI);
}

// ===== 0〜1 を、始めと終わりがなめらかな形にする（smoothstep）=====
float SmoothRate(float t) { return t * t * (3.0f - 2.0f * t); }
} // namespace


//=============================================================================
// 初期化・更新・終わり
//=============================================================================
// ===== 始め（画面を出した次のフレーム）：下の UI を集める =====
void ScreenBackdrop::Start() {
	if (UIScreen::GetRoot(gameObject.name) != gameObject.handle) {
		LogManager::Warning("ScreenBackdrop：UI Screen の一番上の Entity（名前がファイル名と同じ）に付けてください（消すときに戻せません）");
	}
	if (gameObject.GetComponent<PostEffectRendererComponent>() == nullptr) {
		LogManager::Warning("ScreenBackdrop：同じ Entity に Post Effect Renderer がありません（ぼかさず、下の UI を薄くするだけ）");
	}
	CollectTargets();
	ApplyCover(0.0f); // 1フレーム目は、まだ覆っていない形から
}

// ===== 毎フレーム（ほかの Script が UI を書いた後に、上から書く）=====
void ScreenBackdrop::LateUpdate() {
	// --- 早期リターン ---
	if (isRestored_) {
		return; // 戻しきった（消えるのを待つだけ）
	}

	// --- 覆った割合を進める（ポーズ中も進むよう、止めない時間で数える）---
	const float deltaTime = Time::GetRealDeltaTime();
	if (IsShowing()) {
		const float step = (fadeInSeconds_ > 0.0f) ? deltaTime / fadeInSeconds_ : 1.0f;
		cover_ = MathUtility::MoveTowards(cover_, 1.0f, step);
	} else {
		const float step = (fadeOutSeconds_ > 0.0f) ? deltaTime / fadeOutSeconds_ : 1.0f;
		cover_ = MathUtility::MoveTowards(cover_, 0.0f, step);
	}
	ApplyCover(SmoothRate(cover_));

	// --- 消している途中で、戻しきった：下の UI を出す前の値にする ---
	if (!IsShowing() && cover_ <= 0.0f) {
		RestoreTargets();
	}
}

// ===== 消えるとき（シーンを変えて画面ごと消えたときも、下の UI を戻す）=====
void ScreenBackdrop::OnDestroy() { RestoreTargets(); }


//=============================================================================
// 部分ごと
//=============================================================================
// ===== 自分の画面が出ているか（出している途中も true・消している途中は false）=====
bool ScreenBackdrop::IsShowing() const {
	const std::string name = gameObject.name;
	return UIScreen::IsOpen(name) && UIScreen::GetRoot(name) == gameObject.handle;
}

// ===== 下の UI を集める =====
void ScreenBackdrop::CollectTargets() {
	targets_.clear();
	std::vector<Handle<Entity>> roots;
	EntityManager::GetRoots(roots);
	for (const Handle<Entity> root : roots) {
		// --- 自分・ほかの画面（出ている物も、消している途中の物も）・UI の無い物は触らない ---
		// Fade Other Screens なら、ほかの画面の一番上の Entity も薄くする（ポーズの上に設定画面を重ねたとき、ポーズの項目が透けて二重に見えないように）
		if (root == gameObject.handle) {
			continue;
		}
		const bool isScreenRoot = EntityManager::Get<UIScreenComponent>(root) != nullptr;
		if ((UIScreen::IsInsideOpenScreen(root) || isScreenRoot) && !(fadeOtherScreens_ && isScreenRoot)) {
			continue;
		}
		if (!HasUI(root)) {
			continue;
		}

		// --- Alpha Group が無ければ付ける（付くのは次のフレームの頭。それまでは書けないだけ）---
		FadeTarget target;
		target.object = GameObject{root};
		if (const AlphaGroupComponent* group = EntityManager::Get<AlphaGroupComponent>(root)) {
			target.savedAlpha = group->alpha;
		} else {
			EntityManager::RequestAdd<AlphaGroupComponent>(root);
		}
		targets_.push_back(target);
	}
}

// ===== ぼかしと下の UI の透明度を書く =====
void ScreenBackdrop::ApplyCover(float rate) {
	// --- ぼかし（0 なら Post Effect Renderer は積まれない）---
	if (PostEffectRendererComponent* blur = gameObject.GetComponent<PostEffectRendererComponent>()) {
		blur->weight = rate;
	}

	// --- 下の UI：出す前の値から Under Alpha へ ---
	const float scale = 1.0f + (underAlpha_ - 1.0f) * rate;
	for (const FadeTarget& target : targets_) {
		if (AlphaGroupComponent* group = target.object.GetComponent<AlphaGroupComponent>()) {
			group->alpha = target.savedAlpha * scale;
		}
	}
}

// ===== 下の UI の透明度を出す前に戻す =====
void ScreenBackdrop::RestoreTargets() {
	// --- 早期リターン ---
	if (isRestored_) {
		return;
	}
	isRestored_ = true;
	for (const FadeTarget& target : targets_) {
		if (AlphaGroupComponent* group = target.object.GetComponent<AlphaGroupComponent>()) {
			group->alpha = target.savedAlpha;
		}
	}
	targets_.clear();
	if (PostEffectRendererComponent* blur = gameObject.GetComponent<PostEffectRendererComponent>()) {
		blur->weight = 0.0f;
	}
}


//=============================================================================
// Inspector
//=============================================================================
void ScreenBackdrop::Fields(ComponentUI& ui) {
	ui.Field("Fade In Seconds###fadeInSeconds", fadeInSeconds_, AtLeast(0.0f).Tip("ぼかしきる・下の UI が消えきるまでの秒（止めない時間）"));
	ui.Field("Fade Out Seconds###fadeOutSeconds", fadeOutSeconds_, AtLeast(0.0f).Tip("消すとき、元へ戻りきるまでの秒（UI Screen の Hide Duration に合わせる）"));
	ui.Field("Under Alpha###underAlpha", underAlpha_, Range(0.0f, 1.0f).Tip("出しきった時の下の UI（HUD・照準など）の透明度（0 で見えない・1 で薄くしない）"));
	ui.Field("Fade Other Screens###fadeOtherScreens", fadeOtherScreens_, Tip("先に出ている画面（ポーズなど）も、下の UI と一緒に薄くする。ほかの画面の上に重ねて開く画面（設定画面）に入れる"));
}
