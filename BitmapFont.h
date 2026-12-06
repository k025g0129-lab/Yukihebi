#pragma once

#include <KamataEngine.h>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "UiStyle.h"

// Resources/Image の文字一覧PNGを切り出す。OSのフォントをゲーム実行時に要求しない。
// 各シーンが所有し、Sprite::PreDraw / PostDraw の間で DrawAll を呼ぶ。
class BitmapFont {
public:
	static constexpr float kFontWidth = 16.0f;
	static constexpr float kFontHeight = 24.0f;

	void Initialize();
	void Print(const std::string& text, float x, float y, float scale = 1.0f);
	void DrawAll();
	void SetColor(const KamataEngine::Vector4& color) { color_ = color; }
	static float MeasureText(const std::string& text, float scale = 1.0f);

private:
	// タイム・順位・割合と、ゲームオーバーの文言に使う文字だけを収録する。
	// GenerateBitmapFont.ps1 もこの一覧と寸法を読み、同じ順に画像化する。
	static constexpr std::string_view kCharacters = "0123456789./%ABEGHIMORSTUVY";
	static constexpr int kAtlasColumns = 10;
	static constexpr float kCellWidth = 32.0f;
	static constexpr float kCellHeight = 48.0f;
	// エンジンの1フレーム1024 Sprite制限に、HUDとランキングの棒の分を残す。
	static constexpr std::size_t kMaxGlyphCount = 768;
	// 数字と細い記号は余白を詰める。配置計算もこの送り幅を使う。
	static float CharacterAdvance(unsigned char character);

	uint32_t texture_ = 0;
	std::vector<std::unique_ptr<KamataEngine::Sprite>> glyphs_;
	std::size_t glyphCount_ = 0;
	KamataEngine::Vector4 color_ = UiStyle::kTextColor;
};
