#pragma once

#include "GameUtil.h"

#include <Windows.h>
#include <Psapi.h>
#include <pdh.h>
#include <vector>
#include <string>

#pragma comment(lib,"Psapi.lib")

class Scene
{
public:
	Scene(class Game* game);
	virtual ~Scene();

	virtual void update(float deltaTime) = 0;
	virtual void draw() = 0;

	class Game* getGame() { return m_game; }
	bool isRunning()const { return m_isRunning; }

protected:
	//シーンごとでgameクラスを使うための生ポインタ
	class Game* m_game;
	
	//ゲームの進行状態
	bool m_isRunning;

	//デバッグを表示する関数
	virtual void debug() = 0;

	//CPU使用率（％）
	double getProcessCPUPercent();

	//GPU使用率（％）
	double getProcessGPUPercent();

	//メモリの使用率（MB）
	double getProcessMemoryMB();

private:
	//FileTime構造体を整数に変換する関数
	static ULONGLONG fileTimeToUInt64(const FILETIME& time);

	//前フレームでのプロセス経過時間（カーネルとユーザー時間）
	ULONGLONG m_cpuPreviousProcessTime;
	//前フレームでの実時間（システム時刻）
	ULONGLONG m_cpuPreviousWallTime;
	//システムの論理プロセッサ（コア）数
	DWORD m_cpuProcessorCount;
	//CPU計測の初回サンプリング完了フラグ
	bool m_cpuInitialized;

	//GPU計測用
	bool gpuInitialize();

	//GPU計測用のカウンター情報を保持する構造体
	struct CounterEntry
	{
		//各GPUエンジンの監視カウンタハンドル
		PDH_HCOUNTER counter = nullptr;
	};

	//パフォーマンスクエリハンドル
	PDH_HQUERY m_gpuQuery;
	//GPUカウンターのリスト
	std::vector<CounterEntry> m_gpuCounters;
	//GPU計測の初回サンプリング完了フラグ
	bool m_gpuInitialized;

};