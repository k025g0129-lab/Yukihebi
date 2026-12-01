#include "AttackWarning.h"

void AttackWarning::Initialize(Model* model) {

	model_ = model;

	
	worldTransform_.Initialize();
	color_.Initialize();
	color_.SetColor({1.0f,0.0f,0.0f,0.1f});
}

void AttackWarning::Update(Vector3 pos, float radius, float time) { 
	pos.y = kHeight;
	worldTransform_.translation_ = pos;

	worldTransform_.scale_ = {radius * 2.0f, 1.0f, radius * 2.0f};
	float t = (std::sin(time * kTwoPi * kBlinkSpeed) + 1.0f) / 2.0f;

	float alpha = 0.15f + 0.4f * t;

	color_.SetColor({1.0f, 0.0f, 0.0f, alpha});

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);

	worldTransform_.TransferMatrix();

}

void AttackWarning::Draw(const Camera& camera) {
	if (!model_) {
		return;
	}
	model_->Draw(worldTransform_, camera, &color_);

}
