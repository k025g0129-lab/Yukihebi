#pragma once

#include <KamataEngine.h>
#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "BitmapFont.h"
#include "UiPanel.h"

// Player / Boss を直接参照せず、渡された体力を画面上に表示する部品。
class HealthHud {
public:
	struct Settings {
		// 透明背景のハートを1個描いたPNG。未配置なら矩形を組み合わせた仮表示にする。
		std::string heartTexturePath = "Image/Heart.png";
		KamataEngine::Vector2 heartPosition{32.0f, 48.0f};
		KamataEngine::Vector2 heartSize{32.0f, 32.0f};
		float heartGap = 8.0f;
		int heartsPerRow = 8;
		KamataEngine::Vector2 playerPanelPosition{16.0f, 8.0f};
		KamataEngine::Vector2 playerPanelSize{336.0f, 128.0f};
		KamataEngine::Vector2 bossPanelPosition{768.0f, 8.0f};
		KamataEngine::Vector2 bossPanelSize{496.0f, 80.0f};
		KamataEngine::Vector2 playerLabelPosition{32.0f, 16.0f};
		KamataEngine::Vector2 playerHpLabelPosition{116.0f, 16.0f};
		KamataEngine::Vector2 bossLabelPosition{800.0f, 16.0f};
		KamataEngine::Vector2 bossHpLabelPosition{864.0f, 16.0f};
		KamataEngine::Vector2 timeLabelPosition{32.0f, 96.0f};
		KamataEngine::Vector2 timeNumberPosition{120.0f, 96.0f};
		std::string playerLabelPath = "Image/anata.png";
		std::string hpLabelPath = "Image/hp.png";
		std::string bossLabelPath = "Image/BossLabel.png";
		std::string timeLabelPath = "Image/Timer.png";
		std::string secondsLabelPath = "Image/byou.png";
		KamataEngine::Vector4 fullHeartColor{1.0f, 1.0f, 1.0f, 1.0f};
		KamataEngine::Vector4 emptyHeartColor{0.22f, 0.25f, 0.32f, 0.75f};
		KamataEngine::Vector4 placeholderHeartColor{1.0f, 0.25f, 0.4f, 1.0f};
		KamataEngine::Vector2 bossBarPosition{800.0f, 48.0f};
		KamataEngine::Vector2 bossBarSize{448.0f, 24.0f};
		float bossBarBorder = 3.0f;
		KamataEngine::Vector4 bossBarBorderColor = UiStyle::kFrameColor;
		KamataEngine::Vector4 bossBarBackgroundColor{0.72f, 0.8f, 0.88f, 1.0f};
		KamataEngine::Vector4 bossBarColor{1.0f, 0.3f, 0.22f, 1.0f};
	};

	void Initialize(int playerMaxHp);
	void Initialize(int playerMaxHp, const Settings& settings);
	// Sprite::PreDraw / PostDraw の間で呼ぶ。死亡したフレームも最新HPで表示する。
	void Draw(int playerHp, int playerMaxHp, int bossHp, int bossMaxHp, float timeSeconds = 0.0f);

private:
	static constexpr std::size_t kPlaceholderParts = 6;
	using Heart = std::array<std::unique_ptr<KamataEngine::Sprite>, kPlaceholderParts>;
	void CreateHearts(int playerMaxHp);
	void InitializeLabels();
	void DrawLabels(float timeSeconds);

	Settings settings_{};
	uint32_t heartTexture_ = 0;
	bool hasHeartImage_ = false;
	std::vector<Heart> hearts_;
	std::unique_ptr<KamataEngine::Sprite> bossBarBorder_;
	std::unique_ptr<KamataEngine::Sprite> bossBarBackground_;
	std::unique_ptr<KamataEngine::Sprite> bossBar_;
	UiPanel playerPanel_;
	UiPanel bossPanel_;
	BitmapFont font_;
	std::unique_ptr<KamataEngine::Sprite> playerLabel_;
	std::unique_ptr<KamataEngine::Sprite> playerHpLabel_;
	std::unique_ptr<KamataEngine::Sprite> bossLabel_;
	std::unique_ptr<KamataEngine::Sprite> bossHpLabel_;
	std::unique_ptr<KamataEngine::Sprite> timeLabel_;
	std::unique_ptr<KamataEngine::Sprite> secondsLabel_;
};
