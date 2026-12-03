#pragma once
#include "KamataEngine.h"
#include "FadeParticle.h"
#include <numbers>

class Fade {
public:

	void Initialize();

	void Update();

	void Draw();

	//デストラクタ
	 ~Fade();

public:

	//フェードの状態
	enum class Status {
		None,		//フェードなし
		FadeParticle, //フェード前の吹雪パーティクル
		FadeIn,		//フェードイン中
		FadeOut,	//フェードアウト中
	};

	enum class Type {

		Black,
		Blizzard,

	};

	//現在のフェードの状態
	Status status_ = Status::None;

	// フェード開始
	void Start(Status status, float duration, Type type = Type::Black);

public:

	//フェード停止
	void Stop();

	//フェード終了判定
	bool IsFinished() const;


private:

	KamataEngine::Sprite* sprite_ = nullptr;

	KamataEngine::Sprite* whiteSprite_ = nullptr;
	
	//吹雪パーティクルのインスタンス
	FadeParticle* fadeParticle_ = nullptr;

	//現在のフェードの種類を記憶する変数
	Type type_ = Type::Black;

	//吹雪からフェードへの時間
	float fadeOutDuration_ = 1.0f;

	//フェードの持続時間
	float duration_ = 0.0f;

	//経過時間カウンター
	float counter_ = 0.0f;



};
