#pragma once

#include "UiStyle.h"
#include <algorithm>
#include <memory>

// Sprite描画中に使用する共通パネル。ゲーム背景の色に依存せず黒文字を読めるようにする。
class UiPanel {
public:
	struct Settings {
		KamataEngine::Vector4 fillColor = UiStyle::kPanelColor;
		KamataEngine::Vector4 frameColor = UiStyle::kFrameColor;
		float frameWidth = 2.0f;
	};

	void Initialize(const KamataEngine::Vector2& position, const KamataEngine::Vector2& size) {
		Initialize(position, size, Settings{});
	}

	void Initialize(const KamataEngine::Vector2& position, const KamataEngine::Vector2& size, const Settings& settings) {
		settings_ = settings;
		settings_.frameWidth = (std::max)(0.0f, settings_.frameWidth);
		const uint32_t texture = KamataEngine::TextureManager::Load("white1x1.png");
		frame_.reset(KamataEngine::Sprite::Create(texture, position, settings_.frameColor));
		fill_.reset(KamataEngine::Sprite::Create(texture, position, settings_.fillColor));
		SetRect(position, size);
	}

	void SetRect(const KamataEngine::Vector2& position, const KamataEngine::Vector2& size) {
		const float border = settings_.frameWidth;
		frame_->SetPosition(position);
		frame_->SetSize(size);
		fill_->SetPosition({position.x + border, position.y + border});
		fill_->SetSize({(std::max)(0.0f, size.x - border * 2.0f), (std::max)(0.0f, size.y - border * 2.0f)});
	}

	void Draw() {
		frame_->Draw();
		fill_->Draw();
	}

private:
	Settings settings_{};
	std::unique_ptr<KamataEngine::Sprite> frame_;
	std::unique_ptr<KamataEngine::Sprite> fill_;
};
