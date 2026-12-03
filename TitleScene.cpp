#include "TitleScene.h"

using namespace KamataEngine;

void TitleScene::Initialize() 
{
	//粉雪の初期化
	snowParticle_ = new FadeParticle();
	snowParticle_->Initialize();

	//フェードイン
	fade_ = new Fade();
	fade_->Initialize();
	//タイトル開始時のフェードイン
	fade_->Start(Fade::Status::FadeIn, 1.0f, Fade::Type::Black);

	//フェーズをフェードインに設定
	phase_ = Phase::kFadeIn;

}

void TitleScene::Update() 
{
	//常に背景の粉雪を更新する
	snowParticle_->Update();

	switch (phase_) { 
	case Phase::kFadeIn:
		//フェードインが終わったらメイン状態へ移行
		if (fade_->IsFinished()) {
		
			phase_ = Phase::kMain;
		
		}

		break;

	case Phase::kMain:
		//スペースキーが押されたらフェードアウト開始
		if (Input::GetInstance()->PushKey(DIK_SPACE)) {
		
			phase_ = Phase::kFadeOut;

			//粉雪を吹雪に変化
			snowParticle_->Reset();
			fade_->Start(Fade::Status::FadeOut, 1.2f, Fade::Type::Blizzard);
		
		}
		break;

	case Phase::kFadeOut:
		//フェードアウトが終わったらシーン終了フラグを立てる
		if (fade_->IsFinished()) {
		
			finished_ = true;
		
		}
		break;

	}

	//フェード更新の呼び出し
	fade_->Update();

}

TitleScene::~TitleScene() {

	delete fade_;
	delete snowParticle_;

}

void TitleScene::Draw()
{
	Sprite::PreDraw();

	
	
	//吹雪を描画
	snowParticle_->Draw();

	Sprite::PostDraw();

	//フェード描画の呼び出し
	fade_->Draw();

}
