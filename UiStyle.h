#pragma once

#include <KamataEngine.h>

// 既存の黒い文字画像と揃える。文字の背後には不透明な氷色の面を置く。
namespace UiStyle {
	inline constexpr KamataEngine::Vector4 kTextColor{0.0f, 0.0f, 0.0f, 1.0f};
	inline constexpr KamataEngine::Vector4 kPanelColor{0.94f, 0.97f, 1.0f, 1.0f};
	inline constexpr KamataEngine::Vector4 kFrameColor{0.12f, 0.23f, 0.36f, 1.0f};
	inline constexpr KamataEngine::Vector4 kGraphColor{0.24f, 0.44f, 0.64f, 1.0f};
	inline constexpr KamataEngine::Vector4 kOwnGraphColor{0.75f, 0.29f, 0.11f, 1.0f};
	inline constexpr KamataEngine::Vector4 kSelectedRowColor{1.0f, 0.91f, 0.68f, 1.0f};
}
