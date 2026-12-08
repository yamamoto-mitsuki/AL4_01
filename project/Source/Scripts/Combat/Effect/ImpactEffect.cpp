#include "ImpactEffect.h"

#include <HTTEngine/ECS/GameObject.h>

//=============================================================================
// 見せ方
//=============================================================================
COMPONENT(ImpactEffect, "Combat") {
	ui.AssetField("Prefab###prefab", value.prefab, AssetType::Prefab, Tip("当たった所に出す物の Prefab"));
	GameSound::CueField(ui, "Sound", "sound", value.sound, "当たった時に鳴らす音（壁・床に当たったときも）");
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

	// --- Prefab から作る（Particle System が付くのは次のフレームの頭。そのフレームに Play On Start で出て、出し終わったら消える）---
	GameObject::Instantiate(effect->prefab, point);
}