#include "ClearRanking.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>

#include <externals/nlohmann/json.hpp>

#include <HTTEngine/Core/UserDataPath.h>
#include <HTTEngine/Diagnostics/LogManager.h>

namespace {
using json = nlohmann::json;

constexpr const char* kFileName = "ClearRanking.json"; // UserData/ の下のファイル名
constexpr const char* kTimesKey = "times";             // 速い順の秒の配列

// ===== 今回の結果（シーンを替えても残す）=====
std::optional<ClearRanking::Result> gLastResult;

// ===== 保存先 =====
std::filesystem::path GetPath() { return UserDataPath::GetDirectory() / kFileName; }

// ===== 書く =====
void Save(const std::vector<float>& times) {
	const std::filesystem::path path = GetPath();
	std::error_code ec;
	std::filesystem::create_directories(path.parent_path(), ec);
	std::ofstream ofs(path);
	if (!ofs) {
		LogManager::Warning(std::format("ClearRanking：保存できません: {}", path.string()));
		return;
	}
	json root;
	root[kTimesKey] = times;
	ofs << root.dump(4);
}
} // namespace


//=============================================================================
// 読む・入れる
//=============================================================================
// ===== 読む =====
std::vector<float> ClearRanking::Load() {
	std::ifstream ifs(GetPath());
	if (!ifs) {
		return {}; // まだ一度もクリアしていない
	}
	const json root = json::parse(ifs, nullptr, false); // 壊れていても例外を出さない（is_discarded で分かる）
	if (root.is_discarded() || !root.contains(kTimesKey) || !root[kTimesKey].is_array()) {
		LogManager::Warning("ClearRanking：ファイルが読めないので、空のランキングにします");
		return {};
	}

	std::vector<float> times;
	for (const json& value : root[kTimesKey]) {
		if (value.is_number() && value.get<float>() > 0.0f) {
			times.push_back(value.get<float>());
		}
	}
	// --- 手で書き換えられていても、速い順・3 つまでにそろえる ---
	std::ranges::sort(times);
	if (times.size() > kMaxEntries) {
		times.resize(kMaxEntries);
	}
	return times;
}

// ===== 入れる =====
int ClearRanking::Submit(float seconds) {
	std::vector<float> times = Load();
	// 同じタイムなら前の記録を上にする（upper_bound：同じ値の後ろの位置）
	const auto it = std::ranges::upper_bound(times, seconds);
	const int index = static_cast<int>(std::distance(times.begin(), it));
	int rank = -1;
	if (index < static_cast<int>(kMaxEntries)) {
		times.insert(it, seconds);
		if (times.size() > kMaxEntries) {
			times.resize(kMaxEntries);
		}
		Save(times);
		rank = index;
	}
	gLastResult = Result{seconds, rank};
	LogManager::Log(std::format("ClearRanking：{}（{}）", FormatTime(seconds), rank >= 0 ? std::format("{} 位", rank + 1) : "ランク外"));
	return rank;
}

// ===== 今回の結果 =====
std::optional<ClearRanking::Result> ClearRanking::GetLastResult() { return gLastResult; }


//=============================================================================
// 文字にする
//=============================================================================
std::string ClearRanking::FormatTime(float seconds) {
	const int centiseconds = static_cast<int>(std::floor((std::max)(0.0f, seconds) * 100.0f)); // 切り捨て（表示が実際より速く見えないように）
	const int minutes = centiseconds / 6000;
	const int secs = (centiseconds / 100) % 60;
	const int hundredths = centiseconds % 100;
	return std::format("{}:{:02}.{:02}", minutes, secs, hundredths);
}
