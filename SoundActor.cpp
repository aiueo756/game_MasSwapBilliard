#include "SoundActor.h"

SoundActor::SoundActor()
	: pXAudio2(nullptr)
	, pMasterVoice(nullptr)
	, pBGMVoice(nullptr)
	, pBGMData(nullptr)
	, m_seCache()
	, activeSEs()
	, m_lastPlayTimes()
{
	//COMの初期化とXAudio2のセットアップ
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(hr))
	{
		throw std::runtime_error("XAudio2の初期化に失敗しました: XAudio2Create FAILED");
	}

	if (SUCCEEDED(XAudio2Create(&pXAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR)))
	{
		pXAudio2->CreateMasteringVoice(&pMasterVoice);
	}
}

SoundActor::~SoundActor()
{
	//BGMを止める
	stopBGM();

	//キャッシュにあるSEデータをすべて削除
	clearSECache();

	if (pMasterVoice) pMasterVoice->DestroyVoice();
	if (pXAudio2) pXAudio2->Release();
	CoUninitialize();
}

void SoundActor::playBGM(const wchar_t* filePath, bool loop)
{
	//鳴っているBGMがあれば止めてメモリ解放
	stopBGM(); 

	//WAVファイルの読み込み
	HMMIO hmmio = mmioOpenW((LPWSTR)filePath, nullptr, MMIO_READ | MMIO_ALLOCBUF);
	if (!hmmio) return;

	MMCKINFO riffChunk{}, childChunk{};
	riffChunk.fccType = mmioFOURCC('W', 'A', 'V', 'E');
	mmioDescend(hmmio, &riffChunk, nullptr, MMIO_FINDRIFF);

	//fmtチャンクに潜る
	childChunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
	mmioDescend(hmmio, &childChunk, &riffChunk, MMIO_FINDCHUNK);

	//ここで正しくwfxを宣言してから読み込む（余計な1行を削除）
	WAVEFORMATEX wfx{};
	mmioRead(hmmio, (HPSTR)&wfx, childChunk.cksize);
	mmioAscend(hmmio, &childChunk, 0);

	//dataチャンクに潜る
	childChunk.ckid = mmioFOURCC('d', 'a', 't', 'a');
	mmioDescend(hmmio, &childChunk, &riffChunk, MMIO_FINDCHUNK);

	pBGMData = new BYTE[childChunk.cksize];
	mmioRead(hmmio, (HPSTR)pBGMData, childChunk.cksize);
	mmioClose(hmmio, 0);

	//BGM用ボイスの作成と再生
	if (SUCCEEDED(pXAudio2->CreateSourceVoice(&pBGMVoice, &wfx)))
	{
		pBGMVoice->SetVolume(bgmVolume);

		XAUDIO2_BUFFER buffer{};
		buffer.AudioBytes = childChunk.cksize;
		buffer.pAudioData = pBGMData;
		buffer.Flags = XAUDIO2_END_OF_STREAM;

		if (loop)
		{
			//無限ループ設定
			buffer.LoopCount = XAUDIO2_LOOP_INFINITE; 
		}

		pBGMVoice->SubmitSourceBuffer(&buffer);
		pBGMVoice->Start(0);
	}
	else
	{
		delete[] pBGMData;
		pBGMData = nullptr;
	}
}

void SoundActor::stopBGM()
{
	if(pBGMVoice)
	{
		pBGMVoice->Stop(0);
		pBGMVoice->DestroyVoice();
		pBGMVoice = nullptr;
	}

	delete[] pBGMData;
	pBGMData = nullptr;
}

void SoundActor::loadSE(const wchar_t* filePath)
{
	std::wstring pathStr(filePath);

	//すでにキャッシュにあればなにもしない
	if (m_seCache.find(pathStr) != m_seCache.end()) return;

	HMMIO hmmio = mmioOpenW((LPWSTR)filePath, nullptr, MMIO_READ | MMIO_ALLOCBUF);
	if (!hmmio) return;

	MMCKINFO riffChunk{};
	riffChunk.fccType = mmioFOURCC('W', 'A', 'V', 'E');
	if (mmioDescend(hmmio, &riffChunk, nullptr, MMIO_FINDRIFF) != MMSYSERR_NOERROR)
	{
		mmioClose(hmmio, 0);
		return;
	}

	MMCKINFO childChunk{};
	childChunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
	if (mmioDescend(hmmio, &childChunk, &riffChunk, MMIO_FINDCHUNK) != MMSYSERR_NOERROR)
	{
		mmioClose(hmmio, 0);
		return;
	}

	WAVEFORMATEX wfx{};
	mmioRead(hmmio, (HPSTR)&wfx, childChunk.cksize);
	mmioAscend(hmmio, &childChunk, 0);

	childChunk.ckid = mmioFOURCC('d', 'a', 't', 'a');
	if (mmioDescend(hmmio, &childChunk, &riffChunk, MMIO_FINDCHUNK) != MMSYSERR_NOERROR)
	{
		mmioClose(hmmio, 0);
		return;
	}

	BYTE* pAudioData = new BYTE[childChunk.cksize];
	mmioRead(hmmio, (HPSTR)pAudioData, childChunk.cksize);
	mmioClose(hmmio, 0);

	//キャッシュ(m_seCache)に保存する
	AudioResource resource = {};
	resource.wfx = wfx;
	resource.pAudioData = pAudioData;
	resource.audioBytes = childChunk.cksize;

	m_seCache[pathStr] = resource;
}


void SoundActor::playSE(const wchar_t* filePath)
{
	if (!pXAudio2) return;

	//同一SEの連続再生制限（約30ミリ秒以内の多重呼び出しは無視）
	auto now = std::chrono::steady_clock::now();
	std::wstring pathStr(filePath);

	if (m_lastPlayTimes.find(pathStr) != m_lastPlayTimes.end())
	{
		auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastPlayTimes[pathStr]).count();
		//30ms以内の同一SEは再生しない
		if (duration < 30) 
		{
			return;
		}
	}
	m_lastPlayTimes[pathStr] = now;

	//再生が終わったSEのボイスを掃除
	clearFinishedSE();

	//キャッシュになかったらここで読み込む
	if (m_seCache.find(pathStr) == m_seCache.end()) loadSE(filePath);

	//キャッシュの取得
	auto& resource = m_seCache[pathStr];
	
	//読み込み失敗したら何もしない
	if (!resource.pAudioData) return;		

	//ソースボイスの作成と再生
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	if (SUCCEEDED(pXAudio2->CreateSourceVoice(&pSourceVoice, &resource.wfx))) 
	{
		//設定されているSE音量を適用（相対倍率を指定可能にする場合は seVolume * volumeRate）
		pSourceVoice->SetVolume(seVolume);

		XAUDIO2_BUFFER buffer{};
		buffer.AudioBytes = resource.audioBytes;
		buffer.pAudioData = resource.pAudioData;
		buffer.Flags = XAUDIO2_END_OF_STREAM;

		pSourceVoice->SubmitSourceBuffer(&buffer);
		pSourceVoice->Start(0);

		//管理リストに登録（後で自動解放するため）
		SoundEffect se = { pSourceVoice,pathStr };
		activeSEs.push_back(se);
	}
}

void SoundActor::setMasterVolume(float volume)
{
	masterVolume = (std::max)(0.0f, (std::min)(1.0f, volume));

	if (pMasterVoice)
	{
		pMasterVoice->SetVolume(masterVolume);
	}
}

void SoundActor::setBGMVolume(float volume)
{
	bgmVolume = (std::max)(0.0f, (std::min)(1.0f, volume));

	//現在再生中のBGMボイスがあれば即座に音量を反映
	if (pBGMVoice)
	{
		pBGMVoice->SetVolume(bgmVolume);
	}
}

void SoundActor::setSEVolume(float volume)
{
	seVolume = (std::max)(0.0f, (std::min)(1.0f, volume));

	//現在再生中のすべてのSEボイスに対しても音量を一括反映
	for (auto& se : activeSEs)
	{
		if (se.pSourceVoice)
		{
			se.pSourceVoice->SetVolume(seVolume);
		}
	}
}

void SoundActor::clearSECache()
{
	//メモリ参照の安全を確保するために再生中のSEをすべて停止・破棄する
	for (auto& se : activeSEs)
	{
		if (se.pSourceVoice)
		{
			//※m_seCacheでメモリを持っているから、ここではdeleteを行わないようにする
			se.pSourceVoice->Stop(0);
			se.pSourceVoice->DestroyVoice();
		}
	}
	activeSEs.clear();

	//キャッシュに保存されているSEデータを解放
	for (auto& pair : m_seCache)
	{
		if (pair.second.pAudioData)
		{
			delete[] pair.second.pAudioData;
			pair.second.pAudioData = nullptr;
		}
	}
	m_seCache.clear();

	//連続再生防止用の記録を削除
	m_lastPlayTimes.clear();
}

void SoundActor::unloadSECache(const wchar_t* filePath)
{
	//パスの指定が無かったらreturn 
	if (!filePath) return;

	std::wstring pathStr(filePath);

	//キャッシュに指定したSEデータが存在するか確認
	auto cacheIt = m_seCache.find(pathStr);
	if (cacheIt == m_seCache.end())
	{
		//存在しない場合はreturn
		return;
	}

	//指定したSEが再生中なら停止・破棄する
	auto voiceIt = activeSEs.begin();
	while (voiceIt != activeSEs.end())
	{
		//指定したSEを発見したら
		if (voiceIt->filePath == pathStr)
		{
			//SEが再生中なら
			if (voiceIt->pSourceVoice)
			{
				//SEを停止して・破棄する
				voiceIt->pSourceVoice->Stop(0);
				voiceIt->pSourceVoice->DestroyVoice();
			}
			voiceIt = activeSEs.erase(voiceIt);
		}
		//指定したSEを発見できなかったら
		else
		{
			//次のSEを調べる
			++voiceIt;
		}
	}

	//キャッス内の指定したSEデータを削除する
	if (cacheIt->second.pAudioData)
	{
		delete[] cacheIt->second.pAudioData;
		cacheIt->second.pAudioData = nullptr;
	}

	//キャッシュマップから除外
	m_seCache.erase(cacheIt);

	//連続再生防止用の記録を削除
	m_lastPlayTimes.erase(pathStr);
}

void SoundActor::clearFinishedSE()
{
	auto it = activeSEs.begin();
	while (it != activeSEs.end())
	{
		XAUDIO2_VOICE_STATE state;
		it->pSourceVoice->GetState(&state);

		//待機中のバッファが0になった＝再生が完全に終了した
		if (state.BuffersQueued == 0) 
		{
			it->pSourceVoice->Stop(0);

			//ボイスの破棄
			it->pSourceVoice->DestroyVoice(); 
			
			//リストから削除
			it = activeSEs.erase(it);        
		}
		else
		{
			++it;
		}
	}
}