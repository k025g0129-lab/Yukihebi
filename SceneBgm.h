#pragma once

#include <KamataEngine.h>
#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

// Sceneが所有するBGM。破棄時には自分が再生した音だけを停止する。
class SceneBgm {
public:
	SceneBgm() = default;
	~SceneBgm() { Stop(); }
	SceneBgm(const SceneBgm&) = delete;
	SceneBgm& operator=(const SceneBgm&) = delete;

	// Resources基準のWAVパス。空欄なら無音。音量とループは画面ごとに設定する。
	void Play(const std::string& path, float volume = 0.5f, bool loop = true) {
		Stop();
		if (path.empty() || volume <= 0.0f) {
			return;
		}
		std::string relativePath = path;
		std::replace(relativePath.begin(), relativePath.end(), '\\', '/');
		if (relativePath.starts_with("Resources/")) {
			relativePath.erase(0, std::string("Resources/").size());
		}
		// 未配置の音声をエンジンに渡さず、日本語のファイル名もUTF-8で確認する。
		const std::filesystem::path filePath(std::u8string(relativePath.begin(), relativePath.end()));
		std::error_code error;
		if (filePath.is_absolute() ||
			!std::filesystem::is_regular_file(std::filesystem::path("Resources") / filePath, error)) {
			const std::wstring message = L"[SceneBgm] 音声ファイルが見つかりません: " + filePath.wstring() + L"\n";
			OutputDebugStringW(message.c_str());
			return;
		}
		auto* audio = KamataEngine::Audio::GetInstance();
		const uint32_t dataHandle = audio->LoadWave(relativePath);
		voiceHandle_ = audio->PlayWave(dataHandle, loop, volume);
	}

	void Stop() {
		if (!voiceHandle_) {
			return;
		}
		auto* audio = KamataEngine::Audio::GetInstance();
		if (audio->IsPlaying(*voiceHandle_)) {
			audio->StopWave(*voiceHandle_);
		}
		voiceHandle_.reset();
	}

private:
	std::optional<uint32_t> voiceHandle_;
};
