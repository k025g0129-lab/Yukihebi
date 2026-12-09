#include "ClearScene.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include "XboxController.h"

using namespace KamataEngine;

namespace {
	// 数字だけを作る。「びょう」はImageフォルダーの日本語画像を横に配置する。
	std::string FormatMilliseconds(int milliseconds) {
		char text[32];
		std::snprintf(text, sizeof(text), "%d.%03d", milliseconds / 1000, milliseconds % 1000);
		return text;
	}

	constexpr Vector4 kBarColor = UiStyle::kGraphColor;
	constexpr Vector4 kOwnBarColor = UiStyle::kOwnGraphColor;

	// 1280x720の土台画像に合わせる。左は自分の記録、右は上位3位、下は分布。
	constexpr float kSummaryLeft = 96.0f;
	constexpr float kSummaryWidth = 480.0f;
	constexpr float kRankingLeft = 688.0f;
	constexpr float kRankingRight = 1168.0f;
	constexpr float kRankingRowTop = 286.0f;
	constexpr float kRankingRowStep = 54.0f;

	float TextWidth(const std::string& text, float scale) {
		return BitmapFont::MeasureText(text, scale);
	}

	void PrintRightAligned(BitmapFont& font, const std::string& text, float right, float y, float scale) {
		font.Print(text, right - TextWidth(text, scale), y, scale);
	}

	// 桁数が増えても隣の項目へ重ならないよう、指定幅を超える場合だけ縮める。
	float PrintFitted(BitmapFont& font, const std::string& text, float x, float y, float width, float scale) {
		if (!text.empty()) {
			scale = (std::min)(scale, width / TextWidth(text, 1.0f));
		}
		font.Print(text, x, y, scale);
		return scale;
	}
} // namespace

void ClearScene::Initialize(const float ClearTime, const Ranking* ranking, int clearMilliseconds) {
	clearScened_ = false;
	ClearTime_ = ClearTime;
	ranking_ = ranking;
	clearMilliseconds_ = clearMilliseconds;
	graphVisible_ = false;
	font_.Initialize();
	InitializeLabels();
	CLEARImage = TextureManager::Load("Image/CLEARImage.png");
	delete sprite;
	sprite = Sprite::Create(CLEARImage, {0.0f, 0.0f});
	// 土台画像のSpace案内を、Xbox接続中だけAボタンの画像で覆う。
	xboxReturnGuide_.reset(Sprite::Create(TextureManager::Load("Image/XboxClearReturn.png"), {384.0f, 640.0f}));
	xboxReturnGuide_->SetSize({512.0f, 68.0f});
	// 白い1x1の画像を引き伸ばして棒にする。
	const uint32_t texture = TextureManager::Load("white1x1.png");
	summaryPanel_.Initialize({64.0f, 208.0f}, {552.0f, 248.0f});
	rankingPanel_.Initialize({656.0f, 208.0f}, {560.0f, 248.0f});
	distributionPanel_.Initialize({64.0f, 464.0f}, {1152.0f, 176.0f});
	selectedRow_.reset(Sprite::Create(texture, {}, UiStyle::kSelectedRowColor));
	selectedRow_->SetSize({528.0f, 42.0f});
	graphBaseline_.reset(Sprite::Create(texture, {kGraphLeft, kGraphBottom}, UiStyle::kFrameColor));
	graphBaseline_->SetSize({kGraphWidth, 2.0f});
	for (std::unique_ptr<Sprite>& bar : bars_) {
		bar.reset(Sprite::Create(texture, {kGraphLeft, kGraphBottom}, kBarColor));
	}
	// クリアBGM: WAVのパス・音量・ループ。例: "sound/ClearBGM.wav"。空欄は無音。
	bgm_.Play("Resources/sound/CLEAR.wav", 0.5f, true);
}

ClearScene::~ClearScene() {
	delete sprite;
}

void ClearScene::InitializeLabels() {
	// 既存の文字画像を使う。並びはLabelIdの順序に対応させる。
	constexpr std::array<const char*, static_cast<std::size_t>(LabelId::kCount)> paths{
		{
			"Image/Timer.png", "Image/byou.png", "Image/anata.png", "Image/zyunni.png",
			"Image/ranking.png", "Image/uekara.png", "Image/loading.png", "Image/sippai.png", "Image/None.png",
			"Image/hito.png", "Image/anata.png", "Image/anata.png", "Image/Timer.png", "Image/ranking.png",
			"Image/hito.png", "Image/High.png", "Image/low.png", "Image/byou.png", "Image/byou.png"
		}
	};
	for (std::size_t index = 0; index < paths.size(); ++index) {
		labels_[index].reset(Sprite::Create(TextureManager::Load(paths[index]), {}));
	}
	const uint32_t unitTexture = TextureManager::Load("Image/kurai.png");
	const uint32_t secondsTexture = TextureManager::Load("Image/byou.png");
	for (std::size_t index = 0; index < rankingUnits_.size(); ++index) {
		rankingUnits_[index].reset(Sprite::Create(unitTexture, {}));
		rankingSeconds_[index].reset(Sprite::Create(secondsTexture, {}));
	}
}

void ClearScene::DrawLabel(LabelId id, const Vector2& position, const Vector2& size) {
	Sprite* label = labels_[static_cast<std::size_t>(id)].get();
	label->SetPosition(position);
	label->SetSize(size);
	label->Draw();
}

void ClearScene::Update() {
	// 次の画面へ進む操作はSpaceに統一する。
	if (Input::GetInstance()->TriggerKey(DIK_SPACE) ||
		XboxController::GetInstance().IsTriggered(XboxController::Action::Confirm)) {
		clearScened_ = true;
	}
	UpdateGraph();
}

void ClearScene::UpdateGraph() {
	graphVisible_ = false;
	// 送信後の再取得が終わるまでは、自分の記録が入っていないので描かない。
	if (ranking_ == nullptr || ranking_->IsLoading() || ranking_->HasFailed()) {
		return;
	}
	histogram_ = ranking_->GetHistogram(kBarCount);
	if (histogram_.counts.empty()) {
		return;
	}
	const int maxCount = *std::max_element(histogram_.counts.begin(), histogram_.counts.end());
	ownBarIndex_ = histogram_.IndexOf(clearMilliseconds_);

	constexpr float step = kGraphWidth / static_cast<float>(kBarCount);
	constexpr float barWidth = step - kBarGap;
	for (int index = 0; index < kBarCount; ++index) {
		const int count = histogram_.counts[static_cast<std::size_t>(index)];
		// 1人でもいれば見えるよう、最低2px の高さにする。
		const float height = count > 0
			                     ? (std::max)(
				                     2.0f, kGraphHeight * static_cast<float>(count) / static_cast<float>(maxCount))
			                     : 0.0f;
		Sprite* bar = bars_[static_cast<std::size_t>(index)].get();
		bar->SetPosition({kGraphLeft + step * static_cast<float>(index), kGraphBottom - height});
		bar->SetSize({barWidth, height});
		// 自分の記録が入る棒だけ色を変える。
		bar->SetColor(index == ownBarIndex_ ? kOwnBarColor : kBarColor);
	}
	graphVisible_ = true;
}

void ClearScene::Draw() {
	Sprite::PreDraw();
	if (sprite != nullptr) {
		sprite->Draw();
	}
	summaryPanel_.Draw();
	rankingPanel_.Draw();
	distributionPanel_.Draw();
	if (graphVisible_) {
		for (const std::unique_ptr<Sprite>& bar : bars_) {
			bar->Draw();
		}
	}
	// 「ゲームクリア！」と戻る案内は土台画像に入っているので、動的な記録だけ重ねる。
	DrawLabel(LabelId::kTime, {kSummaryLeft, 232.0f}, {96.0f, 32.0f});
	char clearTimeText[64];
	std::snprintf(clearTimeText, sizeof(clearTimeText), "%.3f", ClearTime_);
	const float timeScale = PrintFitted(font_, clearTimeText, kSummaryLeft, 280.0f, kSummaryWidth - 108.0f, 3.0f);
	DrawLabel(LabelId::kSeconds, {kSummaryLeft + TextWidth(clearTimeText, timeScale) + 12.0f, 320.0f}, {96.0f, 32.0f});
	DrawLabel(LabelId::kPlayer, {kSummaryLeft, 380.0f}, {72.0f, 24.0f});
	DrawLabel(LabelId::kRank, {176.0f, 380.0f}, {96.0f, 24.0f});
	DrawLabel(LabelId::kRanking, {kRankingLeft, 232.0f}, {160.0f, 32.0f});
	if (ranking_ != nullptr) {
		// 送信と再取得が終わるまでは読み込み中。失敗したら分かるように出す。
		if (ranking_->IsLoading()) {
			DrawLabel(LabelId::kLoading, {288.0f, 380.0f}, {224.0f, 32.0f});
		}
		else if (ranking_->HasFailed()) {
			DrawLabel(LabelId::kFailed, {288.0f, 380.0f}, {128.0f, 32.0f});
		}
		else {
			const int rank = ranking_->FindRank(clearMilliseconds_);
			if (rank > 0) {
				const std::string rankText = std::to_string(rank) + " / " + std::to_string(ranking_->GetRecordCount());
				const float rankScale = PrintFitted(font_, rankText, 288.0f, 380.0f, 200.0f, 1.25f);
				DrawLabel(LabelId::kRankPeople, {296.0f + TextWidth(rankText, rankScale), 386.0f}, {36.0f, 18.0f});
			}
			else {
				DrawLabel(LabelId::kNoRank, {288.0f, 380.0f}, {64.0f, 32.0f});
			}
			char percent[32];
			std::snprintf(percent, sizeof(percent), "%.1f%%", ranking_->GetTopPercent(clearMilliseconds_));
			DrawLabel(LabelId::kTop, {kSummaryLeft, 426.0f}, {96.0f, 24.0f});
			font_.Print(percent, 208.0f, 426.0f);
		}
		const std::vector<int>& top3 = ranking_->GetTop3();
		for (std::size_t index = 0; index < top3.size(); ++index) {
			const float y = kRankingRowTop + kRankingRowStep * static_cast<float>(index);
			if (top3[index] == clearMilliseconds_) {
				selectedRow_->SetPosition({672.0f, y - 6.0f});
				selectedRow_->Draw();
			}
			font_.Print(std::to_string(index + 1), kRankingLeft, y, 1.25f);
			rankingUnits_[index]->SetPosition({kRankingLeft + 28.0f, y + 6.0f});
			rankingUnits_[index]->SetSize({24.0f, 24.0f});
			rankingUnits_[index]->Draw();
			if (top3[index] == clearMilliseconds_) {
				DrawLabel(LabelId::kRankingPlayer, {kRankingLeft + 72.0f, y + 6.0f}, {72.0f, 24.0f});
			}
			PrintRightAligned(font_, FormatMilliseconds(top3[index]), kRankingRight - 88.0f, y, 1.25f);
			rankingSeconds_[index]->SetPosition({kRankingRight - 72.0f, y + 6.0f});
			rankingSeconds_[index]->SetSize({72.0f, 24.0f});
			rankingSeconds_[index]->Draw();
		}
	}
	else {
		DrawLabel(LabelId::kNoRank, {288.0f, 380.0f}, {64.0f, 32.0f});
	}

	if (graphVisible_) {
		DrawLabel(LabelId::kDistributionTime, {kGraphLeft, 476.0f}, {72.0f, 24.0f});
		DrawLabel(LabelId::kDistributionRanking, {kGraphLeft + 88.0f, 476.0f}, {120.0f, 24.0f});
		constexpr float graphRight = kGraphLeft + kGraphWidth;
		PrintRightAligned(font_, std::to_string(ranking_->GetRecordCount()), graphRight - 48.0f, 476.0f, 0.875f);
		DrawLabel(LabelId::kGraphPeople, {graphRight - 36.0f, 482.0f}, {36.0f, 18.0f});
		graphBaseline_->Draw();

		// 自分の棒の上に印を付ける。
		constexpr float step = kGraphWidth / static_cast<float>(kBarCount);
		const float ownHeight = bars_[static_cast<std::size_t>(ownBarIndex_)]->GetSize().y;
		const float ownCenterX = kGraphLeft + step * static_cast<float>(ownBarIndex_) + (step - kBarGap) * 0.5f;
		constexpr float ownLabelWidth = 72.0f;
		const float ownLabelX = std::clamp(ownCenterX - ownLabelWidth * 0.5f,
		                                   kGraphLeft, kGraphLeft + kGraphWidth - ownLabelWidth);
		DrawLabel(LabelId::kGraphPlayer, {ownLabelX, kGraphBottom - ownHeight - 24.0f}, {ownLabelWidth, 24.0f});

		// 横軸の両端に、全記録の最速と最遅を表示する。
		constexpr float axisY = kGraphBottom + 8.0f;
		const std::string fastTime = FormatMilliseconds(histogram_.minValue);
		DrawLabel(LabelId::kFast, {kGraphLeft, axisY}, {72.0f, 24.0f});
		font_.Print(fastTime, kGraphLeft + 80.0f, axisY, 0.75f);
		DrawLabel(LabelId::kFastSeconds, {kGraphLeft + 88.0f + TextWidth(fastTime, 0.75f), axisY + 6.0f},
		          {54.0f, 18.0f});
		const std::string slowTime = FormatMilliseconds(histogram_.maxValue);
		DrawLabel(LabelId::kSlow, {graphRight - 72.0f, axisY}, {72.0f, 24.0f});
		DrawLabel(LabelId::kSlowSeconds, {graphRight - 134.0f, axisY + 6.0f}, {54.0f, 18.0f});
		PrintRightAligned(font_, slowTime, graphRight - 142.0f, axisY, 0.75f);
	}
	font_.DrawAll();
	if (XboxController::GetInstance().IsConnected()) {
		xboxReturnGuide_->Draw();
	}
	Sprite::PostDraw();
}
