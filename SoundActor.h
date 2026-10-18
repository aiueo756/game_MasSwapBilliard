#pragma once

#include <Windows.h>
#include <xaudio2.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <chrono>

#pragma comment(lib,"xaudio2.lib")
#pragma comment(lib,"winmm.lib")

class SoundActor
{
public:
	SoundActor();
	~SoundActor();

	void playBGM(const wchar_t* filePath, bool loop = true);
	void stopBGM();

	void loadSE(const wchar_t* filePath);

	void playSE(const wchar_t* filePath);

	//音量調整
	void setMasterVolume(float volume);
	void setBGMVolume(float volume);
	void setSEVolume(float volume);

private:
	IXAudio2* pXAudio2 = nullptr;
	IXAudio2MasteringVoice* pMasterVoice = nullptr;

	IXAudio2SourceVoice* pBGMVoice = nullptr;
	BYTE* pBGMData = nullptr;

	float masterVolume = 1.0f;
	float bgmVolume = 1.0f;
	float seVolume = 1.0f;

	struct AudioResource
	{
		WAVEFORMATEX wfx;
		BYTE* pAudioData;
		DWORD audioBytes;
	};

	//ファイルパスをキーとしたSEキャッシュ本体
	std::unordered_map<std::wstring, AudioResource> m_seCache;

	struct SoundEffect
	{
		IXAudio2SourceVoice* pSourceVoice;
	};

	std::vector<SoundEffect> activeSEs;

	// 同一SEの連続再生インターバル管理（ミリ秒）
	std::unordered_map<std::wstring,std::chrono::steady_clock::time_point> m_lastPlayTimes;

	void clearFinishedSE();
};