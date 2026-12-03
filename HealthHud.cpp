#include "HealthHud.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <system_error>

using namespace KamataEngine;

void HealthHud::Initialize(int playerMaxHp) {
	Initialize(playerMaxHp, Settings{});
}

void HealthHud::Initialize(int playerMaxHp, const Settings& settings) {
	settings_ = settings;
	settings_.heartsPerRow = (std::max)(1, settings_.heartsPerRow);
	settings_.bossBarBorder = (std::max)(0.0f, settings_.bossBarBorder);
	const uint32_t whiteTexture = TextureManager::Load("white1x1.png");
	playerPanel_.Initialize(settings_.playerPanelPosition, settings_.playerPanelSize);
	bossPanel_.Initialize(settings_.bossPanelPosition, settings_.bossPanelSize);
	font_.Initialize();
	InitializeLabels();
	// 存在しない画像をTextureManagerへ渡すと読み込みエラーになるので、先に確認する。
	std::error_code error;
	hasHeartImage_ = !settings_.heartTexturePath.empty() &&
		std::filesystem::is_regular_file(std::filesystem::path("Resources") / settings_.heartTexturePath, error);
	heartTexture_ = hasHeartImage_ ? TextureManager::Load(settings_.heartTexturePath) : whiteTexture;
	CreateHearts(playerMaxHp);

	const Vector2 position = settings_.bossBarPosition;
	const Vector2 size = settings_.bossBarSize;
	const float border = settings_.bossBarBorder;
	bossBarBorder_.reset(Sprite::Create(whiteTexture, {position.x - border, position.y - border},
	                                  settings_.bossBarBorderColor));
	bossBarBorder_->SetSize({size.x + border * 2.0f, size.y + border * 2.0f});
	bossBarBackground_.reset(Sprite::Create(whiteTexture, position, settings_.bossBarBackgroundColor));
	bossBarBackground_->SetSize(size);
	bossBar_.reset(Sprite::Create(whiteTexture, position, settings_.bossBarColor));
}

void HealthHud::CreateHearts(int playerMaxHp) {
	hearts_.clear();
	hearts_.resize(static_cast<std::size_t>((std::max)(0, playerMaxHp)));
	// 7x6マスのハート。画像を用意するまでの仮表示で、ゲームの体力には影響しない。
	// x / y / 幅 / 高さ。最上段だけ二つに分けてハートのくぼみを作る。
	constexpr std::array<Vector4, kPlaceholderParts> rectangles{{
		{1.0f, 0.0f, 2.0f, 1.0f}, {4.0f, 0.0f, 2.0f, 1.0f},
		{0.0f, 1.0f, 7.0f, 2.0f}, {1.0f, 3.0f, 5.0f, 1.0f},
		{2.0f, 4.0f, 3.0f, 1.0f}, {3.0f, 5.0f, 1.0f, 1.0f}
	}};
	for (std::size_t index = 0; index < hearts_.size(); ++index) {
		const std::size_t columns = static_cast<std::size_t>(settings_.heartsPerRow);
		const Vector2 position{
			settings_.heartPosition.x + static_cast<float>(index % columns) * (settings_.heartSize.x + settings_.heartGap),
			settings_.heartPosition.y + static_cast<float>(index / columns) * (settings_.heartSize.y + settings_.heartGap)
		};
		Heart& heart = hearts_[index];
		if (hasHeartImage_) {
			heart[0].reset(Sprite::Create(heartTexture_, position));
			heart[0]->SetSize(settings_.heartSize);
			continue;
		}
		const Vector2 cell{settings_.heartSize.x / 7.0f, settings_.heartSize.y / 6.0f};
		for (std::size_t part = 0; part < rectangles.size(); ++part) {
			const Vector4& rectangle = rectangles[part];
			heart[part].reset(Sprite::Create(heartTexture_,
			                               {position.x + rectangle.x * cell.x, position.y + rectangle.y * cell.y}));
			heart[part]->SetSize({rectangle.z * cell.x, rectangle.w * cell.y});
		}
	}
}

void HealthHud::Draw(int playerHp, int playerMaxHp, int bossHp, int bossMaxHp, float timeSeconds) {
	const int maxHp = (std::max)(0, playerMaxHp);
	if (hearts_.size() != static_cast<std::size_t>(maxHp)) {
		// 最大HPの設定が変わった場合だけ作り直す。普段は色を変えるだけで再利用する。
		CreateHearts(maxHp);
	}
	// 増えたハートが数行にわたる場合は、タイム欄と重ならないようパネルも広げる。
	const int columns = (std::min)((std::max)(1, maxHp), settings_.heartsPerRow);
	const int rows = maxHp > 0 ? 1 + (maxHp - 1) / settings_.heartsPerRow : 1;
	const float extraHeight = static_cast<float>(rows - 1) * (settings_.heartSize.y + settings_.heartGap);
	const float heartRight = settings_.heartPosition.x + static_cast<float>(columns) * settings_.heartSize.x +
		static_cast<float>(columns - 1) * settings_.heartGap;
	playerPanel_.SetRect(settings_.playerPanelPosition,
		{(std::max)(settings_.playerPanelSize.x, heartRight - settings_.playerPanelPosition.x + 16.0f),
		 settings_.playerPanelSize.y + extraHeight});
	playerPanel_.Draw();
	bossPanel_.Draw();
	const int hp = std::clamp(playerHp, 0, maxHp);
	for (std::size_t index = 0; index < hearts_.size(); ++index) {
		const Vector4 fullColor = hasHeartImage_ ? settings_.fullHeartColor : settings_.placeholderHeartColor;
		const Vector4 color = index < static_cast<std::size_t>(hp) ? fullColor : settings_.emptyHeartColor;
		for (const auto& part : hearts_[index]) {
			if (part) {
				part->SetColor(color);
				part->Draw();
			}
		}
	}

	bossBarBorder_->Draw();
	bossBarBackground_->Draw();
	// 最大HPが不正なときにもゼロ除算しない。HP=0では塗り部分を描かない。
	const float ratio = bossMaxHp > 0
		? static_cast<float>(std::clamp(bossHp, 0, bossMaxHp)) / static_cast<float>(bossMaxHp) : 0.0f;
	if (ratio > 0.0f) {
		bossBar_->SetSize({settings_.bossBarSize.x * ratio, settings_.bossBarSize.y});
		bossBar_->Draw();
	}
	DrawLabels(timeSeconds);
}

void HealthHud::InitializeLabels() {
	auto makeLabel = [](const std::string& path, const Vector2& position, const Vector2& size) {
		std::unique_ptr<Sprite> label(Sprite::Create(TextureManager::Load(path), position));
		label->SetSize(size);
		return label;
	};
	playerLabel_ = makeLabel(settings_.playerLabelPath, settings_.playerLabelPosition, {72.0f, 24.0f});
	playerHpLabel_ = makeLabel(settings_.hpLabelPath, settings_.playerHpLabelPosition, {120.0f, 24.0f});
	bossLabel_ = makeLabel(settings_.bossLabelPath, settings_.bossLabelPosition, {48.0f, 24.0f});
	bossHpLabel_ = makeLabel(settings_.hpLabelPath, settings_.bossHpLabelPosition, {120.0f, 24.0f});
	timeLabel_ = makeLabel(settings_.timeLabelPath, settings_.timeLabelPosition, {72.0f, 24.0f});
	secondsLabel_ = makeLabel(settings_.secondsLabelPath, {}, {54.0f, 18.0f});
}

void HealthHud::DrawLabels(float timeSeconds) {
	playerLabel_->Draw();
	playerHpLabel_->Draw();
	bossLabel_->Draw();
	bossHpLabel_->Draw();
	const int rows = hearts_.empty() ? 1 : 1 + (static_cast<int>(hearts_.size()) - 1) / settings_.heartsPerRow;
	const float extraHeight = static_cast<float>(rows - 1) * (settings_.heartSize.y + settings_.heartGap);
	timeLabel_->SetPosition({settings_.timeLabelPosition.x, settings_.timeLabelPosition.y + extraHeight});
	timeLabel_->Draw();
	char timeText[64];
	std::snprintf(timeText, sizeof(timeText), "%.2f", timeSeconds);
	const float availableWidth = (std::max)(16.0f,
		settings_.playerPanelPosition.x + settings_.playerPanelSize.x - settings_.timeNumberPosition.x - 78.0f);
	const float textWidth = BitmapFont::MeasureText(timeText);
	const float scale = (std::min)(1.0f, availableWidth / textWidth);
	const Vector2 position{settings_.timeNumberPosition.x, settings_.timeNumberPosition.y + extraHeight};
	font_.Print(timeText, position.x, position.y, scale);
	secondsLabel_->SetPosition({position.x + textWidth * scale + 8.0f, position.y + 6.0f});
	secondsLabel_->Draw();
	font_.DrawAll();
}
