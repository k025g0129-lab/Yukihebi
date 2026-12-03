#pragma once

#include <array>
#include <chrono>
#include <memory>
#include <vector>
#include "CameraController.h"
#include "KamataEngine.h"
#include "MapChipField.h"
#include "Snow.h"
#include "UiPanel.h"
class Boss;
class Effects;

class TitleScene {
public:
	void Initialize();

	void Update();

	void Draw();

	//デストラクタ
	~TitleScene();


	// デスフラグのgetter
	bool IsFinished() const { return finished_; }
	bool IsSkip() const { return skip_; }
	bool titleScene = true;
	bool GetTitleScene() const { return titleScene; }
	void GenerateFloor();
	void UpdatePractice(float deltaTime, bool checkStep);

private:
	static constexpr float kBossUpdateStep = 1.0f / 60.0f;
	static constexpr float kPhysicsStep = 1.0f / 120.0f;

	struct SnowInteractionSettings {
		// ドラッグの移動距離から加える速度（移動1単位あたり）と速度の上限。
		float dragVelocityPerDistance = 1.0f;
		float maxSnowSpeed = 20.0f;
		float despawnY = -5.0f;
	};

	struct SnowEffectSettings {
		int particleCount = 12;
		float particleSize = 0.06f;
		float lifeTime = 0.45f;
		float gravity = 3.0f;
		float drag = 2.0f;
		float createSpeed = 1.5f;
		float eatSpeed = 3.0f;
	};

	//終了フラグ
	bool finished_ = false;
	bool skip_ = false;
	Camera camera_{};
	MapChipField mapChipField_;
	std::unique_ptr<Model> bossModel_;
	std::unique_ptr<Model> bossTailModel_;
	std::unique_ptr<Model> iciclesModel_;
	std::unique_ptr<LightGroup> lightGroup_;
	std::unique_ptr<Model> floorModel_;
	std::unique_ptr<Model> snowModel_;
	std::vector<std::unique_ptr<WorldTransform>> floorBlocks_;
	// タイトル専用の雪玉。Playerを作らず、既存のSnowの物理を更新する。
	Snow::Settings snowSettings_{};
	SnowInteractionSettings snowInteractionSettings_{};
	SnowEffectSettings snowEffectSettings_{};
	std::vector<std::unique_ptr<Snow>> snows_;
	// 所有はsnows_。押したときに生成した1個だけを、ボタンを離すまで操作する。
	Snow* draggedSnow_ = nullptr;
	std::chrono::steady_clock::time_point previousTime_{};
	float simulationAccumulator_ = 0.0f;
	Vector2 previousMousePoint_{};
	bool hasPreviousMousePosition_ = false;

	Boss* boss_ = nullptr;
	Effects* effects_ = nullptr;
	CameraController cameraController_;
	Vector3 fixedCameraPosition_{};

	void ShowBossSelfHit(const std::vector<Vector3>& cutPositions);
	void InitializeLighting();
	bool TryGetMouseFloorPosition(const Vector2& mousePosition, Vector3& position) const;
	void ApplySnowDrag();
	void SpawnMaxSnow();
	void UpdateSnowPhysics(float deltaTime);
	void CheckBossSnowCollisions();
	void ShowSnowEffects();
	void SpawnSnowParticles(const Vector3& position, const Vector4& color, float speed);
	Vector2 mousePoint = {0, 0};
	UiPanel navigationPanel_;
	std::unique_ptr<KamataEngine::Sprite> startGuide_;
	std::unique_ptr<KamataEngine::Sprite> skipGuide_;
};
