#include "GameOverScene.h"

#include "XboxController.h"
#include "GameMath.h"

using namespace KamataEngine;

void GameOverScene::Initialize() {
	font_.Initialize();
	panel_.Initialize({32.0f, 96.0f}, {1216.0f, 208.0f});
	controlsGuide_.reset(Sprite::Create(TextureManager::Load("Image/GameOverControls.png"), {48.0f, 248.0f}));
	controlsGuide_->SetSize({1056.0f, 32.0f});
	xboxControlsGuide_.reset(Sprite::Create(TextureManager::Load("Image/XboxGameOverControls.png"), {48.0f, 248.0f}));
	xboxControlsGuide_->SetSize({1056.0f, 32.0f});
	retryRequested_ = false;
	titleRequested_ = false;
	// ゲームオーバーBGM: WAVのパス・音量・ループ。例: "sound/GameOverBGM.wav"。空欄は無音。
	bgm_.Play("Resources/sound/GAMEOVER.wav", 0.5f, true);
	gameOver.reset(Sprite::Create(TextureManager::Load("Image/GameOver.png"), {0.0f, 0.0f}));
	gameOver->SetSize({1280.0f, 720.0f});

	snowdarumaModel_.reset(Model::CreateFromOBJ("snowdaruma"));
	snowdarumaCamera_.Initialize();
	snowdarumaCamera_.translation_ = {0.0f, 7.0f, -12.0f};
	snowdarumaCamera_.rotation_ = {0.53f, 0.0f, 0.0f};
	snowdarumaCamera_.UpdateMatrix();
	snowdarumaCamera_.TransferMatrix();
	snowdarumaTransform_.Initialize();
	// 上側の文字・操作案内を避け、モデルを画面中央より下へ置く。
	snowdarumaTransform_.translation_ = {0.0f, -2.0f, 0.0f};
	snowdarumaTransform_.matWorld_ = MakeAffineMatrix(snowdarumaTransform_.scale_,
		snowdarumaTransform_.rotation_, snowdarumaTransform_.translation_);
	snowdarumaTransform_.TransferMatrix();
}

void GameOverScene::Update() {
	const Input* input = Input::GetInstance();
	if (input->TriggerKey(DIK_R) || XboxController::GetInstance().IsTriggered(XboxController::Action::RetryOrSkip)) {
		retryRequested_ = true;
	}
	else if (input->TriggerKey(DIK_SPACE) || XboxController::GetInstance().
		IsTriggered(XboxController::Action::Confirm)) {
		titleRequested_ = true;
	}
}

void GameOverScene::Draw() {
	font_.Print("GAME OVER", 48.0f, 120.0f, 2.0f);
	font_.Print("THE BOSS HIT YOU", 48.0f, 190.0f);
	Sprite::PreDraw();
	gameOver->Draw();
	panel_.Draw();

	if (XboxController::GetInstance().IsConnected()) {
		xboxControlsGuide_->Draw();
	}
	else {
		controlsGuide_->Draw();
	}

	font_.DrawAll();
	Sprite::PostDraw();

	// スプライトが書いた深度だけを消し、モデル自身の前後関係は通常の深度判定で描く。
	DirectXCommon::GetInstance()->ClearDepthBuffer();
	Model::PreDraw();
	snowdarumaModel_->Draw(snowdarumaTransform_, snowdarumaCamera_);
	Model::PostDraw();
}
