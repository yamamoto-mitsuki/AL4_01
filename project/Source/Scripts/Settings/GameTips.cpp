#include "GameTips.h"

#include <array>
#include <random>

#include <HTTEngine/Input/InputManager.h>
#include <HTTEngine/UI/GlobalVariables.h>

namespace {
const std::string kGroupName = "GameTips";   // Settings のウィンドウのグループ（Parameters/GameTips/ に保存）
const std::string kTextItem = "Text";        // 項目：キーボードで遊ぶときの文
const std::string kPadTextItem = "Pad Text"; // 項目：コントローラーがつながっているときの文（空なら Text）
constexpr int kPadIndex = 0;                 // 見るコントローラー（1 人用なので 0 番だけ）

// ===== Tips 1 つの始めの値（保存したファイルが無いときに使う）=====
struct TipDefaults {
	std::string text;    // キーボードで遊ぶときの文
	std::string padText; // コントローラーがつながっているときの文（空なら text）
};

// 並べた順に Settings のカテゴリ「Tip 1」「Tip 2」…になる
const std::array<TipDefaults, 3> kDefaults = {
    {
     {"カーソルが黒猫に触れてしまうと、しばらくカーソルが動かせなくなる！", ""},
     {"危険な攻撃は Space で回避！", "危険な攻撃は A で回避！"},
     {"ジャストタイミングで回避すると、自動で反撃の魔法を撃つ！", ""},
     }
};

int lastPicked = -1; // 前に選んだ番号（続けて同じ物を出さないように。まだなら -1）

// Settings のカテゴリの名前（1 から数える）
std::string CategoryName(size_t index) { return "Tip " + std::to_string(index + 1); }

// 乱数（起動ごとに違う並びにする）
std::mt19937& GetRandom() {
	static std::mt19937 random{std::random_device{}()};
	return random;
}
} // namespace


//=============================================================================
// 初期化
//=============================================================================
void GameTips::Initialize() {
	GlobalVariables* gv = GlobalVariables::GetInstance();
	for (size_t i = 0; i < kDefaults.size(); ++i) {
		gv->Group(kGroupName).Category(CategoryName(i)).Add<std::string>(kTextItem, kDefaults[i].text).Add<std::string>(kPadTextItem, kDefaults[i].padText);
	}
}


//=============================================================================
// 選ぶ
//=============================================================================
std::string GameTips::PickRandom() {
	// --- 番号を選ぶ（2 つ以上あれば、前と同じ番号は避ける：1 つ少ない範囲で選び、前の番号以上なら 1 つずらす）---
	const int count = static_cast<int>(kDefaults.size());
	int index = 0;
	if (count >= 2 && lastPicked >= 0) {
		index = std::uniform_int_distribution<int>(0, count - 2)(GetRandom());
		if (index >= lastPicked) {
			++index;
		}
	} else {
		index = std::uniform_int_distribution<int>(0, count - 1)(GetRandom());
	}
	lastPicked = index;

	// --- 文：コントローラーがつながっていて Pad Text があれば、そちら ---
	const GlobalVariables* gv = GlobalVariables::GetInstance();
	const std::string category = CategoryName(static_cast<size_t>(index));
	if (InputManager::IsGamepadConnected(kPadIndex)) {
		std::string padText = gv->Get<std::string>(kGroupName, category, kPadTextItem);
		if (!padText.empty()) {
			return padText;
		}
	}
	return gv->Get<std::string>(kGroupName, category, kTextItem);
}
