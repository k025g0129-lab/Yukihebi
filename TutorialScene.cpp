#include "TutorialScene.h"


#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include "Boss.h"
#include "CameraController.h"
#include "Effects.h"
#include "Player.h"
#include "XboxController.h"
void TutorialScene::Initialize() 
{
	
	whiteFade_ = new WhiteFade();
	whiteFade_->Initilaize();
	whiteFade_->Start(WhiteFade::Status::FadeIn, 3.0f);

using namespace KamataEngine;

namespace {
	// 初めは胴体の手前。食べさせた後、目印をたどって胴体の向こう側へ回る。
	constexpr Vector3 kBossPracticePlayerPosition{-1.0f, 0.5f, 2.5f};
	constexpr std::array<Vector3, 3> kLureWaypoints{
		{
			{-1.0f, 0.03f, 6.5f}, {3.0f, 0.03f, 6.5f}, {3.0f, 0.03f, 0.0f}
		}
	};

	float HorizontalDistanceSquared(const Vector3& first, const Vector3& second) {
		const Vector3 offset = first - second;
		return offset.x * offset.x + offset.z * offset.z;
	}
}

TutorialScene::TutorialScene() = default;
TutorialScene::~TutorialScene() = default;

void TutorialScene::Initialize() {
	mapChipField_.LoadMapChipCSV("Resources/floor.csv");
	floorModel_.reset(Model::CreateFromOBJ("cube"));
	playerModel_.reset(Model::CreateFromOBJ("Player"));
	snowModel_.reset(Model::CreateFromOBJ("snow"));
	bossModel_.reset(Model::CreateFromOBJ("Boss"));
	bossTailModel_.reset(Model::CreateFromOBJ("BossTail"));
	iciclesModel_.reset(Model::CreateFromOBJ("Icicles"));
	InitializeLighting();
	effects_ = std::make_unique<Effects>();
	effects_->Initialize();
	effects_->SetLightGroup(lightGroup_.get());
	marker_.Initialize();
	markerColor_.Initialize();
	GenerateFloor();
	InitializeGuide();
	ResetPractice();
	bgm_.Play("Resources/sound/tutorial.wav", 0.5f, true);
}

void TutorialScene::InitializeLighting() {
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
	playerModel_->SetLightGroup(lightGroup_.get());
	snowModel_->SetLightGroup(lightGroup_.get());
	bossModel_->SetLightGroup(lightGroup_.get());
	bossTailModel_->SetLightGroup(lightGroup_.get());
	iciclesModel_->SetLightGroup(lightGroup_.get());
}

void TutorialScene::GenerateFloor() {
	floorBlocks_.clear();
	for (uint32_t row = 0; row < mapChipField_.GetLoadedBlockVirtical(); ++row) {
		for (uint32_t column = 0; column < mapChipField_.GetLoadedBlockHorizontal(); ++column) {
			if (mapChipField_.GetMapChipTypeByIndex(column, row) != MapChipType::kBlock) {
				continue;
			}
			auto block = std::make_unique<WorldTransform>();
			block->Initialize();
			block->scale_ = {
				MapChipField::kBlockWindth * 0.5f,
				MapChipField::kTopDownBlockThickness * 0.5f,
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

void TutorialScene::InitializeGuide() {
	// 操作名・数字・体力は、用意されている文字画像をそのまま使う。
	constexpr std::array<const char*, 4> controlPaths{
		{
			"Image/Space.png", "Image/ositamama.png", "Image/idou.png", "Image/Ekey.png"
		}
	};
	for (std::size_t index = 0; index < controlPaths.size(); ++index) {
		controlLabels_[index].reset(Sprite::Create(TextureManager::Load(controlPaths[index]), {}));
		const Vector2 size = controlLabels_[index]->GetSize();
		controlLabels_[index]->SetSize({size.x * 0.5f, size.y * 0.5f});
	}
	const uint32_t numberTexture = TextureManager::Load("Image/Number.png");
	constexpr std::array<const char*, 4> xboxControlPaths{{
		"Image/XboxA.png", "Image/ositamama.png", "Image/XboxMove.png", "Image/XboxX.png"
	}};
	for (std::size_t index = 0; index < xboxControlPaths.size(); ++index) {
		xboxControlLabels_[index].reset(Sprite::Create(TextureManager::Load(xboxControlPaths[index]), {}));
		const Vector2 size = xboxControlLabels_[index]->GetSize();
		xboxControlLabels_[index]->SetSize({size.x * 0.5f, size.y * 0.5f});
	}
	stepNumber_.reset(Sprite::Create(numberTexture, {}));
	stepNumber_->SetSize({32.0f, 32.0f});
	// 既存画像にない課題の説明も、同じImageフォルダーのPNGとして読み込む。
	const uint32_t textTexture = TextureManager::Load("Image/TutorialText.png");
	guideTextTexture_ = textTexture;
	xboxGuideTextTexture_ = TextureManager::Load("Image/XboxTutorialText.png");
	completeFooterTexture_ = TextureManager::Load("Image/TutorialCompleteFooter.png");
	guideText_.reset(Sprite::Create(textTexture, {}));
	guideFooter_.reset(Sprite::Create(textTexture, {}));
	guideFooter_->SetSize({kGuideTextWidth, kGuideFooterHeight});
	successLabel_.reset(Sprite::Create(textTexture, {}));
	successLabel_->SetTextureRect({0.0f, kGuideTextHeight * kGuideCardCount + kGuideFooterHeight * 3.0f},
	                              {320.0f, 32.0f});
	successLabel_->SetSize({320.0f, 32.0f});
	const uint32_t whiteTexture = TextureManager::Load("white1x1.png");
	whiteTexture_ = whiteTexture;
	guide_.reset(Sprite::Create(whiteTexture, {}, {0.97f, 0.98f, 1.0f, 0.97f}));
	progressBackground_.reset(Sprite::Create(whiteTexture, {}, {0.16f, 0.23f, 0.3f, 1.0f}));
	progressBar_.reset(Sprite::Create(whiteTexture, {}, {0.3f, 0.9f, 0.8f, 1.0f}));
	bossHpBackground_.reset(Sprite::Create(whiteTexture, {48.0f, 52.0f}, {0.1f, 0.15f, 0.2f, 1.0f}));
	bossHpBackground_->SetSize({220.0f, 12.0f});
	bossHpBar_.reset(Sprite::Create(whiteTexture, {48.0f, 52.0f}, {1.0f, 0.4f, 0.25f, 1.0f}));
	bossHpPanel_.reset(Sprite::Create(whiteTexture, {32.0f, 8.0f}, {0.97f, 0.98f, 1.0f, 0.97f}));
	bossHpPanel_->SetSize({252.0f, 72.0f});
	bossHpLabel_.reset(Sprite::Create(TextureManager::Load("Image/hp.png"), {48.0f, 16.0f}));
	bossHpLabel_->SetSize({160.0f, 32.0f});
	bossHpNumber_.reset(Sprite::Create(numberTexture, {224.0f, 16.0f}));
	bossHpNumber_->SetSize({32.0f, 32.0f});
}
	delete whiteFade_;

void TutorialScene::ResetPractice() {
	tutorial_ = false;
	step_ = Step::kMove;
	movedDistance_ = 0.0f;
	successRemainingSeconds_ = 0.0f;
	physicsAccumulator_ = 0.0f;
	// 最初は操作だけの練習場。後半で出す敵も、本編のHP・記録とは独立させる。
	boss_.reset();
	effects_->Initialize();
	bossFed_ = false;
	bossSelfHit_ = false;
	bossUpdateAccumulator_ = 0.0f;
	cameraController_.reset();
	player_ = std::make_unique<Player>();
	player_->Initialize(playerModel_.get(), snowModel_.get(), &camera_);
	player_->SetMapChipField(&mapChipField_);
	cameraController_ = std::make_unique<CameraController>();
	cameraController_->SetCamera(&camera_);
	cameraController_->Initialize();
	cameraController_->SetTarget(player_.get());
	cameraController_->targetOffset_ = {0.0f, 20.0f, -3.0f};
	cameraController_->SetRotation_({1.4835298641952f, 0.0f, 0.0f});
	const float halfWidth = mapChipField_.GetLoadedBlockHorizontal() * MapChipField::kBlockWindth * 0.5f;
	const float halfDepth = mapChipField_.GetLoadedBlockVirtical() * MapChipField::kBlockHeight * 0.5f;
	cameraController_->SetMovableArea({-halfWidth, halfDepth, halfWidth, -halfDepth});
	cameraController_->Reset();
	cameraController_->Update();
	previousTime_ = std::chrono::steady_clock::now();
	UpdateGuide();
}

void TutorialScene::BeginBossPractice() {
	boss_.reset();
	player_ = std::make_unique<Player>();
	player_->SetSpawnPosition(kBossPracticePlayerPosition);
	player_->Initialize(playerModel_.get(), snowModel_.get(), &camera_);
	player_->SetMapChipField(&mapChipField_);
	cameraController_->SetTarget(player_.get());
	cameraController_->Reset();
	cameraController_->Update();

	Boss::SpawnSettings settings;
	settings.position = {-4.0f, 0.5f, 0.0f};
	settings.yaw = std::numbers::pi_v<float> * 0.5f;
	settings.tailCount = kPracticeTailCount;
	// 長い胴体を折り返して配置し、回り込む意味を見て理解できるようにする。
	// これは出現配置だけの設定。衝突判定やダメージ量は本編と同じものを使う。
	settings.bodyPath = {
		{-5.0f, 0.5f, 0.0f}, {-5.0f, 0.5f, -4.0f},
		{0.0f, 0.5f, -4.0f}, {0.0f, 0.5f, 10.0f}
	};
	settings.movementMode = Boss::MovementMode::kFollowOnly;
	boss_ = std::make_unique<Boss>();
	boss_->Initialize(bossModel_.get(), bossTailModel_.get(), iciclesModel_.get(), &camera_, player_.get(), settings);
	initialBossHp_ = boss_->GetHp();
	bossFed_ = false;
	bossSelfHit_ = false;
	lureWaypoint_ = 0;
	bossUpdateAccumulator_ = 0.0f;
	physicsAccumulator_ = 0.0f;
	successRemainingSeconds_ = 0.0f;
	tutorial_ = false;
	step_ = Step::kFeed;
	effects_->Initialize();
	previousTime_ = std::chrono::steady_clock::now();
	UpdateMarker();
	UpdateGuide();
}

void TutorialScene::UpdateBossPractice(float deltaTime) {
	// 食べさせる操作と回り込む位置を覚えてから追跡を始める。
	if (step_ != Step::kSelfHit || bossSelfHit_) {
		return;
	}
	bossUpdateAccumulator_ += deltaTime;
	while (bossUpdateAccumulator_ >= kBossUpdateStep) {
		boss_->Update(kBossUpdateStep);
		bossUpdateAccumulator_ -= kBossUpdateStep;
		std::vector<Vector3> cutPositions;
		boss_->DrainRemovedTailPositions(cutPositions);
		// 自己衝突による節の切断と、実際のHP減少が両方起きたときだけ成功にする。
		if (boss_->GetHp() < initialBossHp_ && !cutPositions.empty()) {
			bossSelfHit_ = true;
			ShowBossSelfHit(cutPositions);
			break;
		}
	}
}

void TutorialScene::CheckBossSnowCollisions() {
	auto& snows = player_->GetSnows();
	for (auto it = snows.begin(); it != snows.end();) {
		const Vector3 position = it->GetPos();
		const float radius = it->GetRadius();
		const bool atMouth = IsCollisionBallToBall(position, radius,
		                                           boss_->GetMouthPos(), boss_->GetMouthRadius()) != 0;
		if (step_ == Step::kFeed && !bossFed_ && atMouth && it->IsSizeMax() && boss_->TryEatSnow()) {
			// 本編と同じ「食べる」処理で実際に節を増やす。
			bossFed_ = true;
			cameraController_->RequestShake(0.3f, 8.0f);
			it = player_->RemoveSnow(it);
			continue;
		}
		bool bodyHit = IsCollisionBallToBall(position, radius,
		                                     boss_->GetWorldTransform().translation_, boss_->GetHeadBodyRadius()) != 0;
		for (std::size_t index = 0; index < boss_->GetTailCount() && !bodyHit; ++index) {
			bodyHit = IsCollisionBallToBall(position, radius,
			                                boss_->GetTailPos(index), boss_->GetTailRadius()) != 0;
		}
		// 直撃は雪玉が壊れるだけ。HPを減らしたり成功扱いにしたりしない。
		if (bodyHit && !atMouth) {
			it = player_->RemoveSnow(it);
		}
		else {
			++it;
		}
	}
}

void TutorialScene::ResolvePlayerBossContact() {
	// 練習中は接触ダメージを与えず、胴体をすり抜けることだけを防ぐ。
	constexpr int kPushOutIterations = 3;
	for (int iteration = 0; iteration < kPushOutIterations; ++iteration) {
		bool pushed = player_->PushOutFromSphere(boss_->GetWorldTransform().translation_, boss_->GetHeadBodyRadius());
		pushed = player_->PushOutFromSphere(boss_->GetMouthPos(), boss_->GetMouthRadius()) || pushed;
		for (std::size_t index = 0; index < boss_->GetTailCount(); ++index) {
			pushed = player_->PushOutFromSphere(boss_->GetTailPos(index), boss_->GetTailRadius()) || pushed;
		}
		if (!pushed) {
			break;
		}
	}
}

void TutorialScene::ShowBossSelfHit(const std::vector<Vector3>& cutPositions) {
	XboxController::GetInstance().Vibrate(XboxController::Feedback::BossDamage);
	boss_->RequestDamageFlash();
	boss_->RequestPulse(0.3f, 0.2f);
	cameraController_->RequestShake(0.5f, 14.0f);
	for (const Vector3& position : cutPositions) {
		for (int index = 0; index < 12; ++index) {
			const Vector3 direction = Random::Direction();
			effects_->Spawn({
				position, direction * 3.0f, {1.0f, 0.65f, 0.3f, 1.0f},
				0.08f, 0.65f, 3.0f, 2.0f
			});
		}
	whiteFade_->Update();


	if (Input::GetInstance()->TriggerKey(DIK_RETURN)) {
	
		tutorial_ = true;
	
	}
}

void TutorialScene::UpdateMarker() {
	if (!boss_) {
		return;
	}
	const bool atMouth = step_ == Step::kFeed;
	marker_.translation_ = atMouth
		                       ? boss_->GetMouthPos()
		                       : kLureWaypoints[(std::min)(lureWaypoint_, kLureWaypoints.size() - 1)];
	marker_.translation_.y = MapChipField::kTopDownFloorTop + 0.03f;
	marker_.scale_ = {kMarkerRadius, 0.025f, kMarkerRadius};
	marker_.matWorld_ = MakeAffineMatrix(marker_.scale_, marker_.rotation_, marker_.translation_);
	marker_.TransferMatrix();
	markerColor_.SetColor(atMouth ? Vector4{1.0f, 0.8f, 0.2f, 1.0f} : Vector4{0.2f, 1.0f, 0.6f, 1.0f});
}

void TutorialScene::Update() {
	const auto now = std::chrono::steady_clock::now();
	const float deltaTime = std::clamp(std::chrono::duration<float>(now - previousTime_).count(), 0.0f, 0.05f);
	previousTime_ = now;
	const Input* input = Input::GetInstance();
	if (input->TriggerKey(DIK_R) || XboxController::GetInstance().IsTriggered(XboxController::Action::PracticeRetry)) {
		if (boss_) {
			BeginBossPractice();
		}
		else {
			ResetPractice();
		}
		return;
	}
	if (step_ == Step::kComplete) {
		// 本編への決定に使ったSpaceで、同時に練習用の雪玉を作らないよう先に判定する。
		if (input->TriggerKey(DIK_SPACE) || XboxController::GetInstance().IsTriggered(XboxController::Action::Confirm)) {
			tutorial_ = true;
			return;
		}
		// 達成後は敵の状態を保ち、プレイヤーは自由に動かせる。
		UpdatePractice(deltaTime, false);
	}
	else if (successRemainingSeconds_ > 0.0f) {
		// 次の説明を見せるまでは進行判定を止める。キック達成時は転がる動きを見せ続ける。
		if (step_ == Step::kKick) {
			UpdatePractice(deltaTime, false);
		}
		else {
			cameraController_->UpdateShakeOnly(cameraController_->GetFollowPosition());
		}
		successRemainingSeconds_ = (std::max)(0.0f, successRemainingSeconds_ - deltaTime);
		if (successRemainingSeconds_ <= 0.0f) {
			AdvanceStep();
		}
	}
	else {
		UpdatePractice(deltaTime);
	}
	effects_->Update(deltaTime);
	UpdateMarker();
	UpdateGuide();
}

void TutorialScene::UpdatePractice(float deltaTime, bool checkStep) {
	if (deltaTime <= 0.0f) {
		return;
	}
	const Vector3 previousPosition = player_->GetWorldTransform().translation_;
	player_->Update(deltaTime);
	physicsAccumulator_ += deltaTime;
	while (physicsAccumulator_ >= kPhysicsStep) {
		player_->UpdateSnowPhysics(kPhysicsStep, mapChipField_);
		physicsAccumulator_ -= kPhysicsStep;
	}
	if (boss_) {
		CheckBossSnowCollisions();
		UpdateBossPractice(deltaTime);
		ResolvePlayerBossContact();
	}
	std::vector<Snow::EffectEvent> events;
	player_->DrainSnowEffectEvents(events);
	for (const auto& event : events) {
		if (event.type == Snow::EffectType::kMaxSize) {
			XboxController::GetInstance().Vibrate(XboxController::Feedback::SnowMaxSize);
		}
	}
	if (checkStep) {
		UpdateStep(previousPosition, events);
	}
	cameraController_->Update();
}

void TutorialScene::UpdateStep(const Vector3& previousPosition, const std::vector<Snow::EffectEvent>& events) {
	// キーを押しただけでは成功にしない。生成・キックは実行済みイベントで判定する。
	const auto hasEvent = [&events](Snow::EffectType type) {
		return std::any_of(events.begin(), events.end(), [type](const Snow::EffectEvent& event) {
			return event.type == type;
		});
	};
	switch (step_) {
	case Step::kMove: {
		const Vector3 moved = player_->GetWorldTransform().translation_ - previousPosition;
		movedDistance_ += std::sqrt(moved.x * moved.x + moved.z * moved.z);
		if (movedDistance_ >= kMoveDistance) {
			CompleteStep();
		}
		break;
	}
	case Step::kCreate:
		if (hasEvent(Snow::EffectType::kCreate)) {
			CompleteStep();
		}
		break;
	case Step::kGrow:
		for (const Snow& snow : player_->GetSnows()) {
			if (snow.IsHeld() && snow.IsSizeMax()) {
				CompleteStep();
				break;
			}
		}
		break;
	case Step::kRelease: {
		bool hasHeldSnow = false;
		bool hasReleasedMaxSnow = false;
		for (const Snow& snow : player_->GetSnows()) {
			hasHeldSnow = hasHeldSnow || snow.IsHeld();
			hasReleasedMaxSnow = hasReleasedMaxSnow || (!snow.IsHeld() && snow.IsSizeMax());
		}
		if (!hasHeldSnow && hasReleasedMaxSnow) {
			CompleteStep();
		}
		break;
	}
	case Step::kKick:
		if (hasEvent(Snow::EffectType::kKick)) {
			CompleteStep();
		}
		break;
	case Step::kFeed:
		if (bossFed_) {
			CompleteStep();
		}
		break;
	case Step::kLure:
		if (lureWaypoint_ < kLureWaypoints.size() &&
			HorizontalDistanceSquared(player_->GetWorldTransform().translation_, kLureWaypoints[lureWaypoint_])
			<= kMarkerRadius * kMarkerRadius) {
			++lureWaypoint_;
			if (lureWaypoint_ == kLureWaypoints.size()) {
				CompleteStep();
			}
		}
		break;
	case Step::kSelfHit:
		if (bossSelfHit_) {
			CompleteStep();
		}
		break;
	case Step::kComplete:
		break;
	}
}

void TutorialScene::CompleteStep() {
	successRemainingSeconds_ = kSuccessDisplaySeconds;
	physicsAccumulator_ = 0.0f;
}

void TutorialScene::AdvanceStep() {
	step_ = static_cast<Step>(static_cast<int>(step_) + 1);
	if (step_ == Step::kFeed) {
		BeginBossPractice();
		return;
	}
	if (step_ == Step::kCreate) {
		// 移動練習中に先に作った雪玉は片付け、新しい説明を見てから生成してもらう。
		auto& snows = player_->GetSnows();
		while (!snows.empty()) {
			player_->RemoveSnow(snows.begin());
		}
	}
}


float TutorialScene::GetStepProgress() const {
	if (successRemainingSeconds_ > 0.0f || step_ == Step::kComplete) {
		return 1.0f;
	}
	if (step_ == Step::kMove) {
		return std::clamp(movedDistance_ / kMoveDistance, 0.0f, 1.0f);
	}
	if (step_ == Step::kGrow) {
		float progress = 0.0f;
		for (const Snow& snow : player_->GetSnows()) {
			if (snow.IsHeld()) {
				progress = snow.GetRadius() / (std::max)(snow.GetMaxRadius(), 0.001f);
			}
		}
		return std::clamp(progress, 0.0f, 1.0f);
	}
	if (step_ == Step::kLure) {
		return static_cast<float>(lureWaypoint_) / static_cast<float>(kLureWaypoints.size());
	}
	return 0.0f;
}

void TutorialScene::UpdateGuide() {
	const bool xboxConnected = XboxController::GetInstance().IsConnected();
	auto& controlLabels = xboxConnected ? xboxControlLabels_ : controlLabels_;
	// スプライトの座標系はエンジンの基準解像度。
	constexpr Vector2 guidePosition{
		(WinApp::kWindowWidth - kGuideWidth) * 0.5f,
		WinApp::kWindowHeight - kGuideHeight - 24.0f
	};
	guide_->SetPosition(guidePosition);
	guide_->SetSize({kGuideWidth, kGuideHeight});
	guideText_->SetPosition({guidePosition.x + 32.0f, guidePosition.y + 48.0f});
	guideText_->SetTextureHandle(xboxConnected ? xboxGuideTextTexture_ : guideTextTexture_);
	guideText_->SetTextureRect({0.0f, static_cast<float>(step_) * kGuideTextHeight},
	                           {kGuideTextWidth, kGuideTextHeight});
	guideText_->SetSize({kGuideTextWidth, kGuideTextHeight});
	guideFooter_->SetPosition({guidePosition.x + 32.0f, guidePosition.y + 160.0f});
	if (step_ == Step::kComplete && !xboxConnected) {
		// 旧アトラス内のEnter案内は使わず、Space案内の画像へ切り替える。
		guideFooter_->SetTextureHandle(completeFooterTexture_);
		guideFooter_->SetTextureRect({}, {2816.0f, 64.0f});
	}
	else {
		const int footerIndex = step_ == Step::kComplete ? 2 : (boss_ ? 1 : 0);
		guideFooter_->SetTextureHandle(xboxConnected ? xboxGuideTextTexture_ : guideTextTexture_);
		guideFooter_->SetTextureRect({0.0f, kGuideTextHeight * kGuideCardCount +
			static_cast<float>(footerIndex) * kGuideFooterHeight}, {kGuideTextWidth, kGuideFooterHeight});
	}
	guideFooter_->SetSize({kGuideTextWidth, kGuideFooterHeight});
	const int stepNumber = (std::min)(static_cast<int>(step_) + 1, static_cast<int>(Step::kComplete));
	stepNumber_->SetPosition({guidePosition.x + 32.0f, guidePosition.y + 12.0f});
	stepNumber_->SetTextureRect({64.0f * static_cast<float>(stepNumber), 0.0f}, {64.0f, 64.0f});
	visibleControlLabels_.fill(false);
	switch (step_) {
	case Step::kMove:
	case Step::kLure:
	case Step::kSelfHit:
		visibleControlLabels_[2] = true;
		break;
	case Step::kCreate:
	case Step::kRelease:
		visibleControlLabels_[0] = true;
		break;
	case Step::kGrow:
	case Step::kFeed:
		visibleControlLabels_[0] = true;
		visibleControlLabels_[1] = true;
		visibleControlLabels_[2] = true;
		break;
	case Step::kKick:
		visibleControlLabels_[3] = true;
		break;
	case Step::kComplete:
		break;
	}
	float controlX = guidePosition.x + 88.0f;
	for (std::size_t index = 0; index < controlLabels.size(); ++index) {
		// 操作画像の横幅が大きい課題でも、達成表示と重ならないようにする。
		visibleControlLabels_[index] = visibleControlLabels_[index] && successRemainingSeconds_ <= 0.0f;
		if (visibleControlLabels_[index]) {
			controlLabels[index]->SetPosition({controlX, guidePosition.y + 12.0f});
			controlX += controlLabels[index]->GetSize().x + 16.0f;
		}
	}
	successLabel_->SetPosition({guidePosition.x + kGuideWidth - 352.0f, guidePosition.y + 12.0f});
	constexpr Vector2 progressPosition{guidePosition.x + 32.0f, guidePosition.y + 184.0f};
	progressBackground_->SetPosition(progressPosition);
	progressBackground_->SetSize({kProgressWidth, 6.0f});
	progressBar_->SetPosition(progressPosition);
	progressBar_->SetSize({kProgressWidth * GetStepProgress(), 6.0f});
	if (boss_) {
		const float hpRatio = static_cast<float>(boss_->GetHp()) / static_cast<float>(boss_->GetMaxHp());
		bossHpBar_->SetSize({220.0f * hpRatio, 12.0f});
		bossHpNumber_->SetTextureRect({64.0f * static_cast<float>(std::clamp(boss_->GetHp(), 0, 9)), 0.0f},
		                              {64.0f, 64.0f});
	}
}

void TutorialScene::Draw() {
	Model::PreDraw();
	for (const auto& block : floorBlocks_) {
		floorModel_->Draw(*block, camera_);
	}
	player_->Draw();
	if (boss_) {
		boss_->Draw();
		if (step_ != Step::kComplete) {
			snowModel_->Draw(marker_, camera_, whiteTexture_, &markerColor_);
		}
	}
	Model::PostDraw();
	if (bossSelfHit_) {
		Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kAdd, Model::DepthTestMode::kReadOnly);
		effects_->Draw(camera_);
		Model::PostDraw();
	}
	Sprite::PreDraw();
	if (boss_) {
		bossHpPanel_->Draw();
		bossHpLabel_->Draw();
		bossHpNumber_->Draw();
		bossHpBackground_->Draw();
		if (boss_->GetHp() > 0) {
			bossHpBar_->Draw();
		}
	}
	guide_->Draw();
	guideText_->Draw();
	guideFooter_->Draw();
	if (step_ != Step::kComplete) {
		stepNumber_->Draw();
	}
	for (std::size_t index = 0; index < controlLabels_.size(); ++index) {
		if (visibleControlLabels_[index]) {
			const auto& labels = XboxController::GetInstance().IsConnected() ? xboxControlLabels_ : controlLabels_;
			labels[index]->Draw();
		}
	}
	progressBackground_->Draw();
	if (GetStepProgress() > 0.0f) {
		progressBar_->Draw();
	}
	if (successRemainingSeconds_ > 0.0f) {
		successLabel_->Draw();
	}
    whiteFade_->Draw();
	Sprite::PostDraw();
	
}
