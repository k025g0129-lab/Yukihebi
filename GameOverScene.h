#pragma once
#include <KamataEngine.h>
#include "BitmapFont.h"
#include "SceneBgm.h"
#include "UiPanel.h"

class GameOverScene {
public:
	void Initialize();
	void Update();
	void Draw();
	bool IsRetryRequested() const { return retryRequested_; }
	bool IsTitleRequested() const { return titleRequested_; }

private:
	SceneBgm bgm_;
	bool retryRequested_ = false;
	bool titleRequested_ = false;
	BitmapFont font_;
	UiPanel panel_;
	std::unique_ptr<KamataEngine::Sprite> controlsGuide_;
	std::unique_ptr<KamataEngine::Sprite> xboxControlsGuide_;
	std::unique_ptr<KamataEngine::Sprite> gameOver;
};
