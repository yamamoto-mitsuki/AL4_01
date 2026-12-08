#include "BossMarker.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

#include <HTTEngine/Camera/Camera.h>
#include <HTTEngine/Components/UI/AlphaGroupComponent.h>
#include <HTTEngine/Graphics/Renderer/GameScreen.h>
#include <HTTEngine/Systems/Camera/CameraSystem.h>

SCRIPT(BossMarker, "UI");

namespace {
constexpr std::string_view kTipName = "Tip";                         // 向きの印の子の名前
constexpr float kMinLength = 0.001f;                                  // これより短い向きは決まらない（真後ろ・真ん前）
constexpr float kTipBaseAngle = 45.0f;                                // 向きの印（四角）を 45 度回して、角をボスへ向ける

// ===== 長さ =====
float LengthOf(const Vector2& v) { return std::sqrt(v.x * v.x + v.y * v.y); }
} // namespace


//=============================================================================
// 始め・更新
//=============================================================================
// ===== 始め：子の Tip を探し、消えた状態から =====
void BossMarker::Start() {
	tip_ = gameObject.FindChild(std::string(kTipName));
	alpha_ = 0.0f;
	UpdateAlpha(false, 0.0f);
}

// ===== 毎フレーム（カメラが動いた後に読むので LateUpdate）=====
void BossMarker::LateUpdate() {
	const float deltaTime = Time::GetDeltaTime(); // ポーズ・ヒットストップでは止まる

	// --- ボスの向きと、映っているか ---
	Vector2 direction = {0.0f, 0.0f};
	bool isOnScreen = true;
	const bool hasBoss = CalcBossDirection(&direction, &isOnScreen);
	const bool isShown = hasBoss && !isOnScreen;
	UpdateAlpha(isShown, deltaTime);
	// --- 早期リターン ---
	if (!isShown) {
		return; // 消えていく間は、最後の位置のまま
	}

	// --- 画面の端に置き、ボスの方へ少し揺らす ---
	bobTime_ += deltaTime;
	const float length = LengthOf(direction);
	const Vector2 unit = {direction.x / length, direction.y / length};
	const float bob = (std::sin(bobTime_ * bobSpeed_) * 0.5f + 0.5f) * bobAmount_; // 0〜幅（端より外へは出ない）
	const Vector2 edge = CalcEdgePosition(unit);
	transform.translation.x = edge.x - unit.x * (bobAmount_ - bob);
	transform.translation.y = edge.y - unit.y * (bobAmount_ - bob);
	PlaceTip(unit);
}


//=============================================================================
// 道具
//=============================================================================
// ===== ボスの方向と、映っているか =====
// ビューの空間（カメラから見た右・上・奥）に直し、投影の倍率を掛けて「画面の真ん中からの向き」にする
// 奥行きで割る前の向きを使うので、ボスがカメラの後ろにいても、向きが裏返らない
bool BossMarker::CalcBossDirection(Vector2* direction, bool* isOnScreen) const {
	const Camera* camera = CameraSystem::GetMainCamera();
	// --- 早期リターン ---
	if (camera == nullptr || !boss_ || !boss_.activeInHierarchy) {
		return false; // カメラが無い・ボスを入れ忘れた・ボスが消えた
	}

	// --- ビューの空間の点（エンジンと同じ「v × 行列」）---
	Vector3 point = GetWorldPosition(boss_.transform);
	point.y += heightOffset_;
	const Matrix4x4& view = camera->GetViewMatrix();
	const Matrix4x4& projection = camera->GetProjectionMatrix();
	const float viewX = point.x * view.m[0][0] + point.y * view.m[1][0] + point.z * view.m[2][0] + view.m[3][0];
	const float viewY = point.x * view.m[0][1] + point.y * view.m[1][1] + point.z * view.m[2][1] + view.m[3][1];
	const float viewZ = point.x * view.m[0][2] + point.y * view.m[1][2] + point.z * view.m[2][2] + view.m[3][2];

	// --- 画面の真ん中からの向き（ピクセルの比で。奥行きで割るとピクセルの位置になる）---
	const Vector2 half = GameScreen::GetHalfSize();
	*direction = {viewX * projection.m[0][0] * half.x, viewY * projection.m[1][1] * half.y};
	if (LengthOf(*direction) < kMinLength) {
		*direction = {0.0f, -1.0f}; // 真ん前・真後ろ：下を指す
	}

	// --- 映っているか：カメラの前にあり、画面の端から Visible Margin より内側 ---
	*isOnScreen = false;
	if (viewZ > camera->GetNearZ()) {
		const Vector2 pixel = {direction->x / viewZ, direction->y / viewZ};
		*isOnScreen = std::abs(pixel.x) <= half.x - visibleMargin_ && std::abs(pixel.y) <= half.y - visibleMargin_;
	}
	return true;
}

// ===== その向きで、画面の端（Edge Margin だけ内側）に当たる所 =====
// 真ん中から向きへ伸ばし、横の端・縦の端のうち先に当たる方で止める
Vector2 BossMarker::CalcEdgePosition(const Vector2& unit) const {
	const Vector2 half = GameScreen::GetHalfSize();
	const float limitX = (std::max)(half.x - edgeMargin_, 0.0f);
	const float limitY = (std::max)(half.y - edgeMargin_, 0.0f);
	const float scaleX = (std::abs(unit.x) > kMinLength) ? limitX / std::abs(unit.x) : limitY / kMinLength;
	const float scaleY = (std::abs(unit.y) > kMinLength) ? limitY / std::abs(unit.y) : limitX / kMinLength;
	const float scale = (std::min)(scaleX, scaleY);
	return {unit.x * scale, unit.y * scale};
}

// ===== 出す・消すのフェード（Alpha Group の Alpha を書く）=====
void BossMarker::UpdateAlpha(bool isShown, float deltaTime) {
	const float target = isShown ? 1.0f : 0.0f;
	const float step = (fadeSeconds_ > 0.0f) ? deltaTime / fadeSeconds_ : 1.0f;
	alpha_ = (alpha_ < target) ? (std::min)(alpha_ + step, target) : (std::max)(alpha_ - step, target);
	if (AlphaGroupComponent* group = GetComponent<AlphaGroupComponent>()) {
		group->alpha = alpha_;
	}
}

// ===== 向きの印を、丸の真ん中からボスの方へ置いて回す =====
void BossMarker::PlaceTip(const Vector2& unit) {
	// --- 早期リターン ---
	if (!tip_) {
		return; // Tip を入れ忘れている
	}
	TransformComponent& tipTransform = tip_.transform;
	tipTransform.translation.x = unit.x * tipDistance_;
	tipTransform.translation.y = unit.y * tipDistance_;
	const float angle = std::atan2(unit.y, unit.x) * kRadToDeg;
	SetEulerAngles(tipTransform, {0.0f, 0.0f, angle + kTipBaseAngle});
}


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void BossMarker::Fields(ComponentUI& ui) {
	ui.Field("Boss###boss", boss_, Tip("印で示すボス"));
	ui.Field("Height Offset###heightOffset", heightOffset_, Tip("ボスの足元から、この高さ（m）の点を見る（体の真ん中くらい）"));
	ui.Field("Visible Margin###visibleMargin", visibleMargin_, Tip("その点が画面の端からこれだけ内側（ピクセル）に入っていれば、映っているとして印を消す（マイナスなら少し外でも消す）"));
	ui.Field("Edge Margin###edgeMargin", edgeMargin_, AtLeast(0.0f).Tip("印を画面の端からこれだけ内側（ピクセル）に置く"));
	ui.Field("Tip Distance###tipDistance", tipDistance_, AtLeast(0.0f).Tip("向きの印を、丸の真ん中からボスの方へこれだけ離す（ピクセル）"));
	ui.Field("Bob Amount###bobAmount", bobAmount_, AtLeast(0.0f).Tip("印全体がボスの方へ揺れる幅（ピクセル）"));
	ui.Field("Bob Speed###bobSpeed", bobSpeed_, AtLeast(0.0f).Tip("揺れる速さ（ラジアン／秒）"));
	ui.Field("Fade Seconds###fadeSeconds", fadeSeconds_, AtLeast(0.0f).Tip("出す・消すのフェードの秒"));
}
