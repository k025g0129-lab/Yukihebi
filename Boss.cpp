#include "Boss.h"
#include "Player.h"

Boss::Boss() = default;

Boss::~Boss() = default;

void Boss::Initialize(Model* model, Model* tailModel, const Camera* camera, Player* player) {
	Initialize(model, tailModel, camera, player, SpawnSettings{});
}

void Boss::Initialize(Model* model, Model* tailModel, const Camera* camera, Player* player,
                      const SpawnSettings& settings) {
	behavior_ = Behavior::kTrackingWalk;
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
	titleScene_ = new TitleScene;
	camera_ = camera;
	model_ = model;
	worldTransform_.Initialize();
	worldTransform_.scale_ = {0.5f, 0.5f, 0.5f};
	worldTransform_.translation_ = settings.position;
	worldTransform_.rotation_ = {0.0f, settings.yaw, 0.0f};
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_,
	                                             worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	color_.Initialize();
	// 通常時は元の見た目のまま。被ダメージ時だけ ApplyVisual で白くする。
	color_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	player_ = player;

	// 足跡
	InitializeFootprints(settings.bodyPath);

	// 尻尾
	tailModel_ = tailModel;

	bossTails_.clear();
	for (int i = 0; i < std::clamp(settings.tailCount, 0, kMaxTail); ++i) {
		AddTail();
	}

	mouth.Initialize(tailModel_, camera_, GetMouthPos());
	mouth.SetColor(Vector4{1.0f, 0.0f, 0.0f, 1.0f});
}

void Boss::InitializeFootprints(const std::vector<Vector3>& bodyPath) {
	footprints_.clear();
	Vector3 position = worldTransform_.translation_;
	std::size_t waypoint = 0;
	for (int index = 0; index < kMaxFootprint; ++index) {
		float remainingDistance = index > 0 ? kMaxWalkSpeed : 0.0f;
		while (remainingDistance > 0.0f && waypoint < bodyPath.size()) {
			const Vector3 offset = bodyPath[waypoint] - position;
			const float distance = Length(offset);
			if (distance <= remainingDistance) {
				position = bodyPath[waypoint++];
				remainingDistance -= distance;
			}
			else {
				position += offset * (remainingDistance / distance);
				remainingDistance = 0.0f;
			}
		}
		// 空の経路、または経路の終端では、その位置を残りの足跡にも使う。
		footprints_.push_back({position, worldTransform_.rotation_});
	}
}

void Boss::Update(float deltaTime) {
	if (deltaTime <= 0.0f || IsDead()) {
		return;
	}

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
}

void Boss::BehaviorRequest() {
	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;

		switch (behavior_) {
		case Behavior::kTrackingWalk:
			TrackingWalkInitialize();
			break;
		case Behavior::kDeath:
			break;
		case Behavior::kDamageReaction:
			break;
		case Behavior::kRush:
			RushInitialize();
			break;
		case Behavior::kSweeping:
			SweepingInitialize();
			break;

		default:
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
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
		break;
	case Behavior::kRush:
		RushUpdate();
		break;
	case Behavior::kSweeping:
		SweepingUpdate();
		break;

	default:
		break;
	}
}

Behavior Boss::BehaviorLottery() {
	std::vector<Behavior> candidates;

	//突進
	candidates.push_back(Behavior::kTrackingWalk);

	//突撃
	candidates.push_back(Behavior::kRush);

	//薙ぎ払い
	if (IsCanSweeping()) {
		candidates.push_back(Behavior::kSweeping);
	}


	return candidates[std::rand() % candidates.size()];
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
	turnAngle = std::clamp(turnAngle, -kMaxTurnAngle, kMaxTurnAngle);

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
	turnAngle = std::clamp(turnAngle, -kMaxTurnAngle / 2.0f, kMaxTurnAngle / 2.0f);

	worldTransform_.rotation_.y += turnAngle;
}

void Boss::TrackingWalkInitialize() {
	trackingWalkT = 0.0f;
}

void Boss::TrackingWalkUpdate() {
	trackingWalkT += 1.0f / 60.0f;
	UpdateFollowing();
	if (trackingWalkT >= kMaxTrackingWalkTime) {
		behaviorRequest_ = BehaviorLottery();
	}
}

void Boss::UpdateFollowing() {
	//顔の向きを徐々にプレイヤーに向ける
	FaceTowardPlayer();

	//その方向に移動
	worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * kMaxWalkSpeed;
	worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * kMaxWalkSpeed;

	//尻尾
	TailsTrackingUpdate();
}

void Boss::RushInitialize() {
	rushT = 0;
	rushAttack = FaceTowardCharge;
}

void Boss::RushUpdate() {
	//突撃内容を変える,以下は旧

	rushT += 1.0f / 60.0f;

	switch (rushAttack) {
	case FaceTowardCharge:
		FaceTowardPlayer();

		if (rushT > kMaxFaceTowardChargeTime) {
			rushAttack = NotTowardCharge;
			rushT = 0.0f;
		}

		break;
	case NotTowardCharge:
		if (rushT > kMaxRushChargeTime) {
			rushAttack = Rush;
			rushT = 0.0f;
		}
		break;
	case Rush:
		// その方向に移動
		worldTransform_.translation_.x += std::sinf(worldTransform_.rotation_.y) * kMaxWalkSpeed;
		worldTransform_.translation_.z += std::cosf(worldTransform_.rotation_.y) * kMaxWalkSpeed;

		TailsTrackingUpdate();

		if (rushT > kMaxRushTime) {
			rushAttack = FaceTowardCharge;
			rushT = 0.0f;
			behaviorRequest_ = BehaviorLottery();
		}
		break;
	}
}

void Boss::SweepingInitialize() {
	sweepingAttack = FaceTowardFanCharge;
	sweepingT = 0.0f;
}

void Boss::SweepingUpdate() {
	sweepingT += 1.0f / 60.0f;

	switch (sweepingAttack) {
	case FaceTowardFanCharge:
		FaceTowardPlayer();
		TailsFanUpdate();

		if (sweepingT > kMaxSweepingChargeTime) {
			sweepingStartAngle = worldTransform_.rotation_.y;
			sweepingT = 0.0f;
			sweepingAttack = Attack;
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
}

void Boss::SweepingAttackUpdate() {
	//イージングT
	float t = std::clamp(sweepingT / kMaxSweepingAttackTime, 0.0f, 1.0f);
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


	if (t >= 1.0f) {
		behaviorRequest_ = BehaviorLottery();
	}
}

bool Boss::IsCanSweeping() {
	if (bossTails_.size() < kMaxSweepingMustTail) {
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

bool Boss::AddTail() {
	if (bossTails_.size() >= kMaxTail) {
		return false;
	}

	auto it = footprints_.begin();

	int index = (static_cast<int>(bossTails_.size()) + 1) * kTailInterval;

	std::advance(it, index);

	bossTails_.push_back(std::make_unique<BossTail>());
	bossTails_.back()->Initialize(tailModel_, camera_, it->pos);
	return true;
}

bool Boss::TryEatSnow() {
	return !IsDead() && AddTail();
}

void Boss::TailsTrackingUpdate() {
	// 尻尾
	Footprint footprint;
	footprint.pos = worldTransform_.translation_;
	footprint.rot = worldTransform_.rotation_;

	footprints_.push_front(footprint);

	if (footprints_.size() > kMaxFootprint) {
		footprints_.pop_back();
	}
	auto it = footprints_.begin();

	for (std::unique_ptr<BossTail>& tail : bossTails_) {
		// kTailIntervalフレーム分、過去の足跡へ移動
		std::advance(it, kTailInterval);

		// その足跡の位置に尻尾を配置
		tail->SetPos(it->pos);

		// 尻尾を更新
		tail->Update();
	}
}

void Boss::CheckSelfCollision() {
	if (selfCollisionAgeSeconds_ < kInitialSelfCollisionDelaySeconds ||
		selfHitCooldownRemaining_ > 0.0f) {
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
		selfHitCooldownRemaining_ = kSelfHitCooldownSeconds;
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

const Vector3 Boss::GetMouthPos() {
	Vector3 re = worldTransform_.translation_;
	float angle = worldTransform_.rotation_.y;

	re.x += std::sinf(angle) * kMouthRange;
	re.z += std::cosf(angle) * kMouthRange;


	return re;
}
