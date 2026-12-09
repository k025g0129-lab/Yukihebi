#include "Boss.h"
#include "Player.h"

Boss::Boss() = default;

Boss::~Boss() {
	delete titleScene_;
}

void Boss::Initialize(Model* model, Model* tailModel, Model* IciclesModel, const Camera* camera, Player* player) {
	Initialize(model, tailModel, IciclesModel, camera, player, SpawnSettings{});
}


void Boss::Initialize(Model* model, Model* tailModel, Model* IciclesModel, const Camera* camera, Player* player,
                      const SpawnSettings& settings) {
	behavior_ = Behavior::kTrackingWalk;
	preBehavior_ = Behavior::kTrackingWalk;
	behaviorRequest_ = Behavior::kUnknown;
	movementMode_ = settings.movementMode;
	trackingWalkT = 0.0f;

	hp_ = kMaxHp;
	velocity_ = {};
	selfCollisionAgeSeconds_ = 0.0f;
	selfHitCooldownRemaining_ = 0.0f;
	damageFlashRemaining_ = 0.0f;
	pulseRemaining_ = 0.0f;
	pulseDuration_ = 0.0f;
	pulseAmount_ = 0.0f;
	removedTailPositions_.clear();
	soundEvents_.clear();
	titleScene_ = new TitleScene;
	camera_ = camera;
	model_ = model;
	worldTransform_.Initialize();
	worldTransform_.scale_ = {0.5f, 0.5f, 0.5f};
	worldTransform_.translation_ = settings.position;
	worldTransform_.rotation_ = {0.0f, settings.yaw, 0.0f};
	if (movementMode_ == MovementMode::kCombat && settings.bodyPath.empty()) {
		worldTransform_.rotation_.y += float(kPi);
		
	}

	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_,
	                                             worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	color_.Initialize();
	// 通常時は元の見た目のまま。被ダメージ時だけ ApplyVisual で白くする。
	color_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	player_ = player;

	// 尻尾
	tailModel_ = tailModel;

	InitializeTails(settings);

	//bossTails_.clear();
	//tailsGroundPos_.clear();
	//for (int i = 0; i < kDefaultMaxTail; ++i) {
	//	AddTail();
	//}

	mouth.Initialize(tailModel_, camera_, GetMouthPos());
	mouth.SetColor(Vector4{1.0f, 0.0f, 0.0f, 1.0f});

	tailSlap = RaiseTail;

	//つらら
	iciclesModel_ = IciclesModel;


	chargTimeRate_ = 1.0f;

	warningModel_ = tailModel;
	attackWarning.Initialize(warningModel_);
	damageT = 0.0f;
	isDamaged = false;
	IsTrainRushOutside();
}

//void Boss::InitializeFootprints(const std::vector<Vector3>& bodyPath) {
//	footprints_.clear();
//	Vector3 position = worldTransform_.translation_;
//	std::size_t waypoint = 0;
//	for (int index = 0; index < kMaxFootprint; ++index) {
//		float remainingDistance = index > 0 ? kMaxWalkSpeed : 0.0f;
//		while (remainingDistance > 0.0f && waypoint < bodyPath.size()) {
//			const Vector3 offset = bodyPath[waypoint] - position;
//			const float distance = Length(offset);
//			if (distance <= remainingDistance) {
//				position = bodyPath[waypoint++];
//				remainingDistance -= distance;
//			}
//			else {
//				position += offset * (remainingDistance / distance);
//				remainingDistance = 0.0f;
//			}
//		}
//		// 空の経路、または経路の終端では、その位置を残りの足跡にも使う。
//		footprints_.push_back({position, worldTransform_.rotation_});
//	}
//}

void Boss::InitializeTails(const SpawnSettings& settings) {
	bossTails_.clear();
	tailsGroundPos_.clear();

	int count = std::clamp(settings.tailCount, 0, kMaxTail);

	// 現在の座標
	Vector3 pos = worldTransform_.translation_;

	// 基本は頭の後ろ方向
	float angle = worldTransform_.rotation_.y - kPi;

	Vector3 direction = {std::sinf(angle), 0.0f, std::cosf(angle)};

	// 現在目指している経由地点
	std::size_t waypoint = 0;

	for (int i = 0; i < count; i++) {
		float remainingDistance = tailInterval;

		while (remainingDistance > 0.000001f) {
			// 指定された経路が残っている場合
			if (waypoint < settings.bodyPath.size()) {
				Vector3 offset = settings.bodyPath[waypoint] - pos;
				offset.y = 0.0f;

				float distance = Length(offset);

				// 既に経由地点に到着している
				if (distance <= 0.000001f) {
					waypoint++;
					continue;
				}

				direction = offset / distance;

				// 次の経由地点まで進める場合
				if (distance <= remainingDistance) {
					pos += direction * distance;
					remainingDistance -= distance;
					waypoint++;
				}
				else {
					pos += direction * remainingDistance;
					remainingDistance = 0.0f;
				}
			}
			else {
				// 経路がない、または経路の終端
				// 現在の方向へそのまま伸ばす
				pos += direction * remainingDistance;
				remainingDistance = 0.0f;
			}
		}

		// 尻尾を生成
		bossTails_.push_back(std::make_unique<BossTail>());
		bossTails_.back()->Initialize(tailModel_, camera_, pos);

		// 地上座標にも登録
		tailsGroundPos_.push_back(pos);
	}
}

void Boss::Update(float deltaTime) {
	// Title/Tutorialのように通知を使わないSceneでも、未回収の通知を蓄積させない。
	soundEvents_.clear();
	if (deltaTime <= 0.0f || IsDead()) {
		return;
	}

	IciclesUpdate(deltaTime);

	const Vector3 previousPosition = worldTransform_.translation_;
	selfCollisionAgeSeconds_ += deltaTime;
	selfHitCooldownRemaining_ = (std::max)(0.0f, selfHitCooldownRemaining_ - deltaTime);
	damageFlashRemaining_ = (std::max)(0.0f, damageFlashRemaining_ - deltaTime);
	pulseRemaining_ = (std::max)(0.0f, pulseRemaining_ - deltaTime);

	// 追従専用では攻撃の状態遷移・抽選を一切通さない。
	if (movementMode_ == MovementMode::kFollowOnly) {
		UpdateFollowing();
	}
	else {
		BehaviorRequest();
		BehaviorUpdate();
	}
	velocity_ = (worldTransform_.translation_ - previousPosition) / deltaTime;

	//口
	mouth.SetPos(GetMouthPos());
	mouth.Update();


	ApplyVisual();

	CheckSelfCollision();
}

void Boss::Draw() {
	//mouth.Draw();
	model_->Draw(worldTransform_, *camera_, &color_);

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		tail->Draw();
	}

	for (std::unique_ptr<IIcicles>& icicle : icicles_) {
		icicle->Draw();
	}

	if (sweepingAttack == FaceTowardFanCharge && behavior_ == Behavior::kSweeping) {
		attackWarning.Draw(*camera_);
	}
}

void Boss::DrawDefeat(std::size_t destroyedTailCount) {
	for (std::size_t index = destroyedTailCount; index < bossTails_.size(); ++index) {
		bossTails_[index]->Draw();
	}
}

void Boss::DrainSoundEvents(std::vector<SoundEvent>& events) {
	events.insert(events.end(), soundEvents_.begin(), soundEvents_.end());
	soundEvents_.clear();
}

void Boss::BehaviorRequest() {

	if (isDamaged) {
		behaviorRequest_ = Behavior::kDamageReaction;
		isDamaged = false;
	}


	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;

		if (IsBerserk()) {
			chargTimeRate_ = 0.6f;
		}


		switch (behavior_) {
		case Behavior::kTrackingWalk:
			TrackingWalkInitialize();
			break;
		case Behavior::kDeath:
			break;
		case Behavior::kDamageReaction:
			DamageInitialize();
			break;
		case Behavior::kRush:
			RushInitialize();
			break;
		case Behavior::kSweeping:
			SweepingInitialize();
			break;
		case Behavior::kTailSlap:
			TailSlapInitialize();

			break;
		case Behavior::kTrainRush:
			TrainRushInitialize();

			break;

		default:
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
		preBehavior_ = behavior_;
	}
}

void Boss::BehaviorUpdate() {
	switch (behavior_) {
	case Behavior::kTrackingWalk:
		TrackingWalkUpdate();
		break;
	case Behavior::kDeath:
		break;
	case Behavior::kDamageReaction:
		DamageUpdate();
		break;
	case Behavior::kRush:
		RushUpdate();
		break;
	case Behavior::kSweeping:
		SweepingUpdate();
		break;
	case Behavior::kTailSlap:
		TailSlapUpdate();

		break;

	case Behavior::kTrainRush:
		TrainRushUpdate();

		break;

	default:
		break;
	}
}

Behavior Boss::BehaviorLottery() {

	candidates.clear();	

	////追従
	PreBehaviorGatya(Behavior::kTrackingWalk);

	//突撃
	PreBehaviorGatya(Behavior::kRush);


	////薙ぎ払い
	if (IsCanSweeping()) {
		PreBehaviorGatya(Behavior::kSweeping);

	}

	//尻尾叩きつけ、つらら落とし
	if (IsCanTailSlap()) {
		PreBehaviorGatya(Behavior::kTailSlap);

	}

	if (IsBerserk()) {
		candidates.push_back(Behavior::kTrainRush);
	}





	return candidates[std::rand() % candidates.size()];
}

void Boss::PreBehaviorGatya(Behavior behavior) {
	if (preBehavior_ != behavior) {
		for (int i = 0; i < 3; i++) {
			candidates.push_back(behavior);
		}

	} else {
		candidates.push_back(behavior);
	}

}

void Boss::FaceTowardPlayer() {
	//顔をプレイヤーの方向に徐々に向けさせる
	if (player_ == nullptr) {
		const Vector2 mouse = Input::GetInstance()->GetMousePosition();

		// 画面座標から、カメラを基準とした方向を求める。
		const float x = (mouse.x / WinApp::kWindowWidth * 2.0f - 1.0f) / camera_->matProjection.m[0][0];

		const float y = (1.0f - mouse.y / WinApp::kWindowHeight * 2.0f) / camera_->matProjection.m[1][1];

		// カメラの傾きを反映する。
		const float angle = camera_->rotation_.x;
		const float directionY = y * std::cos(angle) - std::sin(angle);
		const float directionZ = y * std::sin(angle) + std::cos(angle);

		if (std::abs(directionY) < 0.00001f) {
			return;
		}

		// ボスと同じ高さになる位置を求める。
		const float targetY = worldTransform_.translation_.y;
		const float distance = (targetY - camera_->translation_.y) / directionY;

		playerPos = {camera_->translation_.x + x * distance, targetY, camera_->translation_.z + directionZ * distance};
	}
	else {
		playerPos = player_->GetVector3();
	}

	float turnAngle = 0.0f;

	float dx = playerPos.x - worldTransform_.translation_.x;
	float dz = playerPos.z - worldTransform_.translation_.z;

	if (dx * dx + dz * dz <= 0.01f) {
		return;
	}

	float targetAngle = std::atan2(dx, dz);
	turnAngle = targetAngle - worldTransform_.rotation_.y;
	turnAngle = std::atan2(std::sinf(turnAngle), std::cosf(turnAngle));
	turnAngle = std::clamp(turnAngle, -kMaxWalkTurnAngle, kMaxWalkTurnAngle);

	worldTransform_.rotation_.y += turnAngle;
}

void Boss::MeanderingFaceTowardPlayer(float meanderingAngle) {
	// 顔をプレイヤーの方向に徐々に向けさせる
	if (player_ == nullptr) {
		const Vector2 mouse = Input::GetInstance()->GetMousePosition();

		// 画面座標から、カメラを基準とした方向を求める。
		const float x = (mouse.x / WinApp::kWindowWidth * 2.0f - 1.0f) / camera_->matProjection.m[0][0];

		const float y = (1.0f - mouse.y / WinApp::kWindowHeight * 2.0f) / camera_->matProjection.m[1][1];

		// カメラの傾きを反映する。
		const float angle = camera_->rotation_.x;
		const float directionY = y * std::cos(angle) - std::sin(angle);
		const float directionZ = y * std::sin(angle) + std::cos(angle);

		if (std::abs(directionY) < 0.00001f) {
			return;
		}

		// ボスと同じ高さになる位置を求める。
		const float targetY = worldTransform_.translation_.y;
		const float distance = (targetY - camera_->translation_.y) / directionY;

		playerPos = {camera_->translation_.x + x * distance, targetY, camera_->translation_.z + directionZ * distance};
	} else {
		playerPos = player_->GetVector3();
	}

	float turnAngle = 0.0f;

	float dx = playerPos.x - worldTransform_.translation_.x;
	float dz = playerPos.z - worldTransform_.translation_.z;

	if (dx * dx + dz * dz <= 0.01f) {
		return;
	}

	float targetAngle = std::atan2(dx, dz) + meanderingAngle;
	turnAngle = targetAngle - worldTransform_.rotation_.y;
	turnAngle = std::atan2(std::sinf(turnAngle), std::cosf(turnAngle));
	turnAngle = std::clamp(turnAngle, -kMaxWalkTurnAngle, kMaxWalkTurnAngle);

	worldTransform_.rotation_.y += turnAngle;

}


void Boss::NotFaceTowardPlayer() {
	// 顔をプレイヤーの逆方向に徐々に向けさせる

	playerPos = player_->GetVector3();
	float turnAngle = 0.0f;

	float dx = playerPos.x - worldTransform_.translation_.x;
	float dz = playerPos.z - worldTransform_.translation_.z;

	if (dx * dx + dz * dz <= 0.01f) {
		return;
	}

	float targetAngle = std::atan2(-dx, -dz);
	turnAngle = targetAngle - worldTransform_.rotation_.y;
	turnAngle = std::atan2(std::sinf(turnAngle), std::cosf(turnAngle));
	turnAngle = std::clamp(turnAngle, -kMaxWalkTurnAngle / 2.0f, kMaxWalkTurnAngle / 2.0f);

	worldTransform_.rotation_.y += turnAngle;
}

void Boss::TrackingWalkInitialize() {
	trackingWalkT = 0.0f;
}

void Boss::TrackingWalkUpdate() {
	trackingWalkT += 1.0f / 60.0f;
	//UpdateFollowing();
	UpdateMeanderingFollowing();
	
	if (trackingWalkT >= kMaxTrackingWalkTime) {
		behaviorRequest_ = BehaviorLottery();
	}
}

void Boss::UpdateFollowing() {
	//顔の向きを徐々にプレイヤーに向ける
	FaceTowardPlayer();

	//その方向に移動
	worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * GetWalkSpeed();
	worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * GetWalkSpeed();

	//尻尾
	TailsTrackingUpdate();
	//StraightTailsUpdate();
}

void Boss::UpdateMeanderingFollowing() {

	float meanderingAngle = std::sin(trackingWalkT * 2.0f * float(kPi) / kMeanderingTime) * kMeanderingAngle;


	//プレイヤーに向けて蛇行
	MeanderingFaceTowardPlayer(meanderingAngle);

	// その方向に移動
	worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * GetWalkSpeed();
	worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * GetWalkSpeed();

	// 尻尾
	TailsTrackingUpdate();

}

void Boss::RushInitialize() {
	rushT = 0;
	rushAttack = FaceTowardCharge;
	soundEvents_.push_back(SoundEvent::kRushCharge);
	rushStartAngle = worldTransform_.rotation_.y;
}

void Boss::RushUpdate() {
	//突撃内容を変える,以下は旧

	rushT += 1.0f / 60.0f;

	switch (rushAttack) {
	case FaceTowardCharge:
		RushFaceTowardPlayer();
		//StraightTailsUpdate();

		if (rushT > GetChargTime(kMaxFaceTowardChargeTime)) {
			rushAttack = NotTowardCharge;
			rushT = 0.0f;
		}


		break;
	case NotTowardCharge:
		//StraightTailsUpdate();
		if (rushT > GetChargTime(kMaxRushChargeTime)) {
			rushAttack = Rush;
			rushT = 0.0f;
			soundEvents_.push_back(SoundEvent::kRushStart);
		}
		break;
	case Rush:
		// その方向に移動
		worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * GetRushSpeed();
		worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * GetRushSpeed();

		TailsTrackingUpdate();

		if (rushT > GetChargTime(kMaxRushTime)) {
			soundEvents_.push_back(SoundEvent::kAttackEnd);
			rushAttack = FaceTowardCharge;
			rushT = 0.0f;
			behaviorRequest_ = BehaviorLottery();
		}
		break;
	}
}

void Boss::RushFaceTowardPlayer() {
	FaceTowardPlayer();

	float angleDiff = worldTransform_.rotation_.y - rushStartAngle;
	angleDiff = std::atan2(std::sinf(angleDiff), std::cosf(angleDiff));
	angleDiff = std::clamp(angleDiff, -kMaxRushAimAngle, kMaxRushAimAngle);

	worldTransform_.rotation_.y = rushStartAngle + angleDiff;
}

void Boss::SweepingInitialize() {
	sweepingAttack = FaceTowardFanCharge;
	sweepingT = 0.0f;
	soundEvents_.push_back(SoundEvent::kSweepCharge);
}

void Boss::SweepingUpdate() {
	sweepingT += 1.0f / 60.0f;

	switch (sweepingAttack) {
	case FaceTowardFanCharge:
		FaceTowardPlayer();
		TailsFanUpdate();

		attackWarning.Update(worldTransform_.translation_, static_cast<float>(bossTails_.size()) * tailInterval,sweepingT);

		if (sweepingT > GetChargTime(kMaxSweepingChargeTime)) {
			sweepingStartAngle = worldTransform_.rotation_.y;
			sweepingT = 0.0f;
			sweepingAttack = Attack;
			soundEvents_.push_back(SoundEvent::kSweepStart);
		}

		break;
	case Attack:
		SweepingAttackUpdate();
		break;
	}
}

void Boss::TailsFanUpdate() {
	float lerpT = 0.08f;


	//次への向き
	float toNextAngle = worldTransform_.rotation_.y - 3.14f + kTailsFanAngle;

	//一個前の座標(頭から尻尾1)
	Vector3 ordPrevPos = worldTransform_.translation_;
	Vector3 targetPrevPos = worldTransform_.translation_;

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		//現在の尻尾の位置
		Vector3 ordPos = tail->GetPos();

		float dx = ordPos.x - ordPrevPos.x;
		float dz = ordPos.z - ordPrevPos.z;

		//現在の角度
		float currentAngle = toNextAngle;

		//保険
		if (dx * dx + dz * dz > 0.001f) {
			currentAngle = std::atan2(dx, dz);
		}

		//角度の差
		float angleDiff = toNextAngle - currentAngle;
		angleDiff = std::atan2(std::sinf(angleDiff), std::cosf(angleDiff));

		currentAngle += angleDiff * lerpT;

		//計算
		Vector3 pos = targetPrevPos;
		pos.x += std::sinf(currentAngle) * tailInterval;
		pos.z += std::cosf(currentAngle) * tailInterval;


		// その足跡の位置に尻尾を配置
		tail->SetPos(pos);

		// 尻尾を更新
		tail->Update();

		ordPrevPos = ordPos;
		targetPrevPos = pos;

		toNextAngle += kTailsFanAngle;
	}

	SaveTailGroundPos();
}

void Boss::SweepingAttackUpdate() {
	//イージングT
	float t = std::clamp(sweepingT / GetChargTime(kMaxSweepingAttackTime), 0.0f, 1.0f);
	t = Ease::EaseInOutBack(t);

	//頭
	worldTransform_.rotation_.y = sweepingStartAngle + 3.14f * 2.0f * t;

	//尻尾
	float fanAngle = kTailsFanAngle * (1.0f - 2.0f * t);
	float nextFanAngle = worldTransform_.rotation_.y - 3.14f + fanAngle;

	Vector3 pos = worldTransform_.translation_;

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		pos.x += std::sinf(nextFanAngle) * tailInterval;
		pos.z += std::cosf(nextFanAngle) * tailInterval;

		// その足跡の位置に尻尾を配置
		tail->SetPos(pos);

		// 尻尾を更新
		tail->Update();

		nextFanAngle += fanAngle;
	}

	SaveTailGroundPos();

	if (sweepingT >= GetChargTime(kMaxSweepingAttackTime)) {
		soundEvents_.push_back(SoundEvent::kAttackEnd);
		sweepingT = 0.0f;
		behaviorRequest_ = BehaviorLottery();
	}
}

bool Boss::IsCanSweeping() {
	if (bossTails_.size() < kSweepingMustTail) {
		return false;
	}

	playerPos = player_->GetWorldTransform().translation_;

	float dx = worldTransform_.translation_.x - playerPos.x;
	float dz = worldTransform_.translation_.z - playerPos.z;

	float distance = std::sqrtf(dx * dx + dz * dz);

	float attackTailRange = static_cast<float>(bossTails_.size()) * tailInterval + kTailRadius;

	if (distance > attackTailRange) {
		return false;
	}


	return true;
}

void Boss::TailSlapInitialize() {
	tailSlap = RaiseTail;
	tailSlapT = 0.0f;
	soundEvents_.push_back(SoundEvent::kTailSlapCharge);
}

void Boss::TailSlapUpdate() {
	tailSlapT += 1.0f / 60.0f;

	
	float meanderingAngle = std::sin(tailSlapT * 2.0f * float(kPi) / kMeanderingTime) * kMeanderingAngle;

	// プレイヤーに向けて蛇行
	MeanderingFaceTowardPlayer(meanderingAngle);


	// 顔の向きを徐々にプレイヤーに向ける
	//FaceTowardPlayer();

	// その方向に移動
	worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * GetWalkSpeed();
	worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * GetWalkSpeed();

	// 尻尾
	TailsTrackingUpdate();

	switch (tailSlap) {
	case RaiseTail:
		RaiseTailUpdate();
		break;
	case LowerTail:
		LowerTailUpdate();
		break;
	}
}

void Boss::RaiseTailUpdate() {
	float t = std::clamp(tailSlapT / GetChargTime(kMaxTailSlapChargeTime), 0.0f, 1.0f);


	Vector3 ordPrevPos = worldTransform_.translation_;
	Vector3 pos = worldTransform_.translation_;

	// 尻尾の向き
	float yaw = worldTransform_.rotation_.y - 3.14f;

	float angle = 0.0f;
	int index = 0;

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		Vector3 ordPos = tail->GetPos();

		if (index < 4) {
			index++;
			pos = ordPos;
			ordPrevPos = ordPos;
			continue;
		}

		// 元の尻尾同士の方向
		float dx = ordPos.x - ordPrevPos.x;
		float dz = ordPos.z - ordPrevPos.z;

		if (dx * dx + dz * dz > 0.001f) {
			yaw = std::atan2(dx, dz);
		}

		angle += kTailSlapAddAngle;
		angle = (std::min)(angle, kTailSlapMaxAngle);

		float currentAngle = angle * t;

		float horizontal = std::cosf(currentAngle) * tailInterval;
		float vertical = std::sinf(currentAngle) * tailInterval;

		pos.x += std::sinf(yaw) * horizontal;
		pos.y += vertical;
		pos.z += std::cosf(yaw) * horizontal;

		// その足跡の位置に尻尾を配置
		tail->SetPos(pos);

		// 尻尾を更新
		tail->Update();

		ordPrevPos = ordPos;
	}

	if (tailSlapT > GetChargTime(kMaxTailSlapChargeTime)) {
		tailSlapT = 0;
		tailSlap = LowerTail;
		soundEvents_.push_back(SoundEvent::kTailSlapSwing);
	}
}

void Boss::LowerTailUpdate() {
	Vector3 ordPrevPos = worldTransform_.translation_;
	Vector3 pos = worldTransform_.translation_;

	// 尻尾の向き
	float yaw = worldTransform_.rotation_.y - 3.14f;

	float angle = 0.0f;
	int index = 0;

	int lowerTailCount = static_cast<int>(bossTails_.size()) - 4;

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		Vector3 ordPos = tail->GetPos();

		if (index < 4) {
			index++;
			pos = ordPos;
			ordPrevPos = ordPos;
			continue;
		}

		// 元の尻尾同士の方向
		float dx = ordPos.x - ordPrevPos.x;
		float dz = ordPos.z - ordPrevPos.z;

		if (dx * dx + dz * dz > 0.001f) {
			yaw = std::atan2(dx, dz);
		}

		//どの尻尾か
		float ratio = static_cast<float>(index - 4) / +static_cast<float>((std::max)(1, lowerTailCount - 1));
		float delay = ratio * kTailSlapDelay;

		float t = std::clamp((tailSlapT - delay) / (kMaxTailSlapAttackTime - kTailSlapDelay), 0.0f, 1.0f);
		t = 1.0f - t * t;


		angle += kTailSlapAddAngle;
		angle = (std::min)(angle, kTailSlapMaxAngle);
		float currentAngle = angle * t;

		float horizontal = std::cosf(currentAngle) * tailInterval;
		float vertical = std::sinf(currentAngle) * tailInterval;

		pos.x += std::sinf(yaw) * horizontal;
		pos.y += vertical;
		pos.z += std::cosf(yaw) * horizontal;

		// その足跡の位置に尻尾を配置
		tail->SetPos(pos);

		// 尻尾を更新
		tail->Update();

		ordPrevPos = ordPos;
		index++;
	}

	if (tailSlapT >= kMaxTailSlapAttackTime) {
		// 振り下ろしの開始と、地面へ叩きつけた瞬間は別の音にできる。
		soundEvents_.push_back(SoundEvent::kTailSlapImpact);
		SpawnIcicles();
		soundEvents_.push_back(SoundEvent::kAttackEnd);
		tailSlapT = 0;
		tailSlap = RaiseTail;
		behaviorRequest_ = BehaviorLottery();
	}
}

bool Boss::IsCanTailSlap() { 

	if (bossTails_.size() < kTailSlapMustTail) {
		return false;
	}

	playerPos = player_->GetWorldTransform().translation_;

	float dx = worldTransform_.translation_.x - playerPos.x;
	float dz = worldTransform_.translation_.z - playerPos.z;

	float distance = std::sqrtf(dx * dx + dz * dz);

	float range = kIciclesRange * tailInterval + kTailRadius;

	if (distance > range) {
		return false;
	}

	return true;
}

void Boss::TrainRushInitialize() { 
	trainRush = TrainRushAttack::Charge;
	trainRushT = 0.0f;
	trainRushIndex = 0;
	rushStartAngle = worldTransform_.rotation_.y;
	// 連続突進も通常の突進と同じ構え音・予告光を使う。
	soundEvents_.push_back(SoundEvent::kRushCharge);
}

void Boss::TrainRushUpdate() { 
	trainRushT += 1.0f / 60.0f; 

	switch (trainRush) {
	case Charge:

		RushFaceTowardPlayer();
		ApplyVisual();
		if (trainRushT >= kMaxTrainRushChargeTime) {
			trainRush = TrainRushAttack::Outside;
			trainRushT = 0.0f;
			soundEvents_.push_back(SoundEvent::kTrainRushStart);
		}

		break;
	case Outside:

		// その方向に移動
		worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * kTrainRushSpeed;
		worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * kTrainRushSpeed;

		TailsTrackingUpdate();

		if (IsTrainRushOutside()) {
			trainRush = TrainRushAttack::UnControlRush;
			trainRushT = 0.0f;
			// 前の突進を止めてから、横切り開始の音・光・振動を通知する。
			soundEvents_.push_back(SoundEvent::kAttackEnd);
			SetTrainRushStart(10.0f + ( - 15.0f *trainRushIndex), true);
			soundEvents_.push_back(SoundEvent::kTrainRushStart);
			
		}

		break;
	case UnControlRush: {

		// その方向に蛇行移動
		Vector3 oldPos = worldTransform_.translation_;

		if (trainRushIndex % 2 == 0) {
			worldTransform_.translation_.x += kTrainRushSpeed;

		} else {
			worldTransform_.translation_.x -= kTrainRushSpeed;
		}

		worldTransform_.translation_.z = trainRushBaseZ + std::sin(trainRushT * 2.0f * float(kPi) / kTrainRushMeanderingTime) *kTrainRushAmplitude;
		float dx = worldTransform_.translation_.x - oldPos.x;
		float dz = worldTransform_.translation_.z - oldPos.z;
		worldTransform_.rotation_.y = std::atan2(dx, dz);

		TailsTrackingUpdate();

		if (IsTrainRushOutside()) {
			trainRushIndex++;
			trainRushT = 0.0f;
			// 最後の横切りでも、帰還中に突進音・予告光を残さない。
			soundEvents_.push_back(SoundEvent::kAttackEnd);

			if (trainRushIndex >= 3) {
				trainRush = TrainRushAttack::ReturnCenter;
				trainRushIndex = 0;
				SetTrainRushStart(0.0f, false);
			} else {

				int isRight;
				if (trainRushIndex % 2 == 0) {
					isRight = true;
				} else {
					isRight = false;
				}

				SetTrainRushStart(20.0f + (-20.0f * trainRushIndex), isRight);
				soundEvents_.push_back(SoundEvent::kTrainRushStart);
			}
		}


		break;
	}

	case ReturnCenter:

		worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * kTrainRushSpeed;
		worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * kTrainRushSpeed;

		TailsTrackingUpdate();
		if (trainRushT >= kMaxTrainRushChargeTime) {
			trainRush = TrainRushAttack::Charge;
			trainRushT = 0.0f;
			behaviorRequest_ = BehaviorLottery();
		}

		break;
	}


}

void Boss::DamageInitialize() { 
	damageT = 0.0f; 
	// 被ダメージで攻撃が中断されたときも、Scene側の音と光を終了する。
	soundEvents_.push_back(SoundEvent::kAttackEnd);
}

void Boss::DamageUpdate() { 
	damageT += 1.0f / 60.0f; 

	//プレイヤーの方向を向き尻尾をまっすぐに
	FaceTowardPlayer();
	StraightTailsUpdate();

	if (damageT >= kMaxDamageTime) {
		behaviorRequest_ = BehaviorLottery();
	}
}

void Boss::SpawnIcicles() {
	if (!iciclesModel_) {
		return;
	}

	playerPos = player_->GetVector3();


	int count = static_cast<int>(bossTails_.size()) / 3;
	count = std::clamp(count, 1, 10);
	soundEvents_.push_back(SoundEvent::kIcicleSpawn);


	for (int i = 0; i < count; i++) {
		Vector3 pos = playerPos;

		pos.x += (static_cast<float>(rand() % 601) - 300.0f) / 100.0f;
		pos.z += (static_cast<float>(rand() % 601) - 300.0f) / 100.0f;

		pos.y = kIciclesSpawnHeight;

		icicles_.push_back(std::make_unique<IIcicles>());
		icicles_.back()->Initialize(iciclesModel_, camera_, pos);
	}
}

void Boss::IciclesUpdate(float deltaTime) {
	for (std::unique_ptr<IIcicles>& icicles : icicles_) {
		const bool wasGrounded = icicles->IsGrounded();
		icicles->Update(deltaTime);
		if (!wasGrounded && icicles->IsGrounded()) {
			// 残留・消滅時ではなく、各つららが初めて地面に着いた瞬間だけ通知する。
			soundEvents_.push_back(SoundEvent::kIcicleImpact);
		}
	}

	std::erase_if(icicles_, [](const std::unique_ptr<IIcicles>& icicle) { return icicle->IsDead(); });
}

bool Boss::AddTail() {
	if (bossTails_.size() >= kMaxTail) {
		return false;
	}

	//auto it = footprints_.begin();

	//int index = (static_cast<int>(bossTails_.size()) + 1) * kTailInterval;

	//std::advance(it, index);

	//bossTails_.push_back(std::make_unique<BossTail>());
	//bossTails_.back()->Initialize(tailModel_, camera_, it->pos);
	//return true;

	// 基本は頭の後ろ方向
	float angle = worldTransform_.rotation_.y - kPi;

	Vector3 pos = worldTransform_.translation_;

	if (!bossTails_.empty()) {
		//pos = bossTails_.back()->GetPos();
		pos = tailsGroundPos_.back();
		Vector3 prevPos = worldTransform_.translation_;

		if (bossTails_.size() >= 2) {
			//prevPos = bossTails_[bossTails_.size() - 2]->GetPos();
			prevPos = tailsGroundPos_[tailsGroundPos_.size() - 2];
		}

		float dx = pos.x - prevPos.x;
		float dz = pos.z - prevPos.z;

		if (dx * dx + dz * dz > 0.000001f) {
			angle = std::atan2(dx, dz);
		}
	}

	pos.x += std::sinf(angle) * tailInterval;
	pos.z += std::cosf(angle) * tailInterval;

	bossTails_.push_back(std::make_unique<BossTail>());
	bossTails_.back()->Initialize(tailModel_, camera_, pos);

	tailsGroundPos_.push_back(pos);

	return true;
}

bool Boss::TryEatSnow() {
	return !IsDead() && AddTail();
}

void Boss::SaveTailGroundPos() {
	tailsGroundPos_.clear();

	for (auto& tail : bossTails_) {
		tailsGroundPos_.push_back(tail->GetPos());
	}
}

void Boss::TailsTrackingUpdate() {

	// 一つ前の座標
	Vector3 prevPos = worldTransform_.translation_;

	// 頭の後ろ方向
	float angle = worldTransform_.rotation_.y - kPi;

	std::size_t index = 0;

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		Vector3 ordPos = tailsGroundPos_[index];

		// 一つ前から自分への方向
		float dx = ordPos.x - prevPos.x;
		float dz = ordPos.z - prevPos.z;

		// 角度を求める
		if (dx * dx + dz * dz > 0.000001f) {
			angle = std::atan2(dx, dz);
		}

		// 一定の距離になるように配置
		Vector3 pos = prevPos;

		pos.x += std::sinf(angle) * tailInterval;
		pos.z += std::cosf(angle) * tailInterval;

		tailsGroundPos_[index] = pos;

		tail->SetPos(pos);
		tail->Update();

		// 次の尻尾の基準座標
		prevPos = pos;
		index++;
	}
}

void Boss::StraightTailsUpdate() {
	// 一つ前の座標
	Vector3 prevPos = worldTransform_.translation_;
	Vector3 oldPrevPos = worldTransform_.translation_;

	// 頭の後ろ方向
	float headAngle = worldTransform_.rotation_.y - kPi;

	std::size_t index = 0;

	for (std::unique_ptr<BossTail>& tail : bossTails_) {

		Vector3 ordPos = tailsGroundPos_[index];

		// 一つ前から自分への方向
		float dx = ordPos.x - oldPrevPos.x;
		float dz = ordPos.z - oldPrevPos.z;

		float angle = headAngle;

		// 角度を求める
		if (dx * dx + dz * dz > 0.000001f) {
			angle = std::atan2(dx, dz);
		}

		float angleDiff = headAngle - angle;
		angleDiff = std::atan2(angleDiff, angleDiff);


		angle += std::clamp(angleDiff, -kMaxDamageTurnAngle, kMaxDamageTurnAngle);

		// 一定の距離になるように配置
		Vector3 pos = prevPos;

		pos.x += std::sinf(angle) * tailInterval;
		pos.z += std::cosf(angle) * tailInterval;

		tailsGroundPos_[index] = pos;

		tail->SetPos(pos);
		tail->Update();

		// 次の尻尾の基準座標
		oldPrevPos = prevPos;
		prevPos = pos;
		index++;
	}

}

void Boss::AlignTailsBehindHead() { 
	Vector3 pos = worldTransform_.translation_;

	float angle = worldTransform_.rotation_.y - kPi;
	std::size_t index = 0;

	for (auto& tail : bossTails_) {
		pos.x += std::sinf(angle) * tailInterval;
		pos.z += std::cosf(angle) * tailInterval;
	
		tailsGroundPos_[index] = pos;

		tail->SetPos(pos);
		tail->Update();

		index++;

	}

}

bool Boss::IsTrainRushOutside() const { 

	Vector3 headPos = worldTransform_.translation_;

	float minX = headPos.x;
	float maxX = headPos.x;
	float minZ = headPos.z;
	float maxZ = headPos.z;

	for (const auto& tail : bossTails_) {

		Vector3 pos = tail->GetPos();

		minX = (std::min)(minX, pos.x);
		maxX = (std::max)(maxX, pos.x);
		minZ = (std::min)(minZ, pos.z);
		maxZ = (std::max)(maxZ, pos.z);
	}

	// モデルの半径も考慮した余裕
	float margin = 5.0f;

	if (trainRush == TrainRushAttack::UnControlRush) {
	
		if (trainRushIndex % 2 == 0) {
			return minX > kTrainRushOutSideX + margin;
		} else {
			return maxX < -kTrainRushOutSideX - margin;
		}
	
	}

	return minX > kTrainRushOutSideX + margin || maxX < -kTrainRushOutSideX - margin || minZ > kTrainRushOutSideZ + margin || maxZ < -kTrainRushOutSideZ - margin;

}

void Boss::CheckSelfCollision() {
	if (selfCollisionAgeSeconds_ < kInitialSelfCollisionDelaySeconds ||
		selfHitCooldownRemaining_ > 0.0f) {
		return;
	}

	if (behavior_ == Behavior::kDamageReaction) {
		return;
	
	}

	const Vector3 headPosition = worldTransform_.translation_;
	const float headRadius = worldTransform_.scale_.x;

	for (std::size_t index = kIgnoredFrontSegments; index < bossTails_.size(); ++index) {
		const Vector3 offset = headPosition - bossTails_[index]->GetPos();
		const float radiusSum = headRadius + kTailRadius;
		const float distanceSquared = LengthSquared(offset);

		if (distanceSquared > radiusSum * radiusSum) {
			continue;
		}

		// 接触面へ向かう速度を使い、かすめた接触や離れている接触では傷つかない。
		const float impactSpeed = distanceSquared > 0.000001f

			                          ? (std::max)(0.0f, -Dot(velocity_, offset / std::sqrt(distanceSquared)))
			                          : Length(velocity_);

		if (impactSpeed < kMinSelfImpactSpeed) {
			continue;
		}
		if (player_ == nullptr) {
		}
		else {
			const int damage = (std::max)(1, static_cast<int>(std::ceil(impactSpeed * kDamagePerImpactSpeed)));
			hp_ = (std::max)(0, hp_ - damage);
		}


		// 当たった雪玉を含め、それより後ろの胴体を消す。消える位置は演出用に残す。
		for (std::size_t removed = index; removed < bossTails_.size(); ++removed) {
			removedTailPositions_.push_back(bossTails_[removed]->GetPos());
		}

		bossTails_.erase(bossTails_.begin() + static_cast<std::ptrdiff_t>(index), bossTails_.end());
		tailsGroundPos_.resize(bossTails_.size());

		selfHitCooldownRemaining_ = kSelfHitCooldownSeconds;

		isDamaged = true;
		return;
	}
}

void Boss::RequestDamageFlash() {
	damageFlashRemaining_ = kDamageFlashSeconds;
	ApplyVisual();
}

void Boss::RequestPulse(float amount, float seconds) {
	if (amount <= 0.0f || seconds <= 0.0f) {
		return;
	}
	pulseAmount_ = amount;
	pulseDuration_ = seconds;
	pulseRemaining_ = seconds;
	ApplyVisual();
}

void Boss::DrainRemovedTailPositions(std::vector<Vector3>& positions) {
	positions.insert(positions.end(), removedTailPositions_.begin(), removedTailPositions_.end());
	removedTailPositions_.clear();
}

void Boss::ApplyVisual() {
	const Vector4 color = damageFlashRemaining_ > 0.0f ? kFlashColor : Vector4{1.0f, 1.0f, 1.0f, 1.0f};
	color_.SetColor(color);
	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		tail->SetColor(color);
	}

	// 膨らみは見た目の行列だけに掛ける。scale_ は当たり判定の半径なので変えない。
	float pulse = 1.0f;
	if (pulseRemaining_ > 0.0f && pulseDuration_ > 0.0f) {
		const float ratio = pulseRemaining_ / pulseDuration_;
		pulse += pulseAmount_ * ratio * ratio;
	}
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_ * pulse, worldTransform_.rotation_,
	                                             worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void Boss::SetTrainRushStart(float z, bool fromLeft) { 

	if (fromLeft) {
		worldTransform_.translation_.x = -kTrainRushOutSideX - 2.0f;
		worldTransform_.rotation_.y = kPi / 2.0f;
	} else {
		worldTransform_.translation_.x = kTrainRushOutSideX + 2.0f;
		worldTransform_.rotation_.y = - kPi / 2.0f;
	}

	worldTransform_.translation_.z = z;
	trainRushBaseZ = z; 
	AlignTailsBehindHead();
}

float Boss::GetWalkSpeed() {
	float re;
	re = kMaxWalkSpeed;

	if (IsBerserk()) {
		re *= 1.5f;
	}

	return re;
}

float Boss::GetRushSpeed() {
	float re;
	re = kMaxRushSpeed;

	if (IsBerserk()) {
		re *= 1.3f;
	}

	return re;
}

int Boss::IsBerserk() {
	int re = false;

	if (hp_ <= kMaxHp / 2) {
		re = true;
	}


	return re;
}

float Boss::GetChargTime(float baseTime) {
	return baseTime * chargTimeRate_;
}

const Vector3 Boss::GetMouthPos() {
	Vector3 re = worldTransform_.translation_;
	float angle = worldTransform_.rotation_.y;

	re.x += std::sinf(angle) * kMouthRange;
	re.z += std::cosf(angle) * kMouthRange;


	return re;
}
