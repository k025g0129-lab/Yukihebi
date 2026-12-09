#pragma once

#include <array>
#include <chrono>
#include <memory>
#include <vector>
#include "CameraController.h"
#include "KamataEngine.h"
#include "MapChipField.h"
#include "Snow.h"
#include "SceneBgm.h"
#include "UiPanel.h"
#include "Fade.h"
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
	enum class Phase { kFadeIn, kMain, kFadeOut };
	Phase phase_ = Phase::kFadeIn;
	Fade* fade_ = nullptr;
	FadeParticle* snowParticle_ = nullptr;
	SceneBgm bgm_;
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
	std::unique_ptr<Model> TitletextModel;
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
	WorldTransform titleTextPoint = {};
	Boss* boss_ = nullptr;
	Effects* effects_ = nullptr;
	CameraController cameraController_;
	Vector3 fixedCameraPosition_{};
	// 2本とも中央上空の同じ位置から照らし、位置を動かさず首振りの角度だけ変える。
	struct TitleSpotLightSettings {
		Vector3 target{}; // 首振りの中心となる照射先。オブジェクトの移動には追従しない。
		Vector3 color{1.0f, 1.0f, 1.0f};
		float intensity = 2.5f;
		float radius = 30.0f;
		float decay = 2.0f;
		float innerAngleDegrees = 12.0f;
		float outerAngleDegrees = 26.0f;
		float yawSwingDegrees = 12.0f;
		float pitchSwingDegrees = 6.0f;
		float periodSeconds = 10.0f;
		float phaseDegrees = 0.0f;
	};
	Vector3 titleAmbientColor_{0.3f, 0.3f, 0.3f};
	Vector3 titleSpotPosition_{0.0f, 12.0f, 0.0f};
	// ボス付近は青白く、TITLE文字は暖色で照らす。角度は半頂角を度数で指定する。
	std::array<TitleSpotLightSettings, 2> titleSpotLights_{{
		{
			.target = {-4.0f, 0.5f, 0.0f},
			.color = {0.65f, 0.8f, 1.0f},
			.intensity = 2.5f,
			.radius = 30.0f,
			.decay = 2.0f,
			.innerAngleDegrees = 14.0f,
			.outerAngleDegrees = 28.0f,
			.yawSwingDegrees = 20.0f,
			.pitchSwingDegrees = 10.0f,
			.periodSeconds = 10.0f,
			.phaseDegrees = 0.0f
		},
		{
			.target = {0.0f, 3.0f, 4.0f},
			.color = {1.0f, 0.85f, 0.65f},
			.intensity = 2.8f,
			.radius = 30.0f,
			.decay = 2.0f,
			.innerAngleDegrees = 12.0f,
			.outerAngleDegrees = 26.0f,
			.yawSwingDegrees = 55.0f,
			.pitchSwingDegrees = 6.0f,
			.periodSeconds = 12.0f,
			.phaseDegrees = 90.0f
		}
	}};
	float titleLightSeconds_ = 0.0f;
	void UpdateTitleLighting(float deltaTime);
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
	std::unique_ptr<Sprite> startGuide_;
	std::unique_ptr<Sprite> skipGuide_;
	std::unique_ptr<Sprite> xboxStartGuide_;
	std::unique_ptr<Sprite> xboxSkipGuide_;
};
