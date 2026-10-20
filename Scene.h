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

	virtual void debug() = 0;

	//CPU使用率（％）
	double getProcessCPUPercent();

	//GPU使用率（％）
	double getProcessGPUPercent();

	//メモリの使用率（MB）
	double getProcessMemoryMB()
	{
		PROCESS_MEMORY_COUNTERS memoryInfo{};

		if (!GetProcessMemoryInfo(GetCurrentProcess(), &memoryInfo, sizeof(memoryInfo)))
		{
			return 0.0;
		}

		return static_cast<double>(memoryInfo.WorkingSetSize) / (1024.0 * 1024.0);
	}

private:
	static ULONGLONG fileTimeToUInt64(const FILETIME& time);

	ULONGLONG m_cpuPreviousProcessTime;
	ULONGLONG m_cpuPreviousWallTime;

	DWORD m_cpuProcessorCount;
	bool m_cpuInitialized;

	bool gpuInitialize();

	struct CounterEntry
	{
		PDH_HCOUNTER counter = nullptr;
	};

	PDH_HQUERY m_gpuQuery;
	std::vector<CounterEntry> m_gpuCounters;
	bool m_gpuInitialized;

};