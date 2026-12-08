#include "ImpactEffect.h"

#include <algorithm>

#include <HTTEngine/Camera/Camera.h>
#include <HTTEngine/ECS/GameObject.h>
#include <HTTEngine/Systems/Camera/CameraSystem.h>

//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(ImpactEffect, "Combat") {
	ui.AssetField("Prefab###prefab", value.prefab, AssetType::Prefab, Tip("当たった所に出す物の Prefab"));
	GameSound::CueField(ui, "Sound", "sound", value.sound, "当たった時に鳴らす音（壁・床に当たったときも）");
	ui.Field("Toward Camera###towardCamera", value.towardCamera, AtLeast(0.0f).Tip("当たった所からカメラの方へこの距離（m）だけ手前に出す。当たった所は相手の当たり判定の芯（体の中）なので、大きい相手ほど大きくする（カメラまでの半分より手前には出さない）"));
}



//=============================================================================
// 出す
//=============================================================================
void SpawnImpactEffect(Handle<Entity> entity, const Vector3& point) {
	// --- 早期リターン ---
	const ImpactEffect* effect = EntityManager::Get<ImpactEffect>(entity);
	if (effect == nullptr) {
		return; // 出す物が無い
	}

	// --- 音（Entity に付けずに鳴らす：出した物がすぐ消えても、最後まで鳴る）---
	GameSound::Play(effect->sound);
	if (effect->prefab == 0) {
		return;
	}

	// --- 出す所：カメラの方へ手前に寄せる（体に隠れないように）---
	Vector3 position = point;
	if (const Camera* camera = CameraSystem::GetMainCamera(); camera != nullptr && effect->towardCamera > 0.0f) {
		const Vector3 toCamera = camera->GetTranslation() - point;
		const float distance = Length(toCamera);
		if (distance > 0.0f) {
			const float move = (std::min)(effect->towardCamera, distance * 0.5f); // カメラに近づきすぎない
			position = point + toCamera * (move / distance);
		}
	}

	// --- Prefab から作る（Particle System が付くのは次のフレームの頭。そのフレームに Play On Start で出て、出し終わったら消える）---
	GameObject::Instantiate(effect->prefab, position);
}