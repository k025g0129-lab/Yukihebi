#include "FadeParticle.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

//0.0f ~ 1.0fのランダム小数を返す関数
float FadeParticle::RandomFloat(float min, float max) {

	return min + (static_cast<float>(rand()) / RAND_MAX) * (max - min);

}


void FadeParticle::Initialize() {

	// テクスチャを読み込む
	fadeParticleHandle_ = TextureManager::Load("fadeParticle/fadeParticle.png");
	
	for (int i = 0; i < kParticleCount; ++i) {
	
		particles_[i].particleSprite = Sprite::Create(fadeParticleHandle_, {0.0f, 0.0f});	
		particles_[i].particleSprite->SetAnchorPoint({0.5f, 0.5f});

	}

	SetMode(Mode::Powder);

}

void FadeParticle::SetMode(Mode mode) {

	mode_ = mode;

	thickness_ = 1.0f;

	for (int i = 0; i < kParticleCount; ++i) {
		if (mode_ == Mode::Powder) {
			//粉雪
			particles_[i].isActive = (i < kPowderCount);
			if (particles_[i].isActive) {
			
				RespawnParticle(particles_[i], true);
			
			}
		} else {
		
			//吹雪
			particles_[i].isActive = true;
			RespawnParticle(particles_[i], true);
		
		}
	}
}

//粉雪から吹雪に切り替える関数
void FadeParticle::Reset(){

	mode_ = Mode::Blizzard;
	thickness_ = 1.0f;

	for (int i = 0; i < kParticleCount; ++i) {

		if (particles_[i].isActive) {
		
			particles_[i].particleSize = RandomFloat(12.0f, 35.0f);
			particles_[i].particleSprite->SetSize({particles_[i].particleSize, particles_[i].particleSize});
			
			float speedScale = particles_[i].particleSize / 25.0f;

			particles_[i].particleVelocity.x = RandomFloat(-14.0f, -10.0f) * speedScale;
			particles_[i].particleVelocity.y = RandomFloat(6.0f, 9.0f) * speedScale;
			particles_[i].delayTimer = 0.0f;

		} else {
		
			//待機していたパーティクルを徐々に降らせる
			particles_[i].isActive = true;
			RespawnParticle(particles_[i], true);


		}
	}
}

void FadeParticle::RespawnParticle(Particle& particle, bool isInitialize) {

	particle.particleTimer = RandomFloat(0.0f, 6.28f);

	if (mode_ == Mode::Powder) {
	
		// サイズを決める
		particle.particleSize = RandomFloat(4.0f, 12.0f);
		particle.particleSprite->SetSize({particle.particleSize, particle.particleSize});

		// スピード
		float speedScale = particle.particleSize / 10.0f;

		// 左下にパーティクルが移動
		particle.particleVelocity.x = RandomFloat(-0.6f, -0.1f) * speedScale;
		particle.particleVelocity.y = RandomFloat(0.8f, 1.8f) * speedScale;

		// 透明度をランダムにして奥行を出す
		particle.baseAlpha = RandomFloat(0.3f, 0.7f);
		particle.delayTimer = 0.0f;

		if (isInitialize) {
		
			//最初は舞っている状態
			particle.particlePos.x = RandomFloat(0.0f, 1280.0f);
			particle.particlePos.y = RandomFloat(0.0f, 720.0f);
		
		} else {
		
			//画面下に出たら、画面の上端にリスポーン
			particle.particlePos.x = RandomFloat(0.0f, 1350.0f);
			particle.particlePos.y = -particle.particleSize;
		
		}
	} else {
	
		//吹雪の設定
		particle.particleSize = RandomFloat(8.0f, 45.0f);
		particle.particleSprite->SetSize({particle.particleSize, particle.particleSize});

		float speedScale = particle.particleSize / 25.0f;
		particle.particleVelocity.x = RandomFloat(-14.0f, -10.0f) * speedScale;
		particle.particleVelocity.y = RandomFloat(6.0f, 9.0f) * speedScale;

		particle.baseAlpha = RandomFloat(0.4f, 0.9f); 

		//画面外
		if (rand() % 2 == 0) {
		
			particle.particlePos.x = RandomFloat(0.0f, 1280.0f) * speedScale;
			particle.particlePos.y = -particle.particleSize;

		} else {
		
			particle.particlePos.x = 1280.0f + particle.particleSize;
			particle.particlePos.y = RandomFloat(-particle.particleSize, 720.0f);
		
		}

		particle.delayTimer = isInitialize ? RandomFloat(0.0f, 0.8f) : 0.0f;

	}

	particle.particleSprite->SetColor({1.0f, 1.0f, 1.0f, particle.baseAlpha * thickness_});
	particle.particleSprite->SetPosition(particle.particlePos);

}

void FadeParticle::Update() {

	const float dt = 1.0f / 60.0f;

	for (auto& particle : particles_) {
	
		if (!particle.isActive) {
		
			continue;
		
		}

		if (particle.delayTimer > 0.0f) {
		
			particle.delayTimer -= dt;
			continue;

		}

		if (mode_ == Mode::Powder) {
		
			//粉雪の挙動処理(左右に揺れる)
			particle.particleTimer += 0.03f;
			float waveX = std::sin(particle.particleTimer) * 0.6f;
			particle.particlePos.x += particle.particleVelocity.x + waveX;
			particle.particlePos.y += particle.particleVelocity.y;

		} else {
		
			//吹雪の挙動処理(左下に降る)
			particle.particleTimer += 0.08f;
			float waveY = std::sin(particle.particleTimer) * 1.5f;
			particle.particlePos.x += particle.particleVelocity.x;
			particle.particlePos.y += particle.particleVelocity.y + waveY;

		}
	
		//画面端を超えたらリスポーンさせる
		if (particle.particlePos.x < -particle.particleSize || particle.particlePos.y > 720.0f + particle.particleSize) {
		
			RespawnParticle(particle, false);
		
		}

		particle.particleSprite->SetPosition(particle.particlePos);

		//元の透明度 × 全体の進行度を反映
		particle.particleSprite->SetColor({1.0f, 1.0f, 1.0f, particle.baseAlpha * thickness_});

	}

}

void FadeParticle::Draw() {

	if (thickness_ <= 0.0f) {
	
		return;
	
	}

	for (auto& particle : particles_) {
	
		//待機中のパーティクルを描画しない
		if (!particle.isActive) {
		
			continue;

		}

		//待機時間中はパーティクルを描画しない
		if (particle.delayTimer > 0.0f) {
		
			continue;

		}

		particle.particleSprite->Draw();
	
	}

}

FadeParticle::~FadeParticle() {

	for (auto& particle : particles_) {
	
			delete particle.particleSprite;
	
	}


}