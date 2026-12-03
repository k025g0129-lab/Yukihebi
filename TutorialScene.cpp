#include "TutorialScene.h"

using namespace KamataEngine;

void TutorialScene::Initialize() 
{
	
	whiteFade_ = new WhiteFade();
	whiteFade_->Initilaize();
	whiteFade_->Start(WhiteFade::Status::FadeIn, 3.0f);



}

TutorialScene::~TutorialScene()
{

	delete whiteFade_;

}


void TutorialScene::Update()
{

	whiteFade_->Update();


	if (Input::GetInstance()->TriggerKey(DIK_RETURN)) {
	
		tutorial_ = true;
	
	}

}

void TutorialScene::Draw()
{

	whiteFade_->Draw();




}

