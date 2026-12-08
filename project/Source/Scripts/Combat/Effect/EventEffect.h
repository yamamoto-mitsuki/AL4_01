#pragma once
#include <string_view>

#include <HTTEngine/Math/Vector3.h>

//=============================================================================
// Timeline のイベントの Value から、エフェクト・音を出す（BossCat・PlayerController が使う）
//=============================================================================
// Value の書き方
//   Effect："パス" か "パス 大きさ"（例："resources/prefabs/DustBurst.prefab 3"）
//   Sound ："パス"（例："resources/sounds/se/boss/se_boss_meow.wav"）
//   Animation など：　"名前" か "名前 数"（例："Counter 0.3"）

namespace EventEffect {

// ===== Value を「前の文字」と「最後の数」に分ける =====
// 最後の空白の後ろが数なら、その数を number に入れて前だけを返す。数でなければ Value をそのまま返す（number は変えない）
std::string_view SplitNumber(std::string_view value, float& number);

// ===== Effect イベント：Prefab を position に出す（Value は "パス" か "パス 大きさ"）=====
void Spawn(std::string_view value, const Vector3& position);

// ===== Sound イベント：音を1回鳴らす（Value は resources からのパス）=====
void PlayEventSound(std::string_view value); // PlaySound は Windows の関数の名前（マクロ）とぶつかるので使わない

} // namespace EventEffect
