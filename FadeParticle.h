#pragma once
#include "KamataEngine.h"
#include <array>
#include <cstdint>

class FadeParticle {

public:
	void Initialize();

	void Update();

	void Draw();

	void Reset();

	~FadeParticle();

	//吹雪の濃さの設定関数
	void SetThickness(float thickness) {thickness_ = thickness; }
	
public:

	float RandomFloat(float min, float max);

	enum class Mode {

		Powder,
		Blizzard,

	};

	void SetMode(Mode mode);

private:

	//吹雪のパーティクルの個数
	static inline const uint32_t kParticleCount = 120;
	
	//粉雪のパーティクルの個数
	static inline const uint32_t kPowderCount = 40;

	//パーティクルの構造
	struct Particle {

		// スプライト宣言
		KamataEngine::Sprite* particleSprite = nullptr;

		// スプライトの位置
		KamataEngine::Vector2 particlePos = {0.0f, 0.0f};

		// スプライトの速度
		KamataEngine::Vector2 particleVelocity = {0.0f, 0.0f};

		// パーティクルサイズ
		float particleSize = 10.0f;

		// 吹雪の揺らぎ再現タイマー
		float particleTimer = 0.0f;

		// 透明度の記憶
		float baseAlpha = 1.0f;

		// 吹雪が画面外にいる時間
		float delayTimer = 0.0f;

		bool isActive = true;

	};

	// テクスチャの読み込み
	uint32_t fadeParticleHandle_ = 0;
	std::array<Particle, kParticleCount> particles_;

	//濃さの倍率
	Mode mode_ = Mode::Powder;
	float thickness_ = 1.0f;

	// パーティクルのリスポーン
	void RespawnParticle(Particle& particle, bool isInitialize); 

};
