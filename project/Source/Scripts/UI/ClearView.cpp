#include "ClearView.h"

#include <cmath>
#include <format>
#include <string>
#include <vector>

#include <HTTEngine/Components/UI/TextComponent.h>
#include <HTTEngine/Components/UI/VectorShapeComponent.h>
#include <HTTEngine/Diagnostics/LogManager.h>
#include <HTTEngine/Math/Easing.h>
#include <HTTEngine/Time/EngineTime.h>

#include "Source/Scripts/Battle/ClearRanking.h"

SCRIPT(ClearView, "UI");

namespace {
// ===== 子の名前 =====
constexpr const char* kTimeName = "Time";       // タイムの欄（と、段のタイムの文字）
constexpr const char* kValueName = "Value";     // 数えるタイムの文字
constexpr const char* kBadgeName = "Badge";     // 札
constexpr const char* kLabelName = "Label";     // 札の文字
constexpr const char* kRankingName = "Ranking"; // ランキングの欄
constexpr const char* kPlateName = "Plate";     // 段の板

constexpr const char* kNewRecordText = "NEW RECORD!"; // 1 位に入った時の札
constexpr const char* kRankInText = "RANK IN!";       // 2・3 位に入った時の札
constexpr const char* kEmptyTime = "-:--.--";         // 記録が無い段

// ===== 文字を書く =====
void SetText(const GameObject& object, const std::string& text) {
	if (TextComponent* component = object.GetComponent<TextComponent>()) {
		component->text = text.c_str();
	}
}

// ===== 大きさを書く（x・y を同じ倍率に）=====
void SetScale(const GameObject& object, float scale) {
	if (object) {
		object.transform.scale = {scale, scale, 1.0f};
	}
}

// ===== 跳ねて出る大きさ（start 秒から seconds 秒かけて 0 → 少し行き過ぎて 1）=====
float PopScale(float time, float start, float seconds) {
	if (seconds <= 0.0f) {
		return (time >= start) ? 1.0f : 0.0f;
	}
	return Ease::OutBack(Ease::Clamp((time - start) / seconds), 0.0f, 1.0f, 2.0f);
}
} // namespace


//=============================================================================
// 初期化・更新
//=============================================================================
// ===== 始め：今回の結果を読み、全部隠してから始める =====
void ClearView::Start() {
	// --- 今回の結果（エディタで画面だけ開いた時など、無ければ 0 秒・ランク外で見せる）---
	if (const std::optional<ClearRanking::Result> result = ClearRanking::GetLastResult()) {
		seconds_ = result->seconds;
		rank_ = result->rank;
	}

	// --- タイムの欄 ---
	const GameObject timeArea = gameObject.FindChild(kTimeName);
	value_ = timeArea.FindChild(kValueName);
	badge_ = timeArea.FindChild(kBadgeName);
	if (!value_ || !badge_) {
		LogManager::Warning("ClearView：Time の子（Value・Badge）のどちらかが見つかりません");
	}
	SetText(value_, ClearRanking::FormatTime(0.0f));
	SetText(badge_.FindChild(kLabelName), (rank_ == 0) ? kNewRecordText : kRankInText);
	SetScale(badge_, 0.0f);

	SetupRanking();
}

// ===== 毎フレーム（画面がゲームを止めているので、止めない時間で進める）=====
void ClearView::Update() {
	time_ += Time::GetRealDeltaTime();
	UpdateRows();
	UpdateCount();
	UpdateBadge();
	UpdateHighlight();
}


//=============================================================================
// 部分ごと
//=============================================================================
// ===== ランキングの段に、タイムを書く =====
void ClearView::SetupRanking() {
	const GameObject ranking = gameObject.FindChild(kRankingName);
	const std::vector<float> times = ClearRanking::Load();
	for (size_t i = 0; i < rows_.size(); ++i) {
		RankRow& row = rows_[i];
		row.root = ranking.FindChild(std::format("Rank{}", i + 1));
		if (!row.root) {
			LogManager::Warning(std::format("ClearView：Ranking の子 Rank{} が見つかりません", i + 1));
			continue;
		}
		row.plate = row.root.FindChild(kPlateName);
		row.time = row.root.FindChild(kTimeName);
		if (const VectorShapeComponent* shape = row.plate.GetComponent<VectorShapeComponent>()) {
			row.plateColor = shape->color;
		}

		// --- タイム（無い段は薄く「-:--.--」）---
		if (TextComponent* text = row.time.GetComponent<TextComponent>()) {
			const bool hasTime = i < times.size();
			text->text = hasTime ? ClearRanking::FormatTime(times[i]).c_str() : kEmptyTime;
			if (!hasTime) {
				text->color = emptyColor_;
			}
			row.timeColor = text->color;
		}
		SetScale(row.root, 0.0f); // 順に跳ねて出す
	}
}

// ===== 段を順に跳ねて出す =====
void ClearView::UpdateRows() {
	for (size_t i = 0; i < rows_.size(); ++i) {
		RankRow& row = rows_[i];
		const float start = rowDelay_ + rowStagger_ * static_cast<float>(i);
		SetScale(row.root, PopScale(time_, start, rowPopSeconds_));
		if (!row.isShown && time_ >= start) {
			row.isShown = true;
			GameSound::Play(rowSound_);
		}
	}
}

// ===== タイムを数え上げる =====
void ClearView::UpdateCount() {
	const float endTime = CountEndTime();
	// --- 数えている間：だんだん遅く数え、一定の間隔で音を鳴らす ---
	if (time_ < endTime) {
		if (time_ < countDelay_) {
			return;
		}
		const float t = (countSeconds_ > 0.0f) ? (time_ - countDelay_) / countSeconds_ : 1.0f;
		SetText(value_, ClearRanking::FormatTime(seconds_ * Ease::OutCubic(t, 0.0f, 1.0f)));
		tickTimer_ -= Time::GetRealDeltaTime();
		if (tickTimer_ <= 0.0f) {
			tickTimer_ = tickInterval_;
			GameSound::Play(tickSound_);
		}
		return;
	}

	// --- 数え終わった瞬間：本当のタイムを書き、音を鳴らす ---
	if (!isCountEnded_) {
		isCountEnded_ = true;
		SetText(value_, ClearRanking::FormatTime(seconds_));
		GameSound::Play(countEndSound_);
		if (rank_ >= 0) {
			GameSound::Play((rank_ == 0) ? newRecordSound_ : rankInSound_);
		}
	}

	// --- 弾んで元の大きさへ ---
	const float t = (punchSeconds_ > 0.0f) ? Ease::Clamp((time_ - endTime) / punchSeconds_) : 1.0f;
	SetScale(value_, Ease::OutCubic(t, punchScale_, 1.0f));
}

// ===== 札を出す・弾ませる（ランキングに入った時だけ）=====
void ClearView::UpdateBadge() {
	// --- 早期リターン ---
	if (rank_ < 0) {
		return;
	}
	const float endTime = CountEndTime();
	const float pulse = 1.0f + badgePulse_ * std::sin((time_ - endTime) * pulseSpeed_);
	SetScale(badge_, PopScale(time_, endTime, badgePopSeconds_) * ((time_ >= endTime + badgePopSeconds_) ? pulse : 1.0f));
}

// ===== 今回の段を光らせる（数え終わってから）=====
void ClearView::UpdateHighlight() {
	// --- 早期リターン ---
	if (rank_ < 0 || rank_ >= static_cast<int>(rows_.size()) || !isCountEnded_) {
		return;
	}
	RankRow& row = rows_[rank_];
	const float glow = 0.5f + 0.5f * std::sin((time_ - CountEndTime()) * pulseSpeed_); // 0〜1 で脈打つ
	if (VectorShapeComponent* shape = row.plate.GetComponent<VectorShapeComponent>()) {
		shape->color = Lerp(row.plateColor, highlightColor_, 0.35f + 0.65f * glow);
	}
	if (TextComponent* text = row.time.GetComponent<TextComponent>()) {
		text->color = highlightText_;
		text->glowWidth = 4.0f + 6.0f * glow;
	}
}

// ===== 数え終わる時刻 =====
float ClearView::CountEndTime() const { return countDelay_ + countSeconds_; }


//=============================================================================
// Inspector に出す・保存する値
//=============================================================================
void ClearView::Fields(ComponentUI& ui) {
	ui.Separator("Ranking Rows");
	ui.Field("Row Delay###rowDelay", rowDelay_, AtLeast(0.0f).Tip("画面を開いてから、ランキングの 1 段目が出るまでの秒"));
	ui.Field("Row Stagger###rowStagger", rowStagger_, AtLeast(0.0f).Tip("次の段が遅れて出る秒"));
	ui.Field("Row Pop Seconds###rowPopSeconds", rowPopSeconds_, AtLeast(0.0f).Tip("段が跳ねて出る秒"));
	ui.ColorField("Empty Color###emptyColor", emptyColor_, Tip("記録が無い段（-:--.--）の文字の色"));
	ui.Separator("Time");
	ui.Field("Count Delay###countDelay", countDelay_, AtLeast(0.0f).Tip("画面を開いてから、タイムを数え始めるまでの秒"));
	ui.Field("Count Seconds###countSeconds", countSeconds_, AtLeast(0.0f).Tip("0 から今回のタイムまで数え上げる秒（だんだん遅く数える）"));
	ui.Field("Tick Interval###tickInterval", tickInterval_, AtLeast(0.01f).Tip("数えている間に Tick Sound を鳴らす間隔（秒）"));
	ui.Field("Punch Scale###punchScale", punchScale_, AtLeast(1.0f).Tip("数え終わった時に、タイムの文字が弾む大きさ（倍率）"));
	ui.Field("Punch Seconds###punchSeconds", punchSeconds_, AtLeast(0.0f).Tip("弾んだ文字が元の大きさに戻る秒"));
	ui.Separator("Badge / Highlight");
	ui.Field("Badge Pop Seconds###badgePopSeconds", badgePopSeconds_, AtLeast(0.0f).Tip("ランキングに入った時、札（NEW RECORD!・RANK IN!）が跳ねて出る秒"));
	ui.Field("Pulse Speed###pulseSpeed", pulseSpeed_, AtLeast(0.0f).Tip("札と今回の段が脈打つ速さ（ラジアン／秒。6 で 1 秒に約 1 回）"));
	ui.Field("Badge Pulse###badgePulse", badgePulse_, AtLeast(0.0f).Tip("札が脈打つ大きさ（倍率の幅。0.06 で ±6%）"));
	ui.ColorField("Highlight Color###highlightColor", highlightColor_, Tip("今回のタイムの段の板が光る色"));
	ui.ColorField("Highlight Text###highlightText", highlightText_, Tip("今回のタイムの段の文字の色"));
	ui.Separator("Sounds");
	GameSound::CueField(ui, "Row Sound", "rowSound", rowSound_, "ランキングの段が出た時");
	GameSound::CueField(ui, "Tick Sound", "tickSound", tickSound_, "タイムを数えている間（Tick Interval ごと）");
	GameSound::CueField(ui, "Count End Sound", "countEndSound", countEndSound_, "タイムを数え終わった時");
	GameSound::CueField(ui, "New Record Sound", "newRecordSound", newRecordSound_, "1 位に入った時（数え終わった時に重ねて鳴らす）");
	GameSound::CueField(ui, "Rank In Sound", "rankInSound", rankInSound_, "2・3 位に入った時");
}
