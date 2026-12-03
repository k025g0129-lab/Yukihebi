#pragma once
#include "KamataEngine.h"
#include <numbers>

#include "Fade.h"

class TitleScene {

public:

	void Initialize();

	void Update();

	void Draw();

	//デストラクタ
	~TitleScene();

public:

	// デスフラグのgetter
	bool IsFinished() const { return finished_; }

	//シーンのフェーズ
	enum class Phase {

		kFadeIn, //フェードイン
		kMain,   //メイン部
		kFadeOut, //フェードアウト

	};

private:

	//終了フラグ
	bool finished_ = false;

	//フェードのポインタ宣言
	Fade* fade_ = nullptr;
	
	//タイトル背景の粉雪
	FadeParticle* snowParticle_ = nullptr;

	//現在のフェーズ
	Phase phase_ = Phase::kFadeIn;

};
