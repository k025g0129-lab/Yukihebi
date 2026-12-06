#include "GameOverScene.h"

using namespace KamataEngine;

void GameOverScene::Initialize() {
	font_.Initialize();
	panel_.Initialize({32.0f, 96.0f}, {1216.0f, 208.0f});
	controlsGuide_.reset(Sprite::Create(TextureManager::Load("Image/GameOverControls.png"), {48.0f, 248.0f}));
	controlsGuide_->SetSize({1056.0f, 32.0f});
	retryRequested_ = false;
	titleRequested_ = false;
	// ゲームオーバーBGM: WAVのパス・音量・ループ。例: "sound/GameOverBGM.wav"。空欄は無音。
	bgm_.Play("", 0.5f, true);
}

void GameOverScene::Update() {
	const Input* input = Input::GetInstance();
	if (input->TriggerKey(DIK_R)) {
		retryRequested_ = true;
	} else if (input->TriggerKey(DIK_SPACE)) {
		titleRequested_ = true;
	}
}

void GameOverScene::Draw() {
	font_.Print("GAME OVER", 48.0f, 120.0f, 2.0f);
	font_.Print("THE BOSS HIT YOU", 48.0f, 190.0f);
	Sprite::PreDraw();
	panel_.Draw();
	controlsGuide_->Draw();
	font_.DrawAll();
	Sprite::PostDraw();
}
