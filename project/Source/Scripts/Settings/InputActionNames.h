#pragma once
#include <string_view>

//=============================================================================
// Action の名前（Parameters/Input/InputActions.json の "name" と同じ文字）
//=============================================================================
// Script から GameInput で読むときは、文字を直接書かずにここの名前を使う
// （書き間違えると GameInput は警告を1回出して 0 を返すだけなので、気づきにくい。名前を1か所にまとめて防ぐ）
// どのキー・ボタンかは json で決める（エディタの Settings → Project → Input で直す。プレイヤーはキーコンフィグで変えられる）
namespace InputActionNames {
inline constexpr std::string_view kMove = "Move";         // 移動（Vector2。WASD・矢印・左スティック。長さ 1 まで）
inline constexpr std::string_view kDodge = "Dodge";       // 回避ジャンプ（Button。Space・RB）
inline constexpr std::string_view kFire = "Fire";         // 撃つ・ジャスト反撃（Button。左クリック・RT）
inline constexpr std::string_view kAimMouse = "AimMouse"; // 照準をマウスで動かす（Vector2。そのフレームにマウスが動いた数。右と上が＋）
inline constexpr std::string_view kAimStick = "AimStick"; // 照準を右スティックで動かす（Vector2。倒した量。長さ 1 まで）
} // namespace InputActionNames
