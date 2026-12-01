#pragma once

#include <array>
#include <chrono>
#include <memory>
#include <vector>
#include "KamataEngine.h"
#include "MapChipField.h"
#include "Snow.h"

class Boss;

class TitleScene {
public:
	void Initialize();

	void Update();

	void Draw();

	//デストラクタ
	~TitleScene();

	// デスフラグのgetter
	bool IsFinished() const { return finished_; }
	bool titleScene = true;
	bool GetTitleScene() const { return titleScene; }
	void GenerateFloor();

private:
	static constexpr float kBossUpdateStep = 1.0f / 60.0f;
	static constexpr float kPhysicsStep = 1.0f / 120.0f;
	//終了フラグ
	bool finished_ = false;
	Camera camera_{};
	MapChipField mapChipField_;
	std::unique_ptr<Model> bossModel_;
	std::unique_ptr<Model> bossTailModel_;
	std::unique_ptr<Model> iciclesModel_;
	std::unique_ptr<LightGroup> lightGroup_;
	std::unique_ptr<Model> floorModel_;

	std::vector<std::unique_ptr<WorldTransform>> floorBlocks_;

	Boss* boss_ = nullptr;


	void InitializeLighting();
	Vector2 mousePoint = {0, 0};
};
