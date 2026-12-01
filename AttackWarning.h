#pragma once
#include <KamataEngine.h>
#include "GameMath.h"
#include <cmath>

using namespace KamataEngine;
class AttackWarning {

public:
	void Initialize(Model* model);
	void Update(Vector3 pos, float radius, float time);
	void Draw(const Camera& camera);

private:
	Model* model_ = nullptr;

	WorldTransform worldTransform_{};
	ObjectColor color_{};

	static constexpr float kHeight = 0.02f;
	static constexpr float kBlinkSpeed = 2.0f;
};
