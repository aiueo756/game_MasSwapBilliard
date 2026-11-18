#include "Game.h"	
#include <Windows.h>
#include <memory>

//関数のプロトタイプ宣言
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

//グローバル変数
namespace
{
	//ウィンドウのクラス名とタイトル
	const wchar_t* WinClassName = L"Billiard";
	const wchar_t* WinGameName = L"MasSwap Billiard";

	//ウィンドウの幅と高さ
	constexpr UINT WinWidth =  480;
	constexpr UINT WinHeight = 740;

	//ゲームデータ
	std::unique_ptr<Game> game;
}
int WINAPI wWinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPWSTR IpCmdLine,
	_In_ int nCmdShow
)
{
	//ウィンドウに関するあらゆる処理の前にDPIスケーリングを無効化する
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	//ウィンドウの登録と生成
	//ウィンドウクラス構造体の設定
	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(WNDCLASSEXW);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hIcon = LoadIconW(nullptr, L"IDI_ICON");
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.lpszClassName = WinClassName;
	wc.hIconSm = LoadIconW(nullptr, L"IDI_ICON");

	//ウィンドウクラスの登録
	if (!RegisterClassExW(&wc))return 1;
	//ウィンドウの生成と表示
	RECT rc = {};
	rc.right = (LONG)WinWidth;
	rc.bottom = (LONG)WinHeight;
	HWND hwnd;
	DWORD style = WS_OVERLAPPED | WS_SYSMENU | WS_DLGFRAME | WS_MINIMIZEBOX;
	AdjustWindowRect(
		&rc,
		WS_OVERLAPPEDWINDOW | style, FALSE
	);
	hwnd = CreateWindowExW(
		0,
		WinClassName, 
		WinGameName, 
		WS_OVERLAPPED | style,
		CW_USEDEFAULT, 
		CW_USEDEFAULT, 
		rc.right - rc.left,
		rc.bottom - rc.top,
		nullptr,
		nullptr,
		hInstance, 
		nullptr
	);
	if (!hwnd) return 1;

	ShowWindow(hwnd, SW_SHOWNORMAL);

	//初期化
	{
		//ゲームの初期化
		game = std::make_unique<Game>();
		game->initialize(hwnd, WinWidth, WinHeight);
	}
	//メッセージループ
	MSG msg = {};
	while (true)
	{
		if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		if (msg.message == WM_QUIT) break;

		//ToDo(ゲームループ処理)
		if (!game->loop())
		{
			DestroyWindow(hwnd);
		}
	}

	//ウィンドウの登録を解除
	UnregisterClassW(wc.lpszClassName, wc.hInstance);
	return 0;
}

//ウィンドウプロシージャ
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_KEYDOWN:
		break;

	default:
		break;
	}

	return DefWindowProcW(hwnd, msg, wparam, lparam);
}