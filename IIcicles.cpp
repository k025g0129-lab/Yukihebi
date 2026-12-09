#include "IIcicles.h"
#include "GameMath.h"

void IIcicles::Initialize(Model* model, const Camera* camera, Vector3& setPos) {
	camera_ = camera;
	model_ = model;
	worldTransform_.Initialize();
	worldTransform_.translation_ = setPos;
	worldTransform_.scale_ = {2.0f, 2.0f, 2.0f};

	color_.Initialize();
	color_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	icicleT = 0.0f;
	fallT = 0.0f;
	isDead_ = false;
	velocityY_ = 0.0f;

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_,
	                                             worldTransform_.translation_);
	worldTransform_.TransferMatrix();

	attackWarning.Initialize(model_);
}

void IIcicles::Update(float deltaTime) {
	// 落下
	if (worldTransform_.translation_.y > kGroundY) {
		icicleT += 1.0f / 60.0f;
		velocityY_ -= kGravity;
		worldTransform_.translation_.y += velocityY_;
	}

	// 着地
	if (worldTransform_.translation_.y <= kGroundY) {
		velocityY_ = 0.0f;

		fallT += deltaTime;
		float t = std::clamp(fallT / kGroundResidualTime, 0.0f, 1.0f);
		t = 1.0f - t;
		color_.SetColor({color_.GetColor().x, color_.GetColor().y, color_.GetColor().z, t});

		if (fallT >= kGroundResidualTime) {
			isDead_ = true;
		}
	}

	attackWarning.Update(worldTransform_.translation_, halfSize.x * 1.6f, icicleT);

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_,
	                                             worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void IIcicles::Draw() {
	if (worldTransform_.translation_.y > kGroundY) {
		attackWarning.Draw(*camera_);
	}
	model_->Draw(worldTransform_, *camera_, &color_);
}
