#include "Scene.h"
#include "Game.h"

#include <pdhmsg.h>

#include <algorithm>
#include <cwctype>

#pragma comment(lib,"Pdh.lib")

//文字列を小文字に変換する関数
namespace
{
    std::wstring toLower(std::wstring text)
    {
        std::transform(
            text.begin(),
            text.end(),
            text.begin(),
            [](wchar_t c){return static_cast<wchar_t>(std::towlower(c));}
        );

        return text;
    }
}

Scene::Scene(Game* game) 
    : m_game(game)
    ,m_isRunning(false)
    ,m_cpuPreviousProcessTime(0)
    ,m_cpuPreviousWallTime(0)
    ,m_cpuProcessorCount(1)
    ,m_cpuInitialized(false)
    ,m_gpuQuery(nullptr)
    ,m_gpuInitialized(false)
{
    //CPUの論理プロセッサ数を取得する
	SYSTEM_INFO systemInfo{};
	GetSystemInfo(&systemInfo);
	m_cpuProcessorCount = systemInfo.dwNumberOfProcessors > 0 ? systemInfo.dwNumberOfProcessors : 1;
}

Scene::~Scene()
{
	//開いているGPUクエリを閉じる
    if (m_gpuQuery != nullptr)
    {
        PdhCloseQuery(m_gpuQuery);
        m_gpuQuery = nullptr;
    }
}

//現在のプロセスにおけるCPU使用率を返す
double Scene::getProcessCPUPercent()
{
    FILETIME creationTime{};
	FILETIME exitTime{};
	FILETIME kernelTime{};
	FILETIME userTime{};

	//プロセスのカーネル時間（OS内部処理時間）とユーザー時間（処理時間）を取得する
	if (!GetProcessTimes(GetCurrentProcess(), &creationTime, &exitTime, &kernelTime, &userTime))
	{
		//取得に失敗した場合は0を返す
		return 0.0;
	}
    
    //プロセスがCPUを占有していた合計時間
    const ULONGLONG currentProcessTime = fileTimeToUInt64(kernelTime) + fileTimeToUInt64(userTime);

    //現実世界の実時間を取得する
    FILETIME currentWallFileTime{};
    GetSystemTimeAsFileTime(&currentWallFileTime);
    const ULONGLONG currentWallTime = fileTimeToUInt64(currentWallFileTime);

	//初回サンプリング時は差分計算ができないので、前回値を更新して0を返す
    if (!m_cpuInitialized)
    {
        m_cpuPreviousProcessTime = currentProcessTime;
        m_cpuPreviousWallTime = currentWallTime;
        m_cpuInitialized = true;

        return 0.0;
    }

    //前回のフレームからの差分時間を計算する
    const ULONGLONG processDifference = currentProcessTime - m_cpuPreviousProcessTime;
    const ULONGLONG wallDifference = currentWallTime - m_cpuPreviousWallTime;

	//次の計算用に今回の値を保存しておく
    m_cpuPreviousProcessTime = currentProcessTime;
    m_cpuPreviousWallTime = currentWallTime;

	//経過時間が小さすぎる場合は0を返す
    if (wallDifference == 0)
    {
        return 0.0;
    }

	//CPUの使用率
    double usage = static_cast<double>(processDifference) / static_cast<double>(wallDifference);

	//全コア合計使用率から、論理コア数で割って正規化
    usage /= static_cast<double>(m_cpuProcessorCount);
    usage *= 100.0;

	//使用率が0未満や100を超える場合は補正する
    if (usage < 0.0)
    {
        usage = 0.0;
    }
    else if (usage > 100.0)
    {
        usage = 100.0;
    }

    return usage;
}

//現在のプロセスにおけるGPUエンジンの使用率を返す
double Scene::getProcessGPUPercent()
{
	//初期化していない、初期化失敗の場合は0を返す
    if (!m_gpuInitialized || m_gpuQuery == nullptr)
    {
        return 0.0;
    }

    //PDHカウンタの最新値を取得
    if (PdhCollectQueryData(m_gpuQuery) != ERROR_SUCCESS)
    {
        return 0.0;
    }

    double maximumUsage = 0.0;

	//プロセスに割り当てられたGPUエンジンの使用率をすべて取得して、最大値を返す
    for (const CounterEntry& entry : m_gpuCounters)
    {
        PDH_FMT_COUNTERVALUE value{};

        const PDH_STATUS status = PdhGetFormattedCounterValue(
            entry.counter,
            PDH_FMT_DOUBLE,
            nullptr, 
            &value
        );

        if (status != ERROR_SUCCESS) continue;

        //PDHカウンタの取得に失敗した場合はスキップする
        if (value.CStatus != PDH_CSTATUS_VALID_DATA && value.CStatus != PDH_CSTATUS_NEW_DATA) continue;

        maximumUsage = (std::max)(maximumUsage, value.doubleValue);
    }

    //0～100％の範囲に収まるように補正する
    return (std::clamp)(maximumUsage, 0.0, 100.0);
}

//現在のプロセスのメモリ使用量（MB）を返す
double Scene::getProcessMemoryMB()
{
	//現在のプロセスのメモリ使用量を取得
    PROCESS_MEMORY_COUNTERS memoryInfo{};
	
    //構造体のサイズを設定
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &memoryInfo, sizeof(memoryInfo)))
    {
		//取得に失敗した場合は0を返す
        return 0.0;
    }
    
	//メモリ使用量をMB単位に変換して返す
	return static_cast<double>(memoryInfo.WorkingSetSize) / (1024.0 * 1024.0);
}

//FILETIME型の時間を64ビット符号なし整数に変換した値を返す
ULONGLONG Scene::fileTimeToUInt64(const FILETIME& time)
{
	ULARGE_INTEGER value{};
	value.LowPart = time.dwLowDateTime;
	value.HighPart = time.dwHighDateTime;

	return value.QuadPart;
}

//true : GPUカウントの初期化成功
//false : GPUカウントの初期化失敗
bool Scene::gpuInitialize()
{
	//すでに初期化済みの場合は何もしない
    if (m_gpuInitialized) return true;
        
	//新しいPDHクエリを作成する
    if (PdhOpenQueryW(nullptr, 0, &m_gpuQuery) != ERROR_SUCCESS) return false;

    DWORD bufferSize = 0;

    //必要なバッファサイズの取得
    PDH_STATUS status = PdhExpandWildCardPathW(
        nullptr,
        L"\\GPU Engine(*)\\Utilization Percentage", 
        nullptr,
        &bufferSize,
        0
    );

    if (status != PDH_MORE_DATA || bufferSize == 0)
    {
        PdhCloseQuery(m_gpuQuery);
        m_gpuQuery = nullptr;
        return false;
    }

    //取得したサイズでバッファを確保し、全パス文字列を取得
    std::vector<wchar_t> pathBuffer(bufferSize);

    status = PdhExpandWildCardPathW(
        nullptr,
        L"\\GPU Engine(*)\\Utilization Percentage", 
        pathBuffer.data(),
        &bufferSize, 0
    );

    if (status != ERROR_SUCCESS)
    {
        PdhCloseQuery(m_gpuQuery);
        m_gpuQuery = nullptr;
        return false;
    }

    //プロセスのPIDを生成して、フィルタリング文字列を用意
    const DWORD processId = GetCurrentProcessId();
    const std::wstring pidText = L"pid_" + std::to_wstring(processId) + L"_";
    const std::wstring lowerPidText = toLower(pidText);

    //MULTI_SZを順番に読む
    const wchar_t* currentPath = pathBuffer.data();

    while (*currentPath != L'\0')
    {
        const std::wstring path = currentPath;
        const std::wstring lowerPath = toLower(path);

        //現在のゲームプロセスに属するGPUカウンターだけ追加
        if (lowerPath.find(lowerPidText) != std::wstring::npos)
        {
            PDH_HCOUNTER counter = nullptr;

            if (PdhAddCounterW(m_gpuQuery, path.c_str(), 0, &counter) == ERROR_SUCCESS)
            {
                m_gpuCounters.push_back({ counter });
            }
        }

        //次の文字列の先頭へポインタを進める
        currentPath += path.length() + 1;
    }
    
    //プロセスに関連するGPUカウンタが1つも見つからない場合は、クエリを閉じる
    if (m_gpuCounters.empty())
    {
        PdhCloseQuery(m_gpuQuery);
        m_gpuQuery = nullptr;
        return false;
    }

    //使用率系カウンターは差分計算に複数回の収集が必要
    PdhCollectQueryData(m_gpuQuery);

    m_gpuInitialized = true;
    return true;
}
