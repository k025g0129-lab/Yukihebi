#include "WhiteFade.h"
#include <algorithm>

using namespace KamataEngine;

void WhiteFade::Start(Status status, float duration) {

	status_ = status;
	duration_ = duration;
	counter_ = 0.0f;
}

void WhiteFade::Stop() { status_ = Status::None; }

void WhiteFade::Initilaize() {

	
	// テクスチャを読み込む
	uint32_t textureHandle = TextureManager::Load("white1x1.png");

	// 白のスプライト生成
	whiteSprite_ = Sprite::Create(textureHandle, {0.0f, 0.0f});
	whiteSprite_->SetSize(Vector2(1280.0f, 720.0f));
	whiteSprite_->SetColor(Vector4(1, 1, 1, 1));


}

WhiteFade::~WhiteFade() {

	delete whiteSprite_;
}


void WhiteFade::Update() {

	switch (status_) { 
	case Status::None:

		break;


	case Status::FadeIn:

		// フェードイン中の更新処理
		// 1フレーム分の秒数をカウントアップ
		counter_ += 1.0f / 60.0f;

		// フェード継続時間に達したら打ち止め
		if (counter_ >= duration_) {

			counter_ = duration_;
		}

		// 0.0fから1.0fの間で、継続時間がフェード継続時間に離れるほどアルフォード値を小さくする
		whiteSprite_->SetColor(Vector4(1, 1, 1, std::clamp(1.0f - counter_ / duration_, 0.0f, 1.0f)));


		break;

	case Status::FadeOut:



		break;
	}



}

bool WhiteFade::IsFinished() const {

	// フェード状態による分岐
	switch (status_) {

	case Status::FadeIn:

	case Status::FadeOut:

		if (counter_ >= duration_) {

			return true;

		} else {

			return false;
		}
	}

	return true;
}

void WhiteFade::Draw() {

	if (status_ == Status::None) {

		return;
	}

	Sprite::PreDraw();

	whiteSprite_->Draw();

	Sprite::PostDraw();

}