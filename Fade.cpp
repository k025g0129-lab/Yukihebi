#include "Fade.h"
#include <algorithm>

using namespace KamataEngine;

void Fade::Start(Status status, float duration, Type type) {

	status_ = status;
	duration_ = duration;
	type_ = type;
	counter_ = 0.0f;

	//吹雪が始まった時α値を0にする
	if (status_ == Status::FadeParticle) {
		
		type_ = Type::Blizzard;

	} 
	
	if (type_ == Type::Black) {
	
		float startAlpha = (status_ == Status::FadeIn) ? 1.0f : 0.0f;
		sprite_->SetColor(Vector4(0, 0, 0, startAlpha));

	} else if (type_ == Type::Blizzard){
	
		//吹雪と白フェード
		if (status_ == Status::FadeParticle) {
		
			whiteSprite_->SetColor(Vector4(1, 1, 1, 0.0f));
			fadeParticle_->SetThickness(0.0f);
		
		} else if (status_ == Status::FadeOut) {
		
			fadeParticle_->SetThickness(1.0f);

		} else if(status_ == Status::FadeIn){

			whiteSprite_->SetColor(Vector4(1, 1, 1, 1.0f));
			fadeParticle_->SetThickness(1.0f);

		}
	}
}

void Fade::Stop() {

	status_ = Status::None;

}

void Fade::Initialize() {

	//テクスチャを読み込む
	uint32_t textureHandle = TextureManager::Load("white1x1.png");

	//スプライト生成
	sprite_ = Sprite::Create(textureHandle, {0.0f, 0.0f});
	sprite_->SetSize(Vector2(1280.0f, 720.0f));
	sprite_->SetColor(Vector4(0, 0, 0, 1));

	//白のスプライト生成
	whiteSprite_ = Sprite::Create(textureHandle, {0.0f, 0.0f});
	whiteSprite_->SetSize(Vector2(1280.0f, 720.0f));
	whiteSprite_->SetColor(Vector4(1, 1, 1, 1));

	//パーティクルの生成と初期化
	fadeParticle_ = new FadeParticle();
	fadeParticle_->Initialize();

}

Fade::~Fade() {

	delete sprite_;
	delete whiteSprite_;
	delete fadeParticle_;
	
}

void Fade::Update() {

	if (status_ == Status::None) {
	
			return;
	
	}

	counter_ += 1.0f / 60.0f;
	//進行度を計算
	float t = std::clamp(counter_ / duration_, 0.0f, 1.0f);

	//黒フェードの更新
	if (type_ == Type::Black) {
	
		if (status_ == Status::FadeIn) {
		
			sprite_->SetColor(Vector4(0, 0, 0, 1.0f - t));
		
		} else if (status_ == Status::FadeOut) {
		
			sprite_->SetColor(Vector4(0, 0, 0, t));
		
		}
	
		return;
	
	}

	switch (status_) { 
	case Status::FadeParticle:

		//吹雪が徐々に濃くなる
		fadeParticle_->SetThickness(t);
		fadeParticle_->Update();

		//吹雪が指定の時間表示されたらFadeOutをする
		if (counter_ >= duration_) {
		
			Start(Status::FadeOut, fadeOutDuration_, Type::Blizzard);
		
		}

		break;

	case Status::FadeOut:
	
		//吹雪の濃さは最大、徐々に白幕が覆う
		fadeParticle_->SetThickness(1.0f);
		fadeParticle_->Update();
		whiteSprite_->SetColor(Vector4(1, 1, 1, t));

		break;

	case Status::FadeIn:
		
		float whiteAlpha = std::clamp(1.0f - (t * 1.4f), 0.0f, 1.0f);
		float snowAlpha = std::clamp(1.0f - t, 0.0f, 1.0f);

		whiteSprite_->SetColor(Vector4(1, 1, 1, whiteAlpha));
		fadeParticle_->SetThickness(snowAlpha);
		fadeParticle_->Update();
		break;

	}
}

bool Fade::IsFinished() const {

	//フェード状態による分岐
	switch (status_) {

		case Status::FadeParticle:

			return false;

		case Status::FadeIn:
		
		case Status::FadeOut:

		return (counter_ >= duration_);

	}

	return true;

}

void Fade::Draw() {

	if (status_ == Status::None) {
	
		return;

	}


	Sprite::PreDraw();

	if (type_ == Type::Black) {
	
		sprite_->Draw();
	
	} else if (type_ == Type::Blizzard) {
		
		//吹雪と白フェード
		if (status_ == Status::FadeParticle) {
		
			fadeParticle_->Draw();
		
		} else if (status_ == Status::FadeOut || status_ == Status::FadeIn) {
		
			//FadeOut・FadeIn　吹雪→白幕の順
			fadeParticle_->Draw();
			whiteSprite_->Draw();
		
		}
	}
	
	Sprite::PostDraw();

}