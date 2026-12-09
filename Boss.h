#pragma once
#include <KamataEngine.h>
#include <algorithm>
#include <algorithm>
#include <cstddef>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <list>
#include <memory>
#include <vector>
#include "Ease.h"
#include "GameMath.h"
#include "IIcicles.h"
#include <cmath>
#include "BossTail.h"
#include "TitleScene.h"
#include "AttackWarning.h"

class Player;
class Snow;

using namespace KamataEngine;


enum class Behavior {
	kTrackingWalk,
	kDeath,
	kDamageReaction,
	kRush,
	kSweeping,
	kTailSlap,
	kTrainRush,
	k,
	kUnknown,
};

enum RushAttack {
	FaceTowardCharge,
	NotTowardCharge,
	Rush,
};

enum SweepingAttack {
	FaceTowardFanCharge,
	Attack,
};

enum TailSlap {
	RaiseTail,
	LowerTail,
};

enum TrainRushAttack {
	Charge,
	Outside,
	UnControlRush,
	ReturnCenter,
};


class Boss {
public:
	enum class MovementMode { kCombat, kFollowOnly };

	// 音声の読み込み・再生はSceneに任せ、Bossは動作が起きた瞬間だけを通知する。
	enum class SoundEvent {
		kRushCharge, kRushStart, kSweepCharge, kSweepStart,
		kTailSlapCharge, kTailSlapSwing, kTailSlapImpact,
		kIcicleSpawn, kIcicleImpact, kAttackEnd, kTrainRushStart
	};

	// 出現時の姿勢・胴体の配置。未指定なら本編と同じ初期状態になる。
	struct SpawnSettings {
		Vector3 position = {0.0f, 0.5f, 0.0f};
		float yaw = 0.0f;
		int tailCount = 15;
		// 頭から過去へたどる折れ線。足跡の間隔は通常歩行と同じにする。
		std::vector<Vector3> bodyPath;
		MovementMode movementMode = MovementMode::kCombat;
	};

	Boss();
	~Boss();

	void Initialize(Model* model, Model* tailModel, Model* IciclesModel, const Camera* camera, Player* player);
	void Initialize(Model* model, Model* tailModel, Model* IciclesModel, const Camera* camera, Player* player, const SpawnSettings& settings);
	void Update(float deltaTime);
	void Draw();
	// 撃破演出用。頭と壊れた節を描かず、まだ壊れていない胴体だけ残す。
	void DrawDefeat(std::size_t destroyedTailCount);
	void DrainSoundEvents(std::vector<SoundEvent>& events);

	//ビヘイビア
	void BehaviorRequest();
	void BehaviorUpdate();
	Behavior BehaviorLottery();
	void PreBehaviorGatya(Behavior behavior);

	//追従
	void FaceTowardPlayer();
	void MeanderingFaceTowardPlayer(float meanderingAngle);
	void NotFaceTowardPlayer();
	void TrackingWalkInitialize();
	void TrackingWalkUpdate();

	//突進
	void RushInitialize();
	void RushUpdate();
	void RushFaceTowardPlayer();

	//薙ぎ払い
	void SweepingInitialize();
	void SweepingUpdate();
	void TailsFanUpdate();
	void SweepingAttackUpdate();
	bool IsCanSweeping();
	
	//尻尾叩きつけ、つらら落とし
	void TailSlapInitialize();
	void TailSlapUpdate(); 
	void RaiseTailUpdate(); 
	void LowerTailUpdate(); 
	bool IsCanTailSlap();

	//電車突撃
	void TrainRushInitialize();
	void TrainRushUpdate(); 

	//ダメージ
	void DamageInitialize();
	void DamageUpdate();

	//つらら
	void SpawnIcicles();
	void IciclesUpdate(float deltaTime);

	std::size_t GetIciclesCount() const { return icicles_.size(); };
	Vector3 GetIciclesPos(std::size_t index) const { return icicles_[index]->GetPos(); };
	Vector3 GetIciclesHalfSize(std::size_t index) const { return icicles_[index]->GetHalfSize(); };

	//尻尾
	bool AddTail();
	bool TryEatSnow();
	void SaveTailGroundPos();
	bool IsDead() const { return hp_ <= 0; }
	int GetHp() const { return hp_; }
	int GetMaxHp() const { return kMaxHp; }
	bool InsertTail(std::size_t index);
	void TailsTrackingUpdate();
	void StraightTailsUpdate();
	void AlignTailsBehindHead();
	bool IsTrainRushOutside() const;


	bool ApplyDamage(int damage) {
		if (damage <= 0 || IsDead()) {
			return false;
		}

		return true;
	}


	//セッター
	const WorldTransform& GetWorldTransform() { return worldTransform_; };
	const Vector3 GetMouthPos();

	std::size_t GetTailCount() const { return bossTails_.size(); }
	Vector3 GetTailPos(std::size_t index) const { return bossTails_[index]->GetPos(); }
	float GetMouthRadius() const { return kMouthRadius; }
	float GetTailRadius() const { return kTailRadius; }
	// Playerとの接触・押し出しに使う頭の半径。モデルの見た目（約0.75）に合わせる。
	float GetHeadBodyRadius() const { return kHeadBodyRadius; }

	//演出
	// 頭と尻尾を一瞬白く光らせる。ヒットストップ中も光って見えるよう、すぐ反映する。
	void RequestDamageFlash();
	// 頭の見た目を一瞬膨らませる。判定の大きさは変えない。
	void RequestPulse(float amount, float seconds);
	// 自分に当たって切れた尻尾の位置を、切れた順（当たった節が先頭）で移して消す。
	void DrainRemovedTailPositions(std::vector<Vector3>& positions);

private:
	//void InitializeFootprints(const std::vector<Vector3>& bodyPath);
	void InitializeTails(const SpawnSettings& settings);
	void UpdateFollowing();
	void UpdateMeanderingFollowing();
	void CheckSelfCollision();
	// フラッシュと膨らみを色と行列へ反映する。
	void ApplyVisual();
	void SetTrainRushStart(float z, bool fromLeft);

	//バーサーカーモード
	float GetWalkSpeed();
	float GetRushSpeed();

	int IsBerserk();
	float GetChargTime(float baseTime);

	//状態
	Behavior behavior_;
	Behavior behaviorRequest_;
	Behavior preBehavior_;
	MovementMode movementMode_ = MovementMode::kCombat;
	TitleScene* titleScene_ = nullptr;
	Vector3 playerPos;
	std::vector<Behavior> candidates;

	//基本変数設定
	const Camera* camera_ = nullptr;
	WorldTransform worldTransform_{};
	ObjectColor color_{};
	Model* model_ = nullptr;

	Player* player_;

	//ステータス
	int hp_ = 5;
	Vector3 velocity_{};
	float selfCollisionAgeSeconds_ = 0.0f;
	float selfHitCooldownRemaining_ = 0.0f;
	float chargTimeRate_ = 1.0f;

	//演出
	float damageFlashRemaining_ = 0.0f;
	float pulseRemaining_ = 0.0f;
	float pulseDuration_ = 0.0f;
	float pulseAmount_ = 0.0f;
	std::vector<Vector3> removedTailPositions_;
	std::vector<SoundEvent> soundEvents_;
	static constexpr float kDamageFlashSeconds = 0.15f;
	// シェーダーは色を乗算するので、1より大きい値で白く飛ばす。
	static constexpr Vector4 kFlashColor = {3.0f, 3.0f, 3.0f, 1.0f};

	static constexpr int kMaxHp =8;
	static constexpr float kMinSelfImpactSpeed = 1.0f;
	static constexpr float kDamagePerImpactSpeed = 0.5f;
	static constexpr float kSelfHitCooldownSeconds = 0.6f;
	static constexpr float kInitialSelfCollisionDelaySeconds = 1.5f;
	static constexpr std::size_t kIgnoredFrontSegments = 2;

	// 追跡・突進の値
	static constexpr float kMaxWalkSpeed = 0.03f;
	static constexpr float kMaxRushSpeed = 0.1f;
	static constexpr float kMaxWalkTurnAngle = 0.05f;
	static constexpr float kMeanderingAngle = float(kPi) / 3.0f;
	static constexpr float kMeanderingTime = 2.50f;
	static constexpr float kMaxFaceTowardChargeTime = 2.0f;
	static constexpr float kMaxRushChargeTime = 1.0f;
	static constexpr float kMaxTrackingWalkTime = 10.0f;
	static constexpr float kMaxRushTime = 3.0f;
	float rushStartAngle = 0.0f;
	static constexpr float kMaxRushAimAngle = float(kPi) / 2.0f;


	RushAttack rushAttack;
	float trackingWalkT = 0.0f;
	float rushT = 0.0f;

	//薙ぎ払い
	SweepingAttack sweepingAttack;
	float sweepingT = 0.0f;
	float kTailsFanAngle = -3.14f / 16.0f;
	static constexpr float kMaxSweepingChargeTime = 2.0f;
	static constexpr float kMaxSweepingAttackTime = 2.0f;
	float sweepingStartAngle = 0.0f;
	static constexpr float kSweepingMustTail = 6.0f;

	// 尻尾叩きつけ、つらら落とし
	TailSlap tailSlap = TailSlap::RaiseTail;
	float tailSlapT = 0.0f;
	static inline const float kMaxTailSlapChargeTime = 2.0f;
	static inline const float kMaxTailSlapAttackTime = 0.5f / 2.0f;
	static inline const float kTailSlapAddAngle = 3.14f / 15.0f;
	static inline const float kTailSlapMaxAngle = 3.14f / 3.0f;
	static inline const float kTailSlapDelay = kMaxTailSlapAttackTime * 0.7f;	
	static constexpr float kTailSlapMustTail = 8.0f;

	//暴走突撃
	TrainRushAttack trainRush = TrainRushAttack::Charge;
	float trainRushT = 0.0f;
	static inline const float kMaxTrainRushChargeTime = 2.0f;
	static inline const float kTrainRushSpeed = 0.2f;
	static inline const float kTrainRushOutSideX = 25.0f;
	static inline const float kTrainRushOutSideZ = 20.0f;
	int trainRushIndex = 0;
	float trainRushBaseZ = 0.0f;
	static constexpr float kTrainRushAmplitude = 4.0f;
	static constexpr float kTrainRushMeanderingTime = 1.5f;



	//ダメージ
	static inline const float kMaxDamageTime = 1.0f;
	float damageT = 0.0f;
	static constexpr float kMaxDamageTurnAngle = 0.2f;
	bool isDamaged = false;

	//つらら
	std::vector<std::unique_ptr<IIcicles>> icicles_;
	Model* iciclesModel_ = nullptr;
	static inline const int kIciclesMaxCount = 8;	
	static inline const float kIciclesSpawnRadius = 3.0f;
	static inline const float kIciclesSpawnHeight = 30.0f;
	static constexpr float kIciclesRange = 15.0f;

	//尻尾
	Model* tailModel_ = nullptr;
	std::vector<std::unique_ptr<BossTail>> bossTails_;
	std::vector<Vector3> tailsGroundPos_;
	BossTail* bossTail_;
	static constexpr int kDefaultMaxTail = 15;
	static constexpr int kMaxTail = 30;
	static constexpr float kTailRadius = 0.5f;
	static constexpr float kHeadBodyRadius = 0.75f;
	static constexpr float tailInterval = kTailRadius * 2.0f;

	//口
	BossTail mouth;
	static constexpr float kMouthRange = 1.0f;
	static constexpr float kMouthRadius = 0.5f;

	//攻撃範囲
	Model* warningModel_ = nullptr;
	AttackWarning attackWarning;

};
