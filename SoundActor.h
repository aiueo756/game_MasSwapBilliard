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

	//キャッシュに保存したSEデータをまとめて削除する関数（シーンの切り替わりの際に使う用）
	void clearSECache();

	//キャッシュから指定したSEデータを削除する関数
	void unloadSECache(const wchar_t* filePath);
private:
	//XAudio2のインスタンスとマスターボイス
	IXAudio2* pXAudio2 = nullptr;
	IXAudio2MasteringVoice* pMasterVoice = nullptr;

	//BGM用のソースボイスとデータ
	IXAudio2SourceVoice* pBGMVoice = nullptr;
	BYTE* pBGMData = nullptr;

	//音量（0.0f～1.0f）
	float masterVolume = 1.0f;
	float bgmVolume = 1.0f;
	float seVolume = 1.0f;

	//SEキャッシュ用の構造体
	struct AudioResource
	{
		//音声フォーマット情報
		WAVEFORMATEX wfx;
		//メモリ上に展開された波形データ
		BYTE* pAudioData;
		//波形データのバイト数
		DWORD audioBytes;
	};

	//ファイルパスをキーとしたSEキャッシュ本体
	std::unordered_map<std::wstring, AudioResource> m_seCache;

	// 再生中のSEを管理する構造体
	struct SoundEffect
	{
		// 再生中のSEのソースボイス
		IXAudio2SourceVoice* pSourceVoice;
		std::wstring filePath;
	};

	//多重再生中、再生待機中のSEを管理するリスト
	std::vector<SoundEffect> activeSEs;

	// 同一SEの連続再生インターバル管理（ミリ秒）
	std::unordered_map<std::wstring,std::chrono::steady_clock::time_point> m_lastPlayTimes;

	void clearFinishedSE();
};