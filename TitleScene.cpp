#include "TitleScene.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>
#include "Boss.h"
#include "Effects.h"
#include "GameMath.h"
#include "XboxController.h"

using namespace KamataEngine;

void TitleScene::Initialize() 
{
	//粉雪の初期化
	snowParticle_ = new FadeParticle();
	snowParticle_->Initialize();
void TitleScene::Initialize() {
	mapChipField_.LoadMapChipCSV("Resources/floor.csv");
	floorModel_.reset(Model::CreateFromOBJ("cube"));
	snowModel_.reset(Model::CreateFromOBJ("snow"));
	snows_.clear();
	draggedSnow_ = nullptr;

	//フェードイン
	fade_ = new Fade();
	fade_->Initialize();
	//タイトル開始時のフェードイン
	fade_->Start(Fade::Status::FadeIn, 1.0f, Fade::Type::Black);
	bossModel_.reset(Model::CreateFromOBJ("Boss"));
	bossTailModel_.reset(Model::CreateFromOBJ("BossTail"));
	iciclesModel_.reset(Model::CreateFromOBJ("BossTail"));
	Boss::SpawnSettings settings;
	settings.position = {-4.0f, 0.5f, 0.0f};
	settings.yaw = std::numbers::pi_v<float> * 0.5f;
	settings.tailCount = 20;

	//フェーズをフェードインに設定
	phase_ = Phase::kFadeIn;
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

	titleTextPoint.Initialize();
	TitletextModel.reset(Model::CreateFromOBJ("TITLE"));
	titleTextPoint.translation_ = {0.0f, 3.0f, 4.0f};
	titleTextPoint.rotation_ = {0.0f, ToRadian(-180.0f), 0.0f};
	titleTextPoint.scale_ = {2.0f, 1.0f, 2.0f};

	titleTextPoint.matWorld_ = MakeAffineMatrix(titleTextPoint.scale_, titleTextPoint.rotation_,
	                                            titleTextPoint.translation_);
	titleTextPoint.TransferMatrix();

	// TitleScene::Initialize() 内
	cameraController_.SetCamera(&camera_);
	cameraController_.Initialize(); // この中でCameraも初期化される

	camera_.translation_ = {0.0f, 20.0f, -3.0f};
	camera_.rotation_ = {1.48353f, 0.0f, 0.0f};
	fixedCameraPosition_ = camera_.translation_;

	// 床の範囲に合わせる。
	const float halfWidth = mapChipField_.GetLoadedBlockHorizontal() * MapChipField::kBlockWindth * 0.5f;

	const float halfDepth = mapChipField_.GetLoadedBlockVirtical() * MapChipField::kBlockHeight * 0.5f;

	cameraController_.SetMovableArea({-halfWidth, halfDepth, halfWidth, -halfDepth});
	cameraController_.SetGroundHeight(MapChipField::kTopDownFloorTop);
	cameraController_.UpdateShakeOnly(fixedCameraPosition_);
	GenerateFloor();
	camera_.UpdateMatrix();
	camera_.TransferMatrix();
	InitializeLighting();
	effects_ = new Effects;
	effects_->Initialize();
	effects_->SetLightGroup(lightGroup_.get());
	simulationAccumulator_ = 0.0f;
	hasPreviousMousePosition_ = false;
	previousTime_ = std::chrono::steady_clock::now();
	navigationPanel_.Initialize({256.0f, 568.0f}, {768.0f, 128.0f});
	startGuide_.reset(Sprite::Create(TextureManager::Load("Image/TitleStartGuide.png"), {288.0f, 584.0f}));
	startGuide_->SetSize({704.0f, 32.0f});
	skipGuide_.reset(Sprite::Create(TextureManager::Load("Image/TitleSkipGuide.png"), {288.0f, 640.0f}));
	skipGuide_->SetSize({704.0f, 32.0f});
	xboxStartGuide_.reset(Sprite::Create(TextureManager::Load("Image/XboxTitleStart.png"), {288.0f, 584.0f}));
	xboxStartGuide_->SetSize({704.0f, 32.0f});
	xboxSkipGuide_.reset(Sprite::Create(TextureManager::Load("Image/XboxTitleSkip.png"), {288.0f, 640.0f}));
	xboxSkipGuide_->SetSize({704.0f, 32.0f});
	// タイトルBGM: WAVのパス・音量・ループ。例: "sound/TitleBGM.wav"。空欄は無音。
	bgm_.Play("Resources/sound/TITLE.wav", 0.5f, true);
}

void TitleScene::Update() 
{
	//常に背景の粉雪を更新する
	snowParticle_->Update();
void TitleScene::InitializeLighting() {
	lightGroup_.reset(LightGroup::Create());
	lightGroup_->SetAmbientColor(titleAmbientColor_);
	for (int index = 0; index < LightGroup::kDirLightNum; ++index) {
		lightGroup_->SetDirLightActive(index, index == 0);
	}
	lightGroup_->SetDirLightDir(0, {-0.3f, 1.0f, -0.4f});
	lightGroup_->SetDirLightColor(0, {1.0f, 1.0f, 1.0f});
	for (int index = 0; index < LightGroup::kPointLightNum; ++index) {
		lightGroup_->SetPointLightActive(index, false);
	}

	switch (phase_) { 
	case Phase::kFadeIn:
		//フェードインが終わったらメイン状態へ移行
		if (fade_->IsFinished()) {
		
			phase_ = Phase::kMain;
		
		}

		break;

	case Phase::kMain:
		//スペースキーが押されたらフェードアウト開始
		if (Input::GetInstance()->PushKey(DIK_SPACE)) {
		
			phase_ = Phase::kFadeOut;

			//粉雪を吹雪に変化
			snowParticle_->Reset();
			fade_->Start(Fade::Status::FadeOut, 1.2f, Fade::Type::Blizzard);
		
		}
		break;

	case Phase::kFadeOut:
		//フェードアウトが終わったらシーン終了フラグを立てる
		if (fade_->IsFinished()) {
		
			finished_ = true;
		
		}
		break;

	for (int index = 0; index < LightGroup::kSpotLightNum; ++index) {
		lightGroup_->SetSpotLightActive(index, false);
	}
	for (int index = 0; index < LightGroup::kCircleShadowNum; ++index) {
		lightGroup_->SetCircleShadowActive(index, false);
	}
	titleLightSeconds_ = 0.0f;
	UpdateTitleLighting(0.0f);
	floorModel_->SetLightGroup(lightGroup_.get());
	bossModel_->SetLightGroup(lightGroup_.get());
	bossTailModel_->SetLightGroup(lightGroup_.get());
	TitletextModel->SetLightGroup(lightGroup_.get());
	snowModel_->SetLightGroup(lightGroup_.get());
}

void TitleScene::Update() {
	const auto now = std::chrono::steady_clock::now();
	const float deltaTime = std::clamp(std::chrono::duration<float>(now - previousTime_).count(), 0.0f, 0.05f);
	previousTime_ = now;

	UpdateTitleLighting(deltaTime);
	mousePoint = Input::GetInstance()->GetMousePosition();
	// 押した瞬間に1個生成し、その後の長押しドラッグだけを力として使う。
	if (Input::GetInstance()->IsTriggerMouse(0)) {
		draggedSnow_ = nullptr;
		SpawnMaxSnow();
		previousMousePoint_ = mousePoint;
		Vector3 mouseFloorPosition{};
		hasPreviousMousePosition_ = TryGetMouseFloorPosition(mousePoint, mouseFloorPosition);
	}
	if (Input::GetInstance()->IsPressMouse(0)) {
		ApplySnowDrag();
	}
	else {
		// 離した後は追加で力を加えず、物理更新による慣性で転がす。
		draggedSnow_ = nullptr;
		hasPreviousMousePosition_ = false;
	}

	// Bossの足跡は60Hzを維持し、雪玉は120Hzで床・雪玉・Bossとの接触を更新する。
	simulationAccumulator_ += deltaTime;
	while (simulationAccumulator_ >= kBossUpdateStep) {
		boss_->Update(kBossUpdateStep);
		std::vector<Vector3> cutPositions;
		boss_->DrainRemovedTailPositions(cutPositions);
		if (!cutPositions.empty()) {
			ShowBossSelfHit(cutPositions);
		}
		constexpr int kSnowSubsteps = static_cast<int>(kBossUpdateStep / kPhysicsStep);
		for (int step = 0; step < kSnowSubsteps; ++step) {
			UpdateSnowPhysics(kPhysicsStep);
			CheckBossSnowCollisions();
		}
		simulationAccumulator_ -= kBossUpdateStep;
	}
	ShowSnowEffects();

	// Spawnした粒子を、このフレームの描画に反映する。
	effects_->Update(deltaTime);

	// 固定位置を基準に、揺れだけ適用する。
	cameraController_.UpdateShakeOnly(fixedCameraPosition_);

	// 前の画面で押していたSpaceの長押しでは進めず、タイトルで押した瞬間に進む。
	if (Input::GetInstance()->TriggerKey(DIK_SPACE) ||
		XboxController::GetInstance().IsTriggered(XboxController::Action::Confirm)) {
		finished_ = true;
		titleScene = false;
	}
	else if (Input::GetInstance()->TriggerKey(DIK_R) ||
		XboxController::GetInstance().IsTriggered(XboxController::Action::RetryOrSkip)) {
		skip_ = true;
		titleScene = false;
	}
}

	//フェード更新の呼び出し
	fade_->Update();
bool TitleScene::TryGetMouseFloorPosition(const Vector2& mousePosition, Vector3& position) const {
	RECT clientRect{};
	if (!GetClientRect(WinApp::GetInstance()->GetHwnd(), &clientRect)) {
		return false;
	}
	const float width = static_cast<float>(clientRect.right - clientRect.left);
	const float height = static_cast<float>(clientRect.bottom - clientRect.top);
	if (width <= 0.0f || height <= 0.0f || mousePosition.x < 0.0f || mousePosition.x >= width ||
		mousePosition.y < 0.0f || mousePosition.y >= height) {
		return false;
	}

	// ピクセル座標をワールド座標として使わず、カメラから床へ伸びる線を求める。
	const Vector3 localDirection{
		(mousePosition.x / width * 2.0f - 1.0f) / camera_.matProjection.m[0][0],
		(1.0f - mousePosition.y / height * 2.0f) / camera_.matProjection.m[1][1],
		1.0f
	};
	const Matrix4x4 rotation = MakeRotateXMatrix(camera_.rotation_.x) *
		MakeRotateYMatrix(camera_.rotation_.y) * MakeRotateZMatrix(camera_.rotation_.z);
	const Vector3 direction = RotateVector(localDirection, rotation);
	if (std::abs(direction.y) < 0.00001f) {
		return false;
	}
	const float distance = (MapChipField::kTopDownFloorTop - camera_.translation_.y) / direction.y;
	if (distance < 0.0f) {
		return false;
	}
	position = camera_.translation_ + direction * distance;
	position.y = MapChipField::kTopDownFloorTop;
	return true;
}

void TitleScene::ApplySnowDrag() {
	if (draggedSnow_ == nullptr) {
		return;
	}
	Vector3 currentPosition{};
	Vector3 previousPosition{};
	if (!TryGetMouseFloorPosition(mousePoint, currentPosition)) {
		hasPreviousMousePosition_ = false;
		return;
	}
	// 同じカメラで前後のマウス位置を変換し、揺れによる移動を力に含めない。
	if (hasPreviousMousePosition_ && TryGetMouseFloorPosition(previousMousePoint_, previousPosition)) {
		const Vector3 displacement = currentPosition - previousPosition;
		if (LengthSquared(displacement) > 0.0f) {
			// Kickは速度を設定するAPIなので、今の速度にドラッグ分を加えて渡す。
			// マウスを止めた間は上書きせず、摩擦・衝突による速度変化を維持する。
			Vector3 velocity = draggedSnow_->GetVelocity();
			velocity.y = 0.0f;
			velocity += displacement * (std::max)(0.0f, snowInteractionSettings_.dragVelocityPerDistance);
			const float speed = Length(velocity);
			const float maxSpeed = (std::max)(0.0f, snowInteractionSettings_.maxSnowSpeed);
			if (speed > maxSpeed && speed > 0.0f) {
				velocity *= maxSpeed / speed;
			}
			if (Length(velocity) > 0.0f) {
				draggedSnow_->Kick(velocity, Length(velocity));
			}
			else {
				// 逆向きのドラッグで速度が相殺された場合。Kickは速度0を受け付けないため、
				// 同じ位置への配置更新を使って停止させる。
				Vector3 placementOrigin = draggedSnow_->GetPos();
				placementOrigin.z -= draggedSnow_->GetRadius() + snowSettings_.placementGap;
				draggedSnow_->UpdateHeld(placementOrigin, {}, 0.0f, 0.0f,
				                         MapChipField::kTopDownFloorTop, 0.0f, &mapChipField_);
			}
		}
	}
	previousMousePoint_ = mousePoint;
	hasPreviousMousePosition_ = true;
}

	delete fade_;
	delete snowParticle_;
void TitleScene::SpawnMaxSnow() {
	Vector3 position{};
	if (!TryGetMouseFloorPosition(mousePoint, position)) {
		return;
	}

	Snow::Settings settings = snowSettings_;
	settings.initialRadius = settings.maxRadius;
	const float halfWidth = mapChipField_.GetLoadedBlockHorizontal() * MapChipField::kBlockWindth * 0.5f;
	const float halfDepth = mapChipField_.GetLoadedBlockVirtical() * MapChipField::kBlockHeight * 0.5f;
	// 玉全体が床の範囲に収まる場所だけに置く。範囲外クリックを端へ補正しない。
	if (std::abs(position.x) + settings.maxRadius > halfWidth ||
		std::abs(position.z) + settings.maxRadius > halfDepth) {
		return;
	}
	const auto column = static_cast<uint32_t>(std::floor((position.x + halfWidth) / MapChipField::kBlockWindth));
	const auto row = static_cast<uint32_t>(std::floor((halfDepth - position.z) / MapChipField::kBlockHeight));
	if (mapChipField_.GetMapChipTypeByIndex(column, row) != MapChipType::kBlock) {
		return;
	}

	auto snow = std::make_unique<Snow>();
	snow->SetSettings(settings);
	snow->Initialize(position);
	// 最大サイズで初期化した後、質量計算の基準半径を本来の設定へ戻す。
	snow->SetSettings(snowSettings_);
	// InitializeはPlayerの正面へずらすため、既存の配置APIでクリック位置へ置き直す。
	// yaw=0・Playerの半幅=0に対応する基準点を逆算し、固定の補正値を持たない。
	Vector3 placementOrigin = position;
	placementOrigin.z -= settings.maxRadius + settings.placementGap;
	snow->UpdateHeld(placementOrigin, {}, 0.0f, 0.0f,
	                 MapChipField::kTopDownFloorTop, 0.0f, &mapChipField_);
	snow->Release();
	snow->NotifyCreated();
	snows_.push_back(std::move(snow));
	draggedSnow_ = snows_.back().get();
}

void TitleScene::Draw()
{
	Sprite::PreDraw();
void TitleScene::UpdateSnowPhysics(float deltaTime) {
	for (auto it = snows_.begin(); it != snows_.end();) {
		Snow& snow = **it;
		// 既存APIはPlayerの接触点を必須とする。Playerを生成せず、雪玉の直径分上の
		// 非接触点を渡すことで、架空のPlayerに押されず床・重力・摩擦だけを更新する。
		Vector3 nonContactPosition = snow.GetPos();
		nonContactPosition.y += snow.GetRadius() * 2.0f + snowSettings_.contactMargin;
		snow.UpdatePhysics(deltaTime, mapChipField_, nonContactPosition, {}, 0.0f);
		if (snow.GetPos().y < snowInteractionSettings_.despawnY) {
			if (draggedSnow_ == &snow) {
				draggedSnow_ = nullptr;
			}
			it = snows_.erase(it);
		}
		else {
			++it;
		}
	}

	
	
	//吹雪を描画
	snowParticle_->Draw();
	// 重なりを解消し、既存の質量・反発係数に従って速度を伝える。
	// 壁際や複数個の重なりも、Snow側の設定回数だけ繰り返して解く。
	for (int iteration = 0; iteration < snowSettings_.collisionIterations; ++iteration) {
		for (std::size_t first = 0; first < snows_.size(); ++first) {
			for (std::size_t second = first + 1; second < snows_.size(); ++second) {
				snows_[first]->SnowToSnowCollision(*snows_[second]);
			}
		}
		for (const auto& snow : snows_) {
			if (LengthSquared(snow->GetVelocity()) > 0.0f) {
				continue;
			}
			// 停止中のSnowはUpdatePhysics内で早期returnするため、重なり補正で
			// 外周へ押された分を既存の配置APIで解消する。速度0の玉だけに適用し、
			// 動いている玉の速度や回転をUpdateHeldで消さないようにする。
			Vector3 placementOrigin = snow->GetPos();
			placementOrigin.z -= snow->GetRadius() + snowSettings_.placementGap;
			snow->UpdateHeld(placementOrigin, {}, 0.0f, 0.0f,
			                 MapChipField::kTopDownFloorTop, 0.0f, &mapChipField_);
		}
	}
}

	Sprite::PostDraw();
void TitleScene::CheckBossSnowCollisions() {
	for (auto it = snows_.begin(); it != snows_.end();) {
		Snow& snow = **it;
		const Vector3 position = snow.GetPos();
		const float radius = snow.GetRadius();
		const Vector3 mouthPosition = boss_->GetMouthPos();
		const bool atMouth = IsCollisionBallToBall(position, radius,
		                                           mouthPosition, boss_->GetMouthRadius()) != 0;
		// 本体・尻尾より口を優先し、食べられたときだけ雪玉を消して節を増やす。
		if (atMouth && snow.IsSizeMax() && boss_->TryEatSnow()) {
			SpawnSnowParticles(mouthPosition, {1.0f, 0.85f, 0.45f, 1.0f}, snowEffectSettings_.eatSpeed);
			SpawnSnowParticles(boss_->GetTailPos(boss_->GetTailCount() - 1),
			                   {0.75f, 0.93f, 1.0f, 1.0f}, snowEffectSettings_.eatSpeed);
			boss_->RequestPulse(0.25f, 0.25f);
			cameraController_.RequestShake(0.3f, 8.0f);
			if (draggedSnow_ == &snow) {
				draggedSnow_ = nullptr;
			}
			it = snows_.erase(it);
			continue;
		}

	//フェード描画の呼び出し
	fade_->Draw();
		bool bodyHit = IsCollisionBallToBall(position, radius,
		                                     boss_->GetWorldTransform().translation_, boss_->GetHeadBodyRadius()) != 0;
		for (std::size_t index = 0; index < boss_->GetTailCount() && !bodyHit; ++index) {
			bodyHit = IsCollisionBallToBall(position, radius,
			                                boss_->GetTailPos(index), boss_->GetTailRadius()) != 0;
		}
		if (bodyHit || atMouth) {
			// 本編と同じく、口以外への直撃は雪玉が砕ける。BossのHPは減らさない。
			SpawnSnowParticles(position, {0.75f, 0.93f, 1.0f, 1.0f}, Length(snow.GetVelocity()));
			if (draggedSnow_ == &snow) {
				draggedSnow_ = nullptr;
			}
			it = snows_.erase(it);
		}
		else {
			++it;
		}
	}
}

void TitleScene::ShowSnowEffects() {
	std::vector<Snow::EffectEvent> events;
	for (const auto& snow : snows_) {
		snow->DrainEffectEvents(events);
	}
	for (const Snow::EffectEvent& event : events) {
		// ドラッグはKickの速度設定だけを利用する。毎フレームのキック演出は出さない。
		if (event.type == Snow::EffectType::kKick) {
			continue;
		}
		const bool created = event.type == Snow::EffectType::kCreate;
		SpawnSnowParticles(event.position,
		                   created ? Vector4{1.0f, 1.0f, 1.0f, 1.0f} : Vector4{0.75f, 0.93f, 1.0f, 1.0f},
		                   created ? snowEffectSettings_.createSpeed : event.impactSpeed);
	}
}

void TitleScene::SpawnSnowParticles(const Vector3& position, const Vector4& color, float speed) {
	for (int index = 0; index < snowEffectSettings_.particleCount; ++index) {
		if (!effects_->Spawn({
			position, Random::Direction() * speed, color,
			snowEffectSettings_.particleSize, snowEffectSettings_.lifeTime,
			snowEffectSettings_.gravity, snowEffectSettings_.drag
		})) {
			break;
		}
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

void TitleScene::ShowBossSelfHit(const std::vector<Vector3>& cutPositions) {
	boss_->RequestDamageFlash(); // 白く光らせる
	boss_->RequestPulse(0.3f, 0.2f); // 一瞬膨らませる
	cameraController_.RequestShake(0.5f, 14.0f);

	// 切断された各節の位置から粒子を出す。
	for (const Vector3& position : cutPositions) {
		for (int index = 0; index < 12; ++index) {
			const Vector3 direction = Random::Direction();

			effects_->Spawn({
				position,
				direction * 3.0f,
				{1.0f, 0.65f, 0.3f, 1.0f},
				0.08f, // 大きさ
				0.65f, // 寿命
				3.0f, // 重力
				2.0f // 空気抵抗
			});
		}
	}
}

TitleScene::~TitleScene() {
	titleScene = false;
	delete effects_;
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
	for (const auto& snow : snows_) {
		snow->Draw(snowModel_.get(), &camera_);
	}
	TitletextModel->Draw(titleTextPoint, camera_);

	Model::PostDraw();

	// 粒子は加算合成で描画する。
	Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kAdd, Model::DepthTestMode::kReadOnly);

	effects_->Draw(camera_);
	Model::PostDraw();
	Sprite::PreDraw();
	navigationPanel_.Draw();
	if (XboxController::GetInstance().IsConnected()) {
		xboxStartGuide_->Draw();
		xboxSkipGuide_->Draw();
	} else {
		startGuide_->Draw();
		skipGuide_->Draw();
	}
	Sprite::PostDraw();
}

void TitleScene::UpdateTitleLighting(float deltaTime) {
	titleLightSeconds_ += deltaTime;
	for (std::size_t slot = 0; slot < titleSpotLights_.size(); ++slot) {
		const int index = static_cast<int>(slot);
		const TitleSpotLightSettings& settings = titleSpotLights_[slot];
		const float phase = kTwoPi * titleLightSeconds_ / (std::max)(settings.periodSeconds, 0.001f) +
			ToRadian(settings.phaseDegrees);
		const float yaw = ToRadian(settings.yawSwingDegrees) * std::sin(phase);
		const float pitch = ToRadian(settings.pitchSwingDegrees) * std::cos(phase);
		const Vector3 baseDirection = Normalize(settings.target - titleSpotPosition_);
		const Vector3 direction = RotateVector(baseDirection, MakeRotateXMatrix(pitch) * MakeRotateYMatrix(yaw));

		// APIは光が進む方向を受け取り、エンジン側でシェーダー用の逆方向へ変換する。
		lightGroup_->SetSpotLightActive(index, true);
		lightGroup_->SetSpotLightPos(index, titleSpotPosition_);
		lightGroup_->SetSpotLightDir(index, direction);
		lightGroup_->SetSpotLightColor(index, settings.color);
		lightGroup_->SetSpotLightIntensity(index, settings.intensity);
		lightGroup_->SetSpotLightRadius(index, settings.radius);
		lightGroup_->SetSpotLightDecay(index, settings.decay);
		lightGroup_->SetSpotLightFactorAngle(index, {
			ToRadian(settings.innerAngleDegrees), ToRadian(settings.outerAngleDegrees)
		});
	}
	lightGroup_->Update();
}
