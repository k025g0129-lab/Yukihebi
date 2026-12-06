#pragma once

#include "KamataEngine.h"
#include "MapChipField.h"
#include "Snow.h"
#include <array>
#include <chrono>
#include <memory>
#include <vector>

class Player;
class CameraController;
class Boss;
class Effects;
class IIcicles;

// 操作・判定は既存クラスを使い、敵を追従専用に設定して練習の進行を管理する。
class TutorialScene {
public:
	TutorialScene();
	~TutorialScene();
	void Initialize();
	void Update();
	void Draw();
	// main の既存のシーン切り替え口を維持する。
	bool IsTutorial() const { return tutorial_; }

private:
	enum class Step { kMove, kCreate, kGrow, kRelease, kKick, kFeed, kLure, kSelfHit, kComplete };
	void InitializeLighting();
	void GenerateFloor();
	void InitializeGuide();
	void ResetPractice();
	void BeginBossPractice();
	void UpdatePractice(float deltaTime, bool checkStep = true);
	void UpdateBossPractice(float deltaTime);
	void CheckBossSnowCollisions();
	void ResolvePlayerBossContact();
	void ShowBossSelfHit(const std::vector<KamataEngine::Vector3>& cutPositions);
	void UpdateMarker();
	void UpdateStep(const KamataEngine::Vector3& previousPosition,
	                const std::vector<Snow::EffectEvent>& events);
	void CompleteStep();
	void AdvanceStep();
	void UpdateGuide();
	float GetStepProgress() const;

	static constexpr float kMoveDistance = 3.0f;
	static constexpr float kSuccessDisplaySeconds = 0.75f;
	static constexpr float kPhysicsStep = 1.0f / 120.0f;
	// Bossの移動・足跡は60Hzを前提にしているため、練習でも同じ間隔で更新する。
	static constexpr float kBossUpdateStep = 1.0f / 60.0f;
	static constexpr int kPracticeTailCount = 20;
	static constexpr float kMarkerRadius = 0.8f;
	static constexpr int kGuideCardCount = static_cast<int>(Step::kComplete) + 1;
	static constexpr float kGuideTextWidth = 1056.0f;
	static constexpr float kGuideTextHeight = 112.0f;
	static constexpr float kGuideFooterHeight = 24.0f;
	static constexpr float kGuideWidth = 1120.0f;
	static constexpr float kGuideHeight = 200.0f;
	static constexpr float kProgressWidth = kGuideWidth - 64.0f;

	// ライトとモデルは、それらを参照する Player より長く保持する。
	std::unique_ptr<KamataEngine::LightGroup> lightGroup_;
	std::unique_ptr<KamataEngine::Model> floorModel_;
	std::unique_ptr<KamataEngine::Model> playerModel_;
	std::unique_ptr<KamataEngine::Model> snowModel_;
	std::unique_ptr<KamataEngine::Model> bossModel_;
	std::unique_ptr<KamataEngine::Model> bossTailModel_;
	std::unique_ptr<KamataEngine::Model> iciclesModel_;
	KamataEngine::Camera camera_{};
	MapChipField mapChipField_;
	std::vector<std::unique_ptr<KamataEngine::WorldTransform>> floorBlocks_;
	std::unique_ptr<Player> player_;
	std::unique_ptr<Boss> boss_;
	std::unique_ptr<Effects> effects_;
	std::unique_ptr<CameraController> cameraController_;
	KamataEngine::WorldTransform marker_{};
	KamataEngine::ObjectColor markerColor_{};
	uint32_t whiteTexture_ = 0;
	uint32_t guideTextTexture_ = 0;
	uint32_t completeFooterTexture_ = 0;
	uint32_t xboxGuideTextTexture_ = 0;
	std::unique_ptr<KamataEngine::Sprite> guide_;
	std::unique_ptr<KamataEngine::Sprite> guideText_;
	std::unique_ptr<KamataEngine::Sprite> guideFooter_;
	std::unique_ptr<KamataEngine::Sprite> stepNumber_;
	// Space・押したまま・移動・Eキーは Resources/Image の既存画像を使う。
	std::array<std::unique_ptr<KamataEngine::Sprite>, 4> controlLabels_;
	std::array<std::unique_ptr<KamataEngine::Sprite>, 4> xboxControlLabels_;
	std::array<bool, 4> visibleControlLabels_{};
	std::unique_ptr<KamataEngine::Sprite> successLabel_;
	std::unique_ptr<KamataEngine::Sprite> progressBackground_;
	std::unique_ptr<KamataEngine::Sprite> progressBar_;
	std::unique_ptr<KamataEngine::Sprite> bossHpBackground_;
	std::unique_ptr<KamataEngine::Sprite> bossHpBar_;
	std::unique_ptr<KamataEngine::Sprite> bossHpPanel_;
	std::unique_ptr<KamataEngine::Sprite> bossHpLabel_;
	std::unique_ptr<KamataEngine::Sprite> bossHpNumber_;

	Step step_ = Step::kMove;
	float movedDistance_ = 0.0f;
	float successRemainingSeconds_ = 0.0f;
	float physicsAccumulator_ = 0.0f;
	float bossUpdateAccumulator_ = 0.0f;
	std::size_t lureWaypoint_ = 0;
	int initialBossHp_ = 0;
	bool bossFed_ = false;
	bool bossSelfHit_ = false;
	std::chrono::steady_clock::time_point previousTime_;
	bool tutorial_ = false;
};
