#pragma once
#include <KamataEngine.h>
#include <algorithm>
#include "AttackWarning.h"

using namespace KamataEngine;

class IIcicles {
public:
	void Initialize(Model* model, const Camera* camera,Vector3& setPos);
	void Update(float deltaTime);
	void Draw();
	bool IsDead() { return isDead_; };
	bool IsGrounded() const { return worldTransform_.translation_.y <= kGroundY; }

	Vector3 GetPos() { return worldTransform_.translation_; };
	Vector3 GetHalfSize() { return halfSize; };

	private:

	// 基本変数設定
	const Camera* camera_ = nullptr;
	WorldTransform worldTransform_{};
	ObjectColor color_{};
	Model* model_ = nullptr;

	float icicleT = 0.0f;
	float fallT = 0.0f;
	int isDead_ = false;
	float velocityY_ = 0.0f;
	static constexpr float kGravity = 0.02f;
	static constexpr float kGroundY = 0.0f;
	static constexpr float kGroundResidualTime = 1.0f;
	static constexpr Vector3 halfSize = {
		0.7f,
		1.0f,
		0.7f
	};

	AttackWarning attackWarning;


};
