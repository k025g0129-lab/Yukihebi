#include "BitmapFont.h"

#include <algorithm>

using namespace KamataEngine;

void BitmapFont::Initialize() {
	texture_ = TextureManager::Load("Image/UtaminYuki0Bold.png");
	glyphs_.clear();
	glyphCount_ = 0;
}

void BitmapFont::Print(const std::string& text, float x, float y, float scale) {
	if (scale <= 0.0f) {
		return;
	}
	const float startX = x;
	for (const unsigned char character : text) {
		const float advance = CharacterAdvance(character) * scale;
		if (character == '\n') {
			x = startX;
			y += kFontHeight * scale;
			continue;
		}
		if (character == ' ') {
			x += advance;
			continue;
		}
		if (glyphCount_ >= kMaxGlyphCount) {
			break;
		}
		// 今回置き換える表示はすべてASCII。未収録文字は範囲外を参照せず ? にする。
		const int code = character >= kFirstCharacter && character <= kLastCharacter ? character : '?';
		const int index = code - kFirstCharacter;
		if (glyphCount_ == glyphs_.size()) {
			glyphs_.emplace_back(Sprite::Create(texture_, {}));
		}
		Sprite* glyph = glyphs_[glyphCount_++].get();
		glyph->SetTextureRect({static_cast<float>(index % kAtlasColumns) * kCellWidth,
		                       static_cast<float>(index / kAtlasColumns) * kCellHeight},
		                      {kCellWidth, kCellHeight});
		glyph->SetPosition({x + (advance - kFontWidth * scale) * 0.5f, y});
		glyph->SetColor(color_);
		glyph->SetSize({kFontWidth * scale, kFontHeight * scale});
		x += advance;
	}
}

float BitmapFont::CharacterAdvance(unsigned char character) {
	if (character >= '0' && character <= '9') {
		return 12.0f;
	}
	if (character == ' ') {
		return 8.0f;
	}
	switch (character) {
	case '.': case ',': case ':': case ';': case '!': case '|':
		return 6.0f;
	default:
		return kFontWidth;
	}
}

float BitmapFont::MeasureText(const std::string& text, float scale) {
	float lineWidth = 0.0f;
	float width = 0.0f;
	for (const unsigned char character : text) {
		if (character == '\n') {
			width = (std::max)(width, lineWidth);
			lineWidth = 0.0f;
			continue;
		}
		lineWidth += CharacterAdvance(character) * scale;
	}
	return (std::max)(width, lineWidth);
}

void BitmapFont::DrawAll() {
	for (std::size_t index = 0; index < glyphCount_; ++index) {
		glyphs_[index]->Draw();
	}
	// Spriteは再利用し、次のフレームでは現在の文字列だけを登録する。
	glyphCount_ = 0;
}
