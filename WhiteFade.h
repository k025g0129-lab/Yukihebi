#pragma once
#include "KamataEngine.h"


class WhiteFade {
public:

	void Initilaize();

	void Update();
	
	void Draw();

	~WhiteFade();

public:

	// フェードの状態
	enum class Status {
		None,    // フェードなし
		FadeIn,  // フェードイン中
		FadeOut, // フェードアウト中
	};

	// 現在のフェードの状態
	Status status_ = Status::None;

	// フェード開始
	void Start(Status status, float duration);

public:

	// フェード停止
	void Stop();

	// フェード終了判定
	bool IsFinished() const;


private:

	KamataEngine::Sprite* whiteSprite_ = nullptr;

	// フェードの持続時間
	float duration_ = 0.0f;

	// 経過時間カウンター
	float counter_ = 0.0f;


};
