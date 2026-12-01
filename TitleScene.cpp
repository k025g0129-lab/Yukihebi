#include "TitleScene.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include "Boss.h"
#include "Effects.h"
#include "Player.h"
#include "IIcicles.h"
using namespace KamataEngine;

void TitleScene::Initialize() {
	mapChipField_.LoadMapChipCSV("Resources/floor.csv");
	floorModel_.reset(Model::CreateFromOBJ("cube"));

	bossModel_.reset(Model::CreateFromOBJ("Boss"));
	bossTailModel_.reset(Model::CreateFromOBJ("BossTail"));
	iciclesModel_.reset(Model::CreateFromOBJ("BossTail"));
	Boss::SpawnSettings settings;
	settings.position = {-4.0f, 0.5f, 0.0f};
	settings.yaw = std::numbers::pi_v<float> * 0.5f;
	settings.tailCount = 20;
	// 長い胴体を折り返して配置し、回り込む意味を見て理解できるようにする。
	// これは出現配置だけの設定。衝突判定やダメージ量は本編と同じものを使う。
	settings.bodyPath = {
		{-5.0f, 0.5f, 0.0f},
		{-5.0f, 0.5f, -4.0f},
		{0.0f, 0.5f, -4.0f},
		{0.0f, 0.5f, 10.0f}
	};
	settings.movementMode = Boss::MovementMode::kFollowOnly;
	boss_ = new Boss;
	boss_->Initialize(bossModel_.get(), bossTailModel_.get(), iciclesModel_.get(), &camera_, nullptr, settings);
	// TitleScene::Initialize() 内
	camera_.Initialize();

	camera_.translation_ = {0.0f, 20.0f, -3.0f};
	camera_.rotation_ = {1.48353f, 0.0f, 0.0f};
	GenerateFloor();
	camera_.UpdateMatrix();
	camera_.TransferMatrix();
	InitializeLighting();
}

void TitleScene::InitializeLighting() {
	lightGroup_.reset(LightGroup::Create());
	lightGroup_->SetAmbientColor({0.5f, 0.5f, 0.5f});
	for (int index = 0; index < LightGroup::kDirLightNum; ++index) {
		lightGroup_->SetDirLightActive(index, index == 0);
	}
	lightGroup_->SetDirLightDir(0, {-0.3f, 1.0f, -0.4f});
	lightGroup_->SetDirLightColor(0, {1.0f, 1.0f, 1.0f});
	for (int index = 0; index < LightGroup::kPointLightNum; ++index) {
		lightGroup_->SetPointLightActive(index, false);
	}
	for (int index = 0; index < LightGroup::kSpotLightNum; ++index) {
		lightGroup_->SetSpotLightActive(index, false);
	}
	for (int index = 0; index < LightGroup::kCircleShadowNum; ++index) {
		lightGroup_->SetCircleShadowActive(index, false);
	}
	lightGroup_->Update();
	floorModel_->SetLightGroup(lightGroup_.get());
	bossModel_->SetLightGroup(lightGroup_.get());
	bossTailModel_->SetLightGroup(lightGroup_.get());
}

void TitleScene::Update() {
	mousePoint = Input::GetInstance()->GetMousePosition();

	boss_->Update(kBossUpdateStep);
	if (Input::GetInstance()->PushKey(DIK_SPACE)) {
		finished_ = true;
		titleScene = false;
	}
}

void TitleScene::GenerateFloor() {
	floorBlocks_.clear();
	for (uint32_t row = 0; row < mapChipField_.GetLoadedBlockVirtical(); ++row) {
		for (uint32_t column = 0; column < mapChipField_.GetLoadedBlockHorizontal(); ++column) {
			if (mapChipField_.GetMapChipTypeByIndex(column, row) != MapChipType::kBlock) {
				continue;
			}
			auto block = std::make_unique<WorldTransform>();
			block->Initialize();
			block->scale_ = {
				MapChipField::kBlockWindth * 0.5f, MapChipField::kTopDownBlockThickness * 0.5f,
				MapChipField::kBlockHeight * 0.5f
			};
			block->translation_ = mapChipField_.GetTopDownPositionByIndex(column, row);
			block->translation_.y = MapChipField::kTopDownFloorTop - block->scale_.y;
			block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);
			block->TransferMatrix();
			floorBlocks_.push_back(std::move(block));
		}
	}
}

TitleScene::~TitleScene() {
	titleScene = false;
	delete boss_;
}

void TitleScene::Draw() {
	Model::PreDraw();
	for (const auto& block : floorBlocks_) {
		floorModel_->Draw(*block, camera_);
	}

	if (boss_) {
		boss_->Draw();
	}

	Sprite::PostDraw();
}
