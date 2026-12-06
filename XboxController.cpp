#include "XboxController.h"

#include <algorithm>
#include <cmath>

#pragma comment(lib, "Xinput.lib")

XboxController& XboxController::GetInstance() {
	static XboxController controller;
	return controller;
}

WORD XboxController::ButtonFor(Action action) {
	switch (action) {
	case Action::Confirm: case Action::Snow: return XINPUT_GAMEPAD_A;
	case Action::RetryOrSkip: case Action::Kick: return XINPUT_GAMEPAD_X;
	case Action::Dash: return XINPUT_GAMEPAD_RIGHT_SHOULDER;
	case Action::PracticeRetry: return XINPUT_GAMEPAD_Y;
	default: return 0;
	}
}

void XboxController::Update() {
	XINPUT_STATE nextState{};
	DWORD nextIndex = controllerIndex_;
	bool found = connected_ && XInputGetState(nextIndex, &nextState) == ERROR_SUCCESS;
	if (!found) {
		for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index) {
			if (XInputGetState(index, &nextState) == ERROR_SUCCESS) {
				nextIndex = index;
				found = true;
				break;
			}
		}
	}
	if (!found) {
		StopVibration();
		connected_ = false;
		focused_ = false;
		state_ = {};
		previousButtons_ = 0;
		blockedButtons_ = 0;
		return;
	}
	const bool changedController = !connected_ || controllerIndex_ != nextIndex;
	if (changedController) {
		StopVibration();
	}
	previousButtons_ = state_.Gamepad.wButtons;
	state_ = nextState;
	controllerIndex_ = nextIndex;
	connected_ = true;
	const bool wasFocused = focused_;
	focused_ = GetForegroundWindow() == KamataEngine::WinApp::GetInstance()->GetHwnd();
	if (changedController || (!wasFocused && focused_)) {
		previousButtons_ = state_.Gamepad.wButtons;
		blockedButtons_ = state_.Gamepad.wButtons;
	}
	blockedButtons_ &= state_.Gamepad.wButtons;
	if (!focused_) {
		StopVibration();
		return;
	}
	UpdateVibration();
}

bool XboxController::IsHeld(Action action) const {
	return connected_ && focused_ &&
		(state_.Gamepad.wButtons & ButtonFor(action) & ~blockedButtons_) != 0;
}

bool XboxController::IsTriggered(Action action) const {
	return IsHeld(action) && (previousButtons_ & ButtonFor(action)) == 0;
}

KamataEngine::Vector2 XboxController::GetMoveVector() const {
	if (!connected_ || !focused_) {
		return {};
	}
	const float x = static_cast<float>(state_.Gamepad.sThumbLX);
	const float y = static_cast<float>(state_.Gamepad.sThumbLY);
	const float length = std::sqrt(x * x + y * y);
	KamataEngine::Vector2 move{};
	if (length > static_cast<float>(leftStickDeadZone_)) {
		const float strength = (std::min)(1.0f,
			(length - static_cast<float>(leftStickDeadZone_)) / (32767.0f - static_cast<float>(leftStickDeadZone_)));
		move = {x / length * strength, y / length * strength};
	}
	const WORD buttons = static_cast<WORD>(state_.Gamepad.wButtons & ~blockedButtons_);
	if (buttons & XINPUT_GAMEPAD_DPAD_LEFT) { move.x -= 1.0f; }
	if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) { move.x += 1.0f; }
	if (buttons & XINPUT_GAMEPAD_DPAD_UP) { move.y += 1.0f; }
	if (buttons & XINPUT_GAMEPAD_DPAD_DOWN) { move.y -= 1.0f; }
	const float combinedLength = std::sqrt(move.x * move.x + move.y * move.y);
	if (combinedLength > 1.0f) {
		move.x /= combinedLength;
		move.y /= combinedLength;
	}
	return move;
}

void XboxController::ResetForScene() {
	previousButtons_ = state_.Gamepad.wButtons;
	blockedButtons_ = state_.Gamepad.wButtons;
	StopVibration();
}

void XboxController::SetLeftStickDeadZone(int deadZone) {
	leftStickDeadZone_ = std::clamp(deadZone, 0, 32766);
}

void XboxController::SetRumbleProfile(Feedback feedback, const RumbleProfile& profile) {
	const auto index = static_cast<std::size_t>(feedback);
	if (index < profiles_.size()) {
		profiles_[index] = {
			std::clamp(profile.lowFrequency, 0.0f, 1.0f),
			std::clamp(profile.highFrequency, 0.0f, 1.0f), (std::max)(0.0f, profile.seconds)
		};
	}
}

void XboxController::SetVibrationEnabled(bool enabled) {
	vibrationEnabled_ = enabled;
	if (!enabled) { StopVibration(); }
}

void XboxController::Vibrate(Feedback feedback) {
	const auto index = static_cast<std::size_t>(feedback);
	if (!connected_ || !focused_ || !vibrationEnabled_ || index >= profiles_.size()) {
		return;
	}
	const RumbleProfile& profile = profiles_[index];
	if (profile.seconds <= 0.0f) { return; }
	auto slot = std::min_element(pulses_.begin(), pulses_.end(),
		[](const RumblePulse& left, const RumblePulse& right) { return left.end < right.end; });
	slot->profile = profile;
	slot->end = Clock::now() + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(profile.seconds));
	UpdateVibration();
}

void XboxController::UpdateVibration() {
	float low = 0.0f;
	float high = 0.0f;
	const auto now = Clock::now();
	for (const auto& pulse : pulses_) {
		if (pulse.end > now) {
			low = (std::max)(low, pulse.profile.lowFrequency);
			high = (std::max)(high, pulse.profile.highFrequency);
		}
	}
	SendVibration(low, high);
}

void XboxController::SendVibration(float lowFrequency, float highFrequency) {
	if (!connected_) { return; }
	XINPUT_VIBRATION vibration{};
	vibration.wLeftMotorSpeed = static_cast<WORD>(std::clamp(lowFrequency, 0.0f, 1.0f) * 65535.0f);
	vibration.wRightMotorSpeed = static_cast<WORD>(std::clamp(highFrequency, 0.0f, 1.0f) * 65535.0f);
	if (vibration.wLeftMotorSpeed != lastVibration_.wLeftMotorSpeed ||
		vibration.wRightMotorSpeed != lastVibration_.wRightMotorSpeed) {
		XInputSetState(controllerIndex_, &vibration);
		lastVibration_ = vibration;
	}
}

void XboxController::StopVibration() {
	for (auto& pulse : pulses_) { pulse = {}; }
	SendVibration(0.0f, 0.0f);
	lastVibration_ = {};
}
