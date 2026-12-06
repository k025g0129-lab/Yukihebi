#pragma once
#include <array>
#include <memory>
#include <numbers>
#include "KamataEngine.h"
#include "Ranking.h"
#include "BitmapFont.h"
#include "UiPanel.h"
#include "SceneBgm.h"

class ClearScene {
public:
	//初期化
	// ranking は表示に使うだけ。送信と更新は main 側で行う。
	void Initialize(float ClearTime, const Ranking* ranking = nullptr, int clearMilliseconds = 0);

	//更新
	void Update();

	//描画
	void Draw();

	//デストラクタ
	~ClearScene();

	//終了
	bool IsClear() const { return clearScened_; }

private:
	SceneBgm bgm_;
	// 同じ画像でも表示箇所ごとにSpriteを持ち、位置やサイズを独立して設定する。
	enum class LabelId {
		kTime, kSeconds, kPlayer, kRank, kRanking, kTop, kLoading, kFailed, kNoRank,
		kRankPeople, kRankingPlayer, kGraphPlayer, kDistributionTime, kDistributionRanking,
		kGraphPeople, kFast, kSlow, kFastSeconds, kSlowSeconds, kCount
	};
	void InitializeLabels();
	void DrawLabel(LabelId id, const KamataEngine::Vector2& position, const KamataEngine::Vector2& size);
	// 記録が揃っていれば、区間ごとの人数から棒の位置と大きさを決める。
	void UpdateGraph();

	//クリア画面終了フラグ
	bool clearScened_ = false;

	float ClearTime_;
	const Ranking* ranking_ = nullptr;
	int clearMilliseconds_ = 0;
	KamataEngine::Sprite* sprite = nullptr;
	//CLEARイメージ
	uint32_t CLEARImage = 0;
	// 棒グラフ。棒1本ごとにSpriteを持つ（Spriteは位置・大きさ・色を1組しか持てない）。
	static constexpr int kBarCount = 100;
	// 土台画像の見出しと下部ボタンの間に、上段の記録と下段の分布を収める。
	static constexpr float kGraphLeft = 80.0f;
	static constexpr float kGraphBottom = 600.0f;
	static constexpr float kGraphWidth = 1120.0f;
	static constexpr float kGraphHeight = 72.0f;
	static constexpr float kBarGap = 1.0f;
	std::array<std::unique_ptr<KamataEngine::Sprite>, kBarCount> bars_{};
	Ranking::Histogram histogram_{};
	int ownBarIndex_ = 0;
	bool graphVisible_ = false;
	BitmapFont font_;
	std::array<std::unique_ptr<KamataEngine::Sprite>, static_cast<std::size_t>(LabelId::kCount)> labels_{};
	std::array<std::unique_ptr<KamataEngine::Sprite>, 3> rankingUnits_{};
	std::array<std::unique_ptr<KamataEngine::Sprite>, 3> rankingSeconds_{};
	UiPanel summaryPanel_;
	UiPanel rankingPanel_;
	UiPanel distributionPanel_;
	std::unique_ptr<KamataEngine::Sprite> selectedRow_;
	std::unique_ptr<KamataEngine::Sprite> graphBaseline_;
	std::unique_ptr<KamataEngine::Sprite> xboxReturnGuide_;
};
