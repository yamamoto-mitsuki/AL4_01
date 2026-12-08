#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include <HTTEngine/ECS/Script.h>

//=============================================================================
// メニュー（項目を選んで決める画面）の共通部分
//=============================================================================

/// <summary>
/// メニューの共通部分。これだけでは付けられない（SCRIPT で登録しない。タイトル・リザルト・ポーズが派生する）
/// <para>項目は、子の Items の子（有効な物だけ。Hierarchy の上から順）。何をするかは派生クラスの Decide が、項目の Entity の名前で決める</para>
/// <para>項目には UI State と Vector Shape（マウスの当たりの形）を付ける。選んだ見た目は UI State の Selected・Hover の Timeline で作る</para>
/// <para>キー・パッド：UIUp・UIDown で選ぶ / UISubmit で決める / UICancel で戻る。マウス：乗せると選ぶ・クリックで決める</para>
/// <para>メニューが有効な間は、マウスのカーソルを出して閉じ込めない（照準が隠していても、マウスで選べるように）。無効になったら元の頼みに戻す</para>
/// </summary>
class MenuBase : public Script {
public:
	void OnEnable() final;  // カーソルを出す（前の頼みは覚えておく。派生では書かない）
	void Start() final;     // 入力を受ける準備（派生では書かない。最初に何かするなら OnStart）
	void Update() final;    // 入力 → 選ぶ・決める・戻る（派生では書かない。何をするかは下の virtual で）
	void OnDisable() final; // カーソルを OnEnable の前の頼みに戻す（派生では書かない）
	void Fields(ComponentUI& ui) override;

protected:
	// ===== 派生クラスで書く =====
	// 最初の Update の前に1回（Start の代わり。最初に選ぶ項目を Select で決めるなど）
	virtual void OnStart() {}
	// 決めた。itemName は項目の Entity の名前。true を返すと、もう入力を受けない（幕が閉じる間に二度押ししないように）
	virtual bool Decide(const std::string& itemName) = 0;
	// 戻る（IsCancelTriggered が true のとき）。何もしない画面は書かない。true を返すと、もう入力を受けない（画面を閉じたなど）
	virtual bool OnCancel() { return false; }
	// 戻るを押したか（ふつうは UICancel だけ。ポーズ画面は、開いたボタンでも閉じられるように足す）
	virtual bool IsCancelTriggered() const;
	// 毎フレームの最後（選ぶ・決めるの後）。selectedName は選んでいる項目の Entity の名前、canInput は入力を受けてよいか
	// 設定画面のように、選んだ項目の値を左右で変える・項目の見た目に値を出す画面が書く
	virtual void OnMenuUpdate([[maybe_unused]] const std::string& selectedName, [[maybe_unused]] bool canInput) {}
	// 入力を受けない間か（上に設定画面を重ねて開いている間など。true の間は選ぶ・決める・戻るを見ない）
	virtual bool IsInputBlocked() const { return false; }

	// ===== 派生クラスから使う =====
	// 選ぶ項目を決める（多すぎる番号は、次の Update で項目の数に収める）
	void Select(int index);
	int GetSelected() const { return selected_; }
	// 幕を閉じてシーンを替える（シーンが無いときは警告を出して false。メニューはそのまま使える）
	static bool OpenScene(const std::string& sceneName);
	// 幕を閉じて、今のシーンを最初からやり直す（替えられたら true）
	static bool RestartScene();

private:
	// 項目の並び（子の Items の、有効な子。Hierarchy の上から順）
	std::vector<Handle<Entity>> CollectItems() const;
	// マウス：乗った項目を選ぶ・クリックした項目を決める（決めたら true）
	bool HandleMouse(const std::vector<Handle<Entity>>& items);
	// キー・パッド：選ぶ・決める・戻る
	void HandleKeys(const std::vector<Handle<Entity>>& items);
	// index の項目を決める
	void TryDecide(const std::vector<Handle<Entity>>& items, int index);
	// 項目の UI State の Use Mouse を書く（キーで選んだ後、マウスを動かすまで切る）
	void ApplyMouseUse(const std::vector<Handle<Entity>>& items) const;
	// 決めた項目の上で、Decide Timeline を流す（選んでいなければ何もしない）
	void PlayDecideTimeline(Handle<Entity> item) const;

	// ===== Inspector で変える値 =====
	uint32_t decideTimeline_ = 0; // 決めたときに、決めた項目の上で1回流す .timeline（Script の層・止めない時間。選ばなければ流さない）

	// ===== 実行中だけの値 =====
	int selected_ = 0;                 // 選んでいる項目（上から 0, 1, …）
	int lastHovered_ = -1;             // 前のフレームにマウスが乗っていた項目（-1：どれにも乗っていない）
	Vector2 lastMousePosition_ = {0.0f, 0.0f}; // 前のフレームのマウスの位置（ウィンドウの中。動かしたときだけカーソルの音を鳴らす）
	bool isReady_ = false;             // 入力を受けてよい（最初の1フレームは受けない。前の画面の決定ボタンで、そのまま決めないように）
	bool isMouseIgnored_ = false;      // キーで選んだ後、マウスを動かすまでマウスを見ない（止まったマウスの下の項目が光らないように）
	bool isDecided_ = false;          // もう決めた（もう入力を受けない）
	bool savedCursorVisible_ = true;   // OnEnable の前に頼まれていた「カーソルを出す」（OnDisable で戻す）
	bool savedCursorConfined_ = false; // OnEnable の前に頼まれていた「カーソルを閉じ込める」（OnDisable で戻す）
};
