#include "IIcicles.h"
#include "GameMath.h"

void IIcicles::Initialize(Model* model, const Camera* camera, Vector3& setPos) {
	assert(model);

	camera_ = camera;
	model_ = model;
	worldTransform_.Initialize();
	worldTransform_.translation_ = setPos;

	color_.Initialize();
	color_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	fallT = 0.0f;
	isDead_ = false;
	velocityY_ = 0.0f;

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void IIcicles::Update(float deltaTime) { 
	
	//落下
	if (worldTransform_.translation_.y > kGroundY) {
		velocityY_ -= kGravity;
		worldTransform_.translation_.y += velocityY_;
	}

	//着地
	if (worldTransform_.translation_.y <= kGroundY) {
		velocityY_ = 0.0f;

		fallT += deltaTime;
		float t = std::clamp(fallT / kGroundResidualTime, 0.0f, 1.0f);
		t = 1.0f - t;
		color_.SetColor({
		    color_.GetColor().x,
		    color_.GetColor().y,
		    color_.GetColor().z,
			t
		});

		if (fallT >= kGroundResidualTime) {
			isDead_ = true;
		
		}
	
	}

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();

}

void IIcicles::Draw() { 
	model_->Draw(worldTransform_, *camera_, &color_);
}
