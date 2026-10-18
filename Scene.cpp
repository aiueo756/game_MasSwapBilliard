#include "Scene.h"
#include "Game.h"

#include <pdhmsg.h>

#include <algorithm>
#include <cwctype>

#pragma comment(lib,"Pdh.lib")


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
	SYSTEM_INFO systemInfo{};
	GetSystemInfo(&systemInfo);

	m_cpuProcessorCount = systemInfo.dwNumberOfProcessors > 0 ? systemInfo.dwNumberOfProcessors : 1;

}

Scene::~Scene()
{
    if (m_gpuQuery != nullptr)
    {
        PdhCloseQuery(m_gpuQuery);
        m_gpuQuery = nullptr;
    }
}

double Scene::getProcessCPUPercent()
{
    FILETIME creationTime{};
	FILETIME exitTime{};
	FILETIME kernelTime{};
	FILETIME userTime{};

	if (!GetProcessTimes(GetCurrentProcess(), &creationTime, &exitTime, &kernelTime, &userTime))
	{
		return 0.0;
	}

    const ULONGLONG currentProcessTime = fileTimeToUInt64(kernelTime) + fileTimeToUInt64(userTime);

    FILETIME currentWallFileTime{};
    GetSystemTimeAsFileTime(&currentWallFileTime);

    const ULONGLONG currentWallTime = fileTimeToUInt64(currentWallFileTime);

    if (!m_cpuInitialized)
    {
        m_cpuPreviousProcessTime = currentProcessTime;
        m_cpuPreviousWallTime = currentWallTime;
        m_cpuInitialized = true;

        return 0.0;
    }

    const ULONGLONG processDifference = currentProcessTime - m_cpuPreviousProcessTime;

    const ULONGLONG wallDifference = currentWallTime - m_cpuPreviousWallTime;

    m_cpuPreviousProcessTime = currentProcessTime;
    m_cpuPreviousWallTime = currentWallTime;

    if (wallDifference == 0)
    {
        return 0.0;
    }

    double usage = static_cast<double>(processDifference) / static_cast<double>(wallDifference);

    usage /= static_cast<double>(m_cpuProcessorCount);
    usage *= 100.0;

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

double Scene::getProcessGPUPercent()
{
    if (!m_gpuInitialized || m_gpuQuery == nullptr)
    {
        return 0.0;
    }

    if (PdhCollectQueryData(m_gpuQuery) != ERROR_SUCCESS)
    {
        return 0.0;
    }

    double maximumUsage = 0.0;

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

        if (value.CStatus != PDH_CSTATUS_VALID_DATA && value.CStatus != PDH_CSTATUS_NEW_DATA) continue;

        maximumUsage = (std::max)(maximumUsage, value.doubleValue);
    }

    return (std::clamp)(maximumUsage, 0.0, 100.0);
}


ULONGLONG Scene::fileTimeToUInt64(const FILETIME& time)
{
	ULARGE_INTEGER value{};
	value.LowPart = time.dwLowDateTime;
	value.HighPart = time.dwHighDateTime;

	return value.QuadPart;
}

bool Scene::gpuInitialize()
{
    if (m_gpuInitialized) return true;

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

        currentPath += path.length() + 1;
    }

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
