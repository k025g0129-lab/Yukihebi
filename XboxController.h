#pragma once

#include <KamataEngine.h>
#include <XInput.h>
#include <array>
#include <chrono>
#include <cstddef>

// Xbox互換のXInputパッド1台を扱う。mainで1フレームに1回だけ更新する。
// エンジンの起動時のジョイスティック一覧に依存せず、途中の接続・切断にも対応する。
class XboxController {
public:
	enum class Action { Confirm, RetryOrSkip, Snow, Kick, Dash, PracticeRetry };
	enum class Feedback { SnowCreate, SnowKick, SnowMaxSize, PlayerDamage, BossDamage, BossDefeat, PlayerDefeat, BossTrainRush, Count };
	struct RumbleProfile {
		float lowFrequency = 0.0f;  // 左モーター。0～1。
		float highFrequency = 0.0f; // 右モーター。0～1。
		float seconds = 0.0f;
	};

	static XboxController& GetInstance();
	void Update();
	bool IsConnected() const { return connected_; }
	bool IsHeld(Action action) const;
	bool IsTriggered(Action action) const;
	KamataEngine::Vector2 GetMoveVector() const;
	// 前Sceneの決定ボタンは、一度離すまで次Sceneの操作に使わない。
	void ResetForScene();
	void Vibrate(Feedback feedback);
	void StopVibration();
	void SetRumbleProfile(Feedback feedback, const RumbleProfile& profile);
	void SetVibrationEnabled(bool enabled);
	void SetLeftStickDeadZone(int deadZone);

private:
	using Clock = std::chrono::steady_clock;
	struct RumblePulse {
		RumbleProfile profile{};
		Clock::time_point end{};
	};
	XboxController() = default;
	~XboxController() { StopVibration(); }
	XboxController(const XboxController&) = delete;
	XboxController& operator=(const XboxController&) = delete;
	static WORD ButtonFor(Action action);
	void UpdateVibration();
	void SendVibration(float lowFrequency, float highFrequency);

	XINPUT_STATE state_{};
	DWORD controllerIndex_ = 0;
	WORD previousButtons_ = 0;
	WORD blockedButtons_ = 0;
	bool connected_ = false;
	bool focused_ = false;
	bool vibrationEnabled_ = true;
	int leftStickDeadZone_ = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
	XINPUT_VIBRATION lastVibration_{};
	// 操作・戦闘イベントの振動。強さ・長さはここで個別に調節する。
	std::array<RumbleProfile, static_cast<std::size_t>(Feedback::Count)> profiles_{{
		{0.08f, 0.16f, 0.07f}, // 雪玉生成
		{0.35f, 0.65f, 0.14f}, // キック
		{0.20f, 0.40f, 0.18f}, // 最大サイズ
		{0.75f, 0.45f, 0.28f}, // プレイヤー被ダメージ
		{0.45f, 0.65f, 0.22f}, // ボス被ダメージ
		{0.85f, 0.75f, 0.65f}, // ボス撃破
		{0.80f, 0.35f, 0.50f}, // プレイヤー死亡
		{0.35f, 0.25f, 0.16f}  // ボスの連続突進開始
	}};
	// 複数の衝撃は最大強度を合成する。小さな振動で大きな振動の寿命を延ばさない。
	std::array<RumblePulse, 8> pulses_{};
};
