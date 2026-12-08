#pragma once
#include <optional>
#include <string>
#include <vector>

//=============================================================================
// クリアタイムのランキング（速い順に 3 つまで。遊ぶ人ごとに UserData/ClearRanking.json へ残す）
//=============================================================================
// BattleDirector がクリアした時に Submit し、クリアの画面（ClearView）が GetLastResult・Load で読む
// 今回の結果はシーンをまたいで覚えておく（Retry しても、次にクリアするまで同じ物を返す）


namespace ClearRanking {
// ===== 残す数 =====
inline constexpr size_t kMaxEntries = 3;

// ===== 今回の結果 =====
struct Result {
	float seconds = 0.0f; // クリアタイム（秒）
	int rank = -1;        // ランキングの何番目に入ったか（0 が 1 位。入らなければ -1）
};

// ===== 読む・入れる =====
// ランキングを読む（速い順。ファイルが無い・壊れていれば空）
std::vector<float> Load();
// クリアタイムを入れて保存する。返すのは入った順位（0 が 1 位。入らなければ -1）
int Submit(float seconds);
// 最後に Submit した結果（まだ無ければ空）
std::optional<Result> GetLastResult();

// ===== 文字にする =====
// 「分:秒.百分の一秒」（1:23.45）
std::string FormatTime(float seconds);
} // namespace ClearRanking
