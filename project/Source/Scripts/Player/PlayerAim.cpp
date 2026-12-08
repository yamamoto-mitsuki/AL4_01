#include "PlayerAim.h"

#include <algorithm>

#include <HTTEngine/Components/Physics/ColliderComponent.h>
#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/Systems/Physics/CollisionSystem.h>

#include "PlayerShooter.h"
#include "Source/Scripts/Combat/AimTarget.h"
#include "Source/Scripts/Settings/InputActionNames.h"
#include "Source/Scripts/Settings/PlayerSettings.h"

SCRIPT(PlayerAim, "Player");

namespace {
constexpr float kRayDistance = 500.0f;    // 照準の線を調べる長さ（m。カメラから床まで届けばよい）
constexpr float kMinRayDownward = 0.001f; // 線の下向きがこれより小さいと、平面と交わらない
} // namespace


//=============================================================================
// 有効・無効・更新
//=============================================================================
// ===== 有効になった：OS のカーソルをゲーム画面に閉じ込める（照準はマウスの動いた量で動く）=====
void PlayerAim::OnEnable() { InputManager::SetCursorConfined(true); }

// ===== 無効になった・消える：閉じ込めるのをやめる =====
void PlayerAim::OnDisable() { InputManager::SetCursorConfined(false); }

// ===== 更新 =====
void PlayerAim::Update() {
	UpdateScreenPosition();
	UpdateAimPoint();
}

//=============================================================================
// 照準の画面の位置
//=============================================================================
void PlayerAim::UpdateScreenPosition() {
	Vector2 pixelMove = {0.0f, 0.0f}; // このフレームに照準を動かす量（ピクセル。右と上が＋）

	// --- マウス：カーソルを閉じ込めている間だけ、動いた量 × 感度（エディタで Shift+F1 で放している間は動かさない）---
	if (InputManager::IsCursorConfineActive()) {
		const Vector2 mouse = GameInput::GetVector2(InputActionNames::kAimMouse); // そのフレームに動いた数（右と上が＋。マウスは下が＋なので、割り当ての :-Y で上を＋にしてある）
		const float pixelsPerCount = PlayerSettings::GetSensitivity(AimInput::Mouse);
		pixelMove.x += mouse.x * pixelsPerCount;
		pixelMove.y += mouse.y * pixelsPerCount;
	}

	// --- スティック：倒した量 × 感度（スローの間も同じ速さで動かせるように、止めない時間で）---
	const Vector2 stick = GameInput::GetVector2(InputActionNames::kAimStick); // 遊び（デッドゾーン）を引いた後。長さ 1 まで（斜めも横・縦と同じ速さ）
	const float padSpeed = PlayerSettings::GetSensitivity(AimInput::Pad) * Time::GetRealDeltaTime();
	pixelMove.x += stick.x * padSpeed;
	pixelMove.y += stick.y * padSpeed;

	// --- 猫がしがみついている間は重い ---
	pixelMove.x *= moveScale_;
	pixelMove.y *= moveScale_;

	// --- ピクセルで動かした量を、画面の位置の量（端が ±1）に直して足す。画面の端で止める ---
	const Vector2 move = GameScreen::PixelToNdc(pixelMove);
	screenPosition_.x = std::clamp(screenPosition_.x + move.x, -1.0f, 1.0f);
	screenPosition_.y = std::clamp(screenPosition_.y + move.y, -1.0f, 1.0f);
}


//=============================================================================
// 照準のワールドの点
//=============================================================================
void PlayerAim::UpdateAimPoint() {
	aimTarget_ = {};
	// --- 早期リターン ---
	const Camera* camera = CameraSystem::GetMainCamera();
	if (camera == nullptr || !aimPoint_) {
		return; // カメラが無い・Aim Point を入れ忘れている
	}

	// --- カメラから照準へ線を飛ばす ---
	const Ray ray = camera->ScreenPointToRay(screenPosition_);
	const Vector3 muzzle = GetMuzzlePosition();
	const Handle<Entity> self = gameObject.handle;
	const CollisionFilter filter = [self](Handle<Entity> entity) {
		if (EntityManager::IsRelated(entity, self)) {
			return false; // 自分とその親子
		}
		const ColliderComponent* collider = EntityManager::Get<ColliderComponent>(entity);
		return collider == nullptr || !collider->isTrigger;
	};
	Vector3 point = {0.0f, 0.0f, 0.0f};
	RaycastHit hit;
	if (CollisionSystem::Raycast(ray, kRayDistance, hit, filter)) {
		// --- 当たった ---
		const Handle<Entity> owner = FindAimTargetOwner(hit.entity);
		Vector3 targetPoint = {0.0f, 0.0f, 0.0f};
		if (TryGetAimPoint(owner, targetPoint)) {
			aimTarget_ = owner;
			point = {targetPoint.x, (std::min)(targetPoint.y, muzzle.y + maxAimHeight_), targetPoint.z};
		} else {
			point = {hit.point.x, muzzle.y, hit.point.z};
		}
	} else {
		// --- 何にも当たらない ---
		const Vector3 direction = Normalize(ray.direction);
		if (direction.y > -kMinRayDownward) {
			return;
		}
		const float distance = (muzzle.y - ray.origin.y) / direction.y;
		point = ray.origin + direction * distance;
	}
	aimPoint_.transform.translation = point; // Aim Point は親を持たない（Translation がそのままワールドの位置）

}


//=============================================================================
// 道具
//=============================================================================
// ===== 杖の先 =====
Vector3 PlayerAim::GetMuzzlePosition() const {
	if (const PlayerShooter* shooter = GetComponent<PlayerShooter>()) {
		return shooter->GetMuzzlePosition();
	}
	return GetWorldPosition(transform);
}

//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void PlayerAim::Fields(ComponentUI& ui) {
	ui.Field("Aim Point###aimPoint", aimPoint_, Tip("照準のワールドの点を書く Entity"));
	ui.Field("Max Aim Height###maxAimHeight", maxAimHeight_, AtLeast(0.0f).Tip("杖の先から、高さを合わせる上限（これより高い所にいる相手には届かない）"));
}