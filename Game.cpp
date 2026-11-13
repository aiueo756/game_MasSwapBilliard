#include "Game.h"
#include "TitleScene.h"
#include "BilliardScene.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>

const float Game::FrameRate = 120.0f;
const float Game::MaxDeltaTime = 0.05f;

Game::Game()
	: m_hwnd(nullptr)
	, m_width(0)
	, m_height(0)
	, m_backBuffer(nullptr)
	, m_backBufferDC(nullptr)
	, m_backColor(RGB(255, 255, 255))
	, m_startTime{}
	, m_endTime{}
	, m_freqTime{}
	, m_gdiplusToken{}
	, m_keyboard{}
	, m_mouse{}
	, m_scene(nullptr)
	, m_imageCache{}
	, m_hasRequestedScene(false)
	, m_requestedScene(SceneId::None)
	, m_graphics(nullptr)
{
	//Gdiplusを起動する
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, nullptr);

	//Gdiplusを起動後にフォントコレクションを生成
	m_fontCollection = std::make_unique<Gdiplus::PrivateFontCollection>();
}

Game::~Game()
{
	//GraphicsオブジェクトをGdiplusShutdown前に破棄
	m_graphics.reset();

	//フォントコレクションをGdiplusShutdown前に破棄
	m_fontCollection.reset();

	//シーンの解放
	if (m_scene.get() != nullptr)
	{
		m_scene.reset();
	}
	//バックバッファの解放
	if (m_backBufferDC)
	{
		DeleteDC(m_backBufferDC);
		m_backBufferDC = nullptr;
	}
	if (m_backBuffer)
	{
		DeleteObject(m_backBuffer);
		m_backBuffer = nullptr;
	}
	//解放できてない画像を解放
	for (auto it = m_imageCache.begin(); it != m_imageCache.end(); ++it)
	{
		releaseImage(it->second);
	}
	m_imageCache.clear();


	if (m_gdiplusToken)
	{
		Gdiplus::GdiplusShutdown(m_gdiplusToken);
		m_gdiplusToken = 0;
	}
}

void Game::initialize(HWND hwnd, int width, int height)
{
	if (width <= 0 || height <= 0)throw std::exception();

	m_hwnd = hwnd;
	m_width = width;
	m_height = height;

	{
		//バックバッファの初期化
		HDC hdc = GetDC(hwnd);
		m_backBuffer = CreateCompatibleBitmap(hdc, m_width, m_height);
		m_backBufferDC = CreateCompatibleDC(hdc);
		SelectObject(m_backBufferDC, m_backBuffer);
		ReleaseDC(hwnd, hdc);

		//バックバッファDCを対象にしたGraphicsインスタンスを生成
		m_graphics = std::make_unique<Gdiplus::Graphics>(m_backBufferDC);
	}
	//時間計測の初期化
	QueryPerformanceFrequency(&m_freqTime);
	QueryPerformanceCounter(&m_startTime);

	//キーボードの初期化
	m_keyboard.initialize(m_hwnd);

	//マウスの初期化
	m_mouse.initialize(m_hwnd);

	//シーンの初期化
	m_scene = std::make_unique<TitleScene>(this);

	//ステージデータを読み込む
	if (!loadSaveData(L"src\\savedata.csv"))
	{
		OutputDebugStringW(L"[INFO] セーブデータが見つかりません。新規データとして開始します。\n");
	}
}

//true : ゲームが進行中
//false : ゲームが進行していない
bool Game::loop()
{
	float deltaTime = 0.0f;
	if (tick(deltaTime))
	{
		input();
		update(deltaTime);
		if (m_scene ->isRunning() == false) return false;
		draw();
	}

	return m_scene->isRunning();
}

void Game::input()
{
	//キーボードの入力を受け取る処理
	m_keyboard.input();
	//マウスの入力を受け取る処理
	m_mouse.input();
}

void Game::update(float deltaTime)
{
	//ゲームの更新処理
	m_scene->update(deltaTime);

	//ゲームの更新処理が終わってから、シーン遷移をする
	if(m_hasRequestedScene)
	{
		//読み込んだ画像データをすべて解放する
		m_imageCache.clear();

		//読み込んだフォントデータをすべて解放する
		m_fontCollection = std::make_unique<Gdiplus::PrivateFontCollection>();

		//新しいシーンを作成する
		m_scene = createScene(m_requestedScene);
		m_hasRequestedScene = false;	

		//新しいシーンで予約された処理を実行する
		if (m_onSceneInit)
		{
			m_onSceneInit(m_scene.get());

			//実行し終わったら空にする
			m_onSceneInit = nullptr;
		}
	}
}

void Game::draw()
{
	//バックバッファをすべて削除する
	clear();

	//バックバッファにゲーム画面を描画
	m_scene->draw();

	//バックバッファを表画面に転送する
	flip();
}

void Game::clear()
{
	HBRUSH backBrush = CreateSolidBrush(m_backColor);
	HBRUSH oldBrush = (HBRUSH)SelectObject(m_backBufferDC, backBrush);
	PatBlt(m_backBufferDC, 0, 0, m_width, m_height, PATCOPY);
	SelectObject(m_backBufferDC, oldBrush);
	DeleteObject(backBrush);
}

void Game::flip()
{
	HDC hdc = GetDC(m_hwnd);
	BitBlt(hdc, 0, 0, m_width, m_height, m_backBufferDC, 0,0, SRCCOPY);
	ReleaseDC(m_hwnd, hdc);
}

void Game::drawLine(
	const Vector2d& start, 
	const Vector2d& end, 
	const COLORREF& color,
	int width,
	bool AntiAlius
)
{
	if (!m_graphics) return;

	//アンチエイリアスを有効化（境界のギザギザを滑らかにする）
	m_graphics->SetSmoothingMode(AntiAlius ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);

	//COLORREFから GdiplusのColor (ARGB) を作成（不透明度255）
	Gdiplus::Color gdiColor(255, GetRValue(color), GetGValue(color), GetBValue(color));

	//Gdiplusペンを生成（太さを float で指定可能）
	Gdiplus::Pen pen(gdiColor, static_cast<Gdiplus::REAL>(width));

	//端点を丸くして線の継ぎ目や端のトゲを消す
	pen.SetStartCap(Gdiplus::LineCapRound);
	pen.SetEndCap(Gdiplus::LineCapRound);

	//浮動小数点数（float）のまま滑らかに描画
	m_graphics->DrawLine(
		&pen,
		static_cast<Gdiplus::REAL>(start.x),
		static_cast<Gdiplus::REAL>(start.y),
		static_cast<Gdiplus::REAL>(end.x),
		static_cast<Gdiplus::REAL>(end.y)
	);
}

void Game::drawCircle(
	const Circle& c, 
	const COLORREF& fillColor, int fillAlpha,
	const COLORREF& penColor, int penAlpha,
	int penWidth,
	bool isAntiAlias
)
{
	if (!m_graphics) return;
	if (c.radius <= 0.0f) return;

	//引数に応じてアンチエイリアスを切り替え
	m_graphics->SetSmoothingMode(isAntiAlias ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);

	//外接矩形の計算（float 精度）
	Gdiplus::REAL x = static_cast<Gdiplus::REAL>(c.pos.x - c.radius);
	Gdiplus::REAL y = static_cast<Gdiplus::REAL>(c.pos.y - c.radius);
	Gdiplus::REAL diameter = static_cast<Gdiplus::REAL>(c.radius * 2.0f);

	//中身の塗りつぶし
	if (fillAlpha > 0)
	{
		Gdiplus::Color brushColor(
			static_cast<BYTE>(std::clamp(fillAlpha, 0, 255)),
			GetRValue(fillColor),
			GetGValue(fillColor),
			GetBValue(fillColor)
		);
		Gdiplus::SolidBrush brush(brushColor);
		m_graphics->FillEllipse(&brush, x, y, diameter, diameter);
	}

	//枠線の描画
	if (penAlpha > 0 && penWidth > 0.0f)
	{
		Gdiplus::Color lineColor(
			static_cast<BYTE>(std::clamp(penAlpha, 0, 255)),
			GetRValue(penColor),
			GetGValue(penColor),
			GetBValue(penColor)
		);
		Gdiplus::Pen pen(lineColor, penWidth);
		m_graphics->DrawEllipse(&pen, x, y, diameter, diameter);
	}
}

void Game::drawCircleRotate(
	const Circle& c, 
	const COLORREF& fillColor, int fillAlpha,
	const COLORREF& penColor, int penAlpha, 
	int penWidth, 
	const Vector2d& pivot, 
	float angleDeg
)
{
	if (!m_graphics) return;
	if (c.radius <= 0.0f) return;

	m_graphics->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

	//現在のグラフィックス状態を保存
	const Gdiplus::GraphicsState state = m_graphics->Save();

	//pivot座標を原点に移動
	m_graphics->TranslateTransform(
		static_cast<Gdiplus::REAL>(-pivot.x), 
		static_cast<Gdiplus::REAL>(-pivot.y), 
		Gdiplus::MatrixOrderAppend
	);
	//pivotを中心に回転した座標に更新
	m_graphics->RotateTransform(
		static_cast<Gdiplus::REAL>(angleDeg), 
		Gdiplus::MatrixOrderAppend
	);
	//pivot座標を元の位置に復元
	m_graphics->TranslateTransform(
		static_cast<Gdiplus::REAL>(pivot.x), 
		static_cast<Gdiplus::REAL>(pivot.y),
		Gdiplus::MatrixOrderAppend
	);

	//外接矩形の計算（浮動小数点数）
	Gdiplus::REAL x = static_cast<Gdiplus::REAL>(c.pos.x - c.radius);
	Gdiplus::REAL y = static_cast<Gdiplus::REAL>(c.pos.y - c.radius);
	Gdiplus::REAL diameter = static_cast<Gdiplus::REAL>(c.radius * 2.0f);

	//中身の塗りつぶし
	if (fillAlpha > 0)
	{
		Gdiplus::Color brushColor(
			static_cast<BYTE>(std::clamp(fillAlpha, 0, 255)),
			GetRValue(fillColor),
			GetGValue(fillColor),
			GetBValue(fillColor)
		);
		Gdiplus::SolidBrush brush(brushColor);
		m_graphics->FillEllipse(&brush, x, y, diameter, diameter);
	}

	//枠線の描画
	if (penAlpha > 0 && penWidth > 0)
	{
		Gdiplus::Color lineColor(
			static_cast<BYTE>(std::clamp(penAlpha, 0, 255)),
			GetRValue(penColor),
			GetGValue(penColor),
			GetBValue(penColor)
		);
		Gdiplus::Pen pen(lineColor, static_cast<Gdiplus::REAL>(penWidth));
		m_graphics->DrawEllipse(&pen, x, y, diameter, diameter);
	}

	//状態を復元（他の描画への影響を遮断）
	m_graphics->Restore(state);
}

//true : 目標フレームレートに到達した
//false : 目標フレームレートに到達していない
bool Game::tick(float& deltaTime)
{
	QueryPerformanceCounter(&m_endTime);
	//時間が全く経っていない場合はスキップ
	if (m_endTime.QuadPart - m_startTime.QuadPart == 0) return false;

	//前フレームからの経過時間（秒）を計算
	deltaTime = (float)(m_endTime.QuadPart - m_startTime.QuadPart) / (float)m_freqTime.QuadPart;
	
	//目標フレームレート未満ならスキップ
	if (deltaTime < (1.0f / (FrameRate + 1.0f))) return false;

	//計測基準時間を今回計測した時間に更新する
	m_startTime = m_endTime;

	//想定以上にdeltaTimeが上がるのを防ぐために上限でクランプする
	deltaTime = (deltaTime > MaxDeltaTime) ? MaxDeltaTime : deltaTime;
	
	return true;
}

void Game::drawString(const wchar_t* str, const Vector2d& pos, COLORREF color, int fsize)
{
	//座標を整数値に変換
	int x = (int)(std::round(pos.x));
	int y = (int)(std::round(pos.y));
	//文字列の長さを取得
	int len = (int)wcslen(str);

	//背景モードを変更するため、現在のモードを保存しておく
	int oldMode = GetBkMode(m_backBufferDC);
	SetBkMode(m_backBufferDC, TRANSPARENT);
	
	//テキスト色を変更するため、現在の色を保存しておく
	COLORREF oldColor = SetTextColor(m_backBufferDC, color);
	
	//指定サイズのデフォルトフォントを作成
	HFONT font = CreateFontW(
		fsize, 0, 0, 0,
		FW_NORMAL, FALSE, FALSE, 
		FALSE, SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS, 
		CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY, 
		FF_DONTCARE,
		nullptr
	);

	//作成したデフォルトフォントをDCに適応
	HFONT oldFont = (HFONT)SelectObject(m_backBufferDC, font);

	//文字列を描画
	TextOutW(m_backBufferDC, x, y, str, len);
	
	//描画後の状態を復元
	SelectObject(m_backBufferDC, oldFont);
	SetBkMode(m_backBufferDC, oldMode);
	SetTextColor(m_backBufferDC, oldColor);
	DeleteObject(font);
}

void Game::drawString(const wchar_t* str, int num, const Vector2d& pos, COLORREF color, int fsize)
{
	//毎フレームメモリ確保をさせないための静的バッファを用意
	static wchar_t buf[1024];

	//文字列を生成
	swprintf_s(buf, _countof(buf), str, num);

	//生成した文字列を描画
	drawString(buf, pos, color, fsize);
}

void Game::drawString(const wchar_t* str, double num, const Vector2d& pos, COLORREF color, int fsize)
{
	//毎フレームメモリ確保をさせないための静的バッファを用意
	static wchar_t buf[1024];
	
	//文字列に実数を埋め込む
	swprintf_s(buf, _countof(buf), str, num);

	//生成した文字列を描画
	drawString(buf, pos, color, fsize);
}

void Game::drawCustomString(
	const std::wstring& str,
	const Vector2d& pos, 
	int fontSize, const std::wstring& fontName,
	const COLORREF& fillColor, int fillAlpha, 
	const COLORREF& penColor, int penAlpha, 
	int penWidth, 
	bool isAntiAlias,
	bool isCenter
)
{
	if (!m_graphics) return;
	if (str.empty() || fontSize <= 0) return;

	//輪郭パス・線の滑らかさを設定
	m_graphics->SetSmoothingMode(isAntiAlias ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);

	//フォントファミリの取得
	const wchar_t* faceName = fontName.empty() ? L"Meiryo UI" : fontName.c_str();

	//コレクションからカスタムフォントを探す処理
	Gdiplus::FontFamily customFamily(faceName, m_fontCollection.get());
	Gdiplus::FontFamily systemFamily(faceName);

	const Gdiplus::FontFamily* targetFamily = nullptr;
	if (customFamily.GetLastStatus() == Gdiplus::Ok)
	{
		targetFamily = &customFamily;
	}
	else if (systemFamily.GetLastStatus() == Gdiplus::Ok)
	{
		targetFamily = &systemFamily;
	}
	else
	{
		targetFamily = Gdiplus::FontFamily::GenericSansSerif();
	}

	//不要な余白を排除したタイポグラフィフォーマット
	Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
	format.SetFormatFlags(Gdiplus::StringFormatFlagsNoClip | Gdiplus::StringFormatFlagsNoFitBlackBox);

	//中央揃えフラグが有効な場合、指定したposがテキストの中心になるようにする
	if (isCenter)
	{
		//水平方向を中央揃え
		format.SetAlignment(Gdiplus::StringAlignmentCenter);
		//垂直方向を中央揃え
		format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
	}

	//文字列パスを作成
	Gdiplus::GraphicsPath path;
	Gdiplus::PointF origin(
		static_cast<Gdiplus::REAL>(pos.x),
		static_cast<Gdiplus::REAL>(pos.y)
	);

	//パスに文字列の輪郭を追加
	path.AddString(
		str.c_str(),
		-1,
		targetFamily,
		Gdiplus::FontStyleRegular,
		static_cast<Gdiplus::REAL>(fontSize),
		origin,
		&format
	);

	//外枠（アウトライン）の描画
	if (penAlpha > 0 && penWidth > 0)
	{
		Gdiplus::Color strokeColor(
			static_cast<BYTE>(std::clamp(penAlpha, 0, 255)),
			GetRValue(penColor),
			GetGValue(penColor),
			GetBValue(penColor)
		);

		Gdiplus::Pen pen(strokeColor, static_cast<Gdiplus::REAL>(penWidth));
		//角を丸めてフチの継ぎ目を滑らかにする
		pen.SetLineJoin(Gdiplus::LineJoinRound);

		m_graphics->DrawPath(&pen, &path);
	}

	//中身（塗りつぶし）の描画
	if (fillAlpha > 0)
	{
		Gdiplus::Color brushColor(
			static_cast<BYTE>(std::clamp(fillAlpha, 0, 255)),
			GetRValue(fillColor),
			GetGValue(fillColor),
			GetBValue(fillColor)
		);

		Gdiplus::SolidBrush brush(brushColor);
		m_graphics->FillPath(&brush, &path);
	}
}

void Game::drawCustomString(
	const std::wstring& str, int num, 
	const Vector2d& pos, 
	int fontSize, const std::wstring& fontName,
	const COLORREF& fillColor, int fillAlpha,
	const COLORREF& penColor, int penAlpha,
	int penWidth, 
	bool isAntiAlias,
	bool isCenter
)
{
	//フォーマット用のバッファを用意（最大256文字）
	wchar_t buffer[256];

	//strをフォーマット文字列として、num を組み込む (例: L"Score: %d" -> L"Score: 100")
	swprintf_s(buffer, 256, str.c_str(), num);

	//作成済みの drawCustomString (文字列単体の関数) を呼び出して描画処理を任せる
	drawCustomString(
		std::wstring(buffer), 
		pos, 
		fontSize, fontName, 
		fillColor, fillAlpha, 
		penColor, penAlpha, penWidth,
		isAntiAlias, isCenter
	);
}


void Game::drawRectRotate(
	Box rect, 
	const COLORREF& fillColor, int fillAlpha,
	const COLORREF& penColor, int penAlpha, 
	int penWidth, 
	bool isAntiAlias,
	const Vector2d& pivot, 
	float angleDeg
)
{
	if (!m_graphics) return;
	if (rect.width <= 0.0f || rect.height <= 0.0f) return;

	//アンチエイリアス設定
	m_graphics->SetSmoothingMode(isAntiAlias ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);

	//現在の座標変換状態を退避
	const Gdiplus::GraphicsState state = m_graphics->Save();

	//pivot座標を原点に移動
	m_graphics->TranslateTransform(
		static_cast<Gdiplus::REAL>(-pivot.x),
		static_cast<Gdiplus::REAL>(-pivot.y),
		Gdiplus::MatrixOrderAppend
	);
	//pivotを中心に回転した座標に更新
	m_graphics->RotateTransform(
		static_cast<Gdiplus::REAL>(angleDeg),
		Gdiplus::MatrixOrderAppend
	);
	//pivot座標を元の位置に復元
	m_graphics->TranslateTransform(
		static_cast<Gdiplus::REAL>(pivot.x), 
		static_cast<Gdiplus::REAL>(pivot.y), 
		Gdiplus::MatrixOrderAppend
	);

	//浮動小数点座標
	Gdiplus::REAL x = static_cast<Gdiplus::REAL>(rect.pos.x);
	Gdiplus::REAL y = static_cast<Gdiplus::REAL>(rect.pos.y);
	Gdiplus::REAL w = static_cast<Gdiplus::REAL>(rect.width);
	Gdiplus::REAL h = static_cast<Gdiplus::REAL>(rect.height);

	//中身の塗りつぶし
	if (fillAlpha > 0)
	{
		Gdiplus::Color brushColor(
			static_cast<BYTE>(std::clamp(fillAlpha, 0, 255)),
			GetRValue(fillColor),
			GetGValue(fillColor),
			GetBValue(fillColor)
		);
		Gdiplus::SolidBrush brush(brushColor);
		m_graphics->FillRectangle(&brush, x, y, w, h);
	}

	//枠線の描画
	if (penAlpha > 0 && penWidth > 0.0f)
	{
		Gdiplus::Color lineColor(
			static_cast<BYTE>(std::clamp(penAlpha, 0, 255)),
			GetRValue(penColor),
			GetGValue(penColor),
			GetBValue(penColor)
		);
		Gdiplus::Pen pen(lineColor, penWidth);
		pen.SetAlignment(Gdiplus::PenAlignmentInset);

		m_graphics->DrawRectangle(&pen, x, y, w, h);
	}

	//描画状態を復元（他描画への回転影響を防止）
	m_graphics->Restore(state);
}

void Game::drawRect(
	Box rect, 
	const COLORREF& fillColor, int fillAlpha,
	const COLORREF& penColor, int penAlpha,
	int penWidth,
	bool isAntiAlias
)
{
	if (!m_graphics) return;
	if (rect.width <= 0.0f || rect.height <= 0.0f) return;

	//アンチエイリアス設定の切り替え
	m_graphics->SetSmoothingMode(isAntiAlias ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);

	//浮動小数点座標
	Gdiplus::REAL x = static_cast<Gdiplus::REAL>(rect.pos.x);
	Gdiplus::REAL y = static_cast<Gdiplus::REAL>(rect.pos.y);
	Gdiplus::REAL w = static_cast<Gdiplus::REAL>(rect.width);
	Gdiplus::REAL h = static_cast<Gdiplus::REAL>(rect.height);

	//中身の塗りつぶし
	if (fillAlpha > 0)
	{
		Gdiplus::Color brushColor(
			static_cast<BYTE>(std::clamp(fillAlpha, 0, 255)),
			GetRValue(fillColor),
			GetGValue(fillColor),
			GetBValue(fillColor)
		);
		Gdiplus::SolidBrush brush(brushColor);
		m_graphics->FillRectangle(&brush, x, y, w, h);
	}

	//枠線の描画
	if (penAlpha > 0 && penWidth > 0.0f)
	{
		Gdiplus::Color lineColor(
			static_cast<BYTE>(std::clamp(penAlpha, 0, 255)),
			GetRValue(penColor),
			GetGValue(penColor),
			GetBValue(penColor)
		);
		Gdiplus::Pen pen(lineColor, penWidth);

		//枠線を矩形の内側に揃えたい場合は位置補正
		//デフォルトのPenAlignmentCenterだと線の太さの半分が外側にはみ出すため、
		//枠内にきっちり収めたい場合はInsetを設定
		pen.SetAlignment(Gdiplus::PenAlignmentInset);

		m_graphics->DrawRectangle(&pen, x, y, w, h);
	}
}

void Game::drawTriangleRotate(
	Vector2d pos, float w, float h, 
	COLORREF fillColor,
	COLORREF penColor,
	float angleDegrees,
	Vector2d pivot
)
{
	//ブラシ作成
	HBRUSH triBrush = CreateSolidBrush(fillColor);
	HBRUSH oldBrush = (HBRUSH)SelectObject(m_backBufferDC, triBrush);

	//ペン作成
	HPEN triPen = CreatePen(PS_SOLID, 1, penColor);
	HPEN oldPen = (HPEN)SelectObject(m_backBufferDC, triPen);

	//座標変換有効
	SetGraphicsMode(m_backBufferDC, GM_ADVANCED);

	//ラジアン変換
	float rad = deg2rad(angleDegrees);

	//回転行列
	XFORM xform;
	xform.eM11 = cosf(rad);
	xform.eM12 = sinf(rad);
	xform.eM21 = -sinf(rad);
	xform.eM22 = cosf(rad);

	//pivot中心回転
	xform.eDx =	pivot.x - pivot.x * xform.eM11 - pivot.y * xform.eM21;
	xform.eDy = pivot.y - pivot.x * xform.eM12 - pivot.y * xform.eM22;

	//適用
	SetWorldTransform(m_backBufferDC, &xform);

	//三角形頂点
	POINT points[3];
	points[0].x = (LONG)pos.x;
	points[0].y = (LONG)pos.y;
	points[1].x = (LONG)(pos.x + w);
	points[1].y = (LONG)pos.y;
	points[2].x = (LONG)(pos.x + h / 2);
	points[2].y = (LONG)(pos.y - w);

	//描画
	Polygon(m_backBufferDC, points, 3);

	//変換解除
	ModifyWorldTransform(m_backBufferDC, NULL, MWT_IDENTITY);

	//元に戻す
	SelectObject(m_backBufferDC, oldBrush);
	SelectObject(m_backBufferDC, oldPen);
	DeleteObject(triBrush);
	DeleteObject(triPen);
}

//true : 画像読み込み成功
//false : 画像読み込み失敗
bool Game::loadImage(const std::wstring& filePath, int& imgWidth, int& imgHeight)
{
	//キャッシュの中に画像データがあるか確認する
	auto it = m_imageCache.find(filePath);

	//キャッシュにある場合は、保存している画像サイズを返して終了
	if (it != m_imageCache.end())
	{
		//画像の縦幅、横幅のサイズを取得する
		imgWidth = it->second.width;
		imgHeight = it->second.height;

		return true;
	}

	//キャッシュにない場合は、ファイルパスから新しくビットマップを読み込む
	auto bmp = std::make_unique<Gdiplus::Bitmap>(filePath.c_str());
	
	//ビットマップの読み込みに失敗した場合はfalseを返す
	if (bmp->GetLastStatus() != Gdiplus::Ok) return false;

	//管理用構造体を作成し、画像サイズとビットマップの所有権を入れる
	GdiPlusImageData img;
	img.width = bmp->GetWidth();
	img.height = bmp->GetHeight();
	img.bitmap = std::move(bmp);

	//返す用の画像サイズもここで取得しておく
	imgWidth = img.width;
	imgHeight = img.height;

	//今後利用できるようにファイルパスをキーにしてキャッシュに保存する
	m_imageCache[filePath] = std::move(img);

	return true;
}

//true : 画像読み込み成功
//false : 画像読み込み失敗
bool Game::loadImage(const std::wstring& filePath)
{
	//画像サイズは必要ないので、ダミー変数を用意しておく
	int dummyW = 0;
	int dummyH = 0;

	// すでにある引数3つのloadImageを呼び出して、結果をそのまま返すだけ
	return loadImage(filePath, dummyW, dummyH);
}

void Game::releaseImage(GdiPlusImageData& imgData)
{
	//Gdiplusのビットマップリソースを解放する
	imgData.bitmap.reset();

	//保存していた画像サイズも0にする
	imgData.width = 0;
	imgData.height = 0;
}

void Game::releaseImage(const std::wstring& filePath)
{
	//キャッシュから画像データを探す
	auto it = m_imageCache.find(filePath);

	//見つかった場合は、画像データを解放してキャッシュから削除する
	if (it != m_imageCache.end())
	{
		m_imageCache.erase(it);
	}
}

//true : 正常に描画
//false : 描画失敗
bool Game::drawImage(
	const std::wstring& filePath,
	const Vector2d& pos, 
	const Vector2d& offset, 
	const Vector2d& size,
	InterpolationMode interpolationMode
)
{
	if (!m_graphics) return false;

	//キャッシュから画像データの取得
	auto it = m_imageCache.find(filePath);
	if (it == m_imageCache.end())
	{
		//キャッシュに画像データがない場合、自動で画像データをロードする
		//画像パスが間違っていたらfalseを返す
		if (!loadImage(filePath)) return false;
		
		//ロードしたら、もう一度探す
		it = m_imageCache.find(filePath);
	}

	if (it == m_imageCache.end() || !it->second.bitmap) return false;

	//画像サイズを取得
	const int imgW = it->second.width;
	const int imgH = it->second.height;

	//サイズ指定が0のとき、画像そのままのサイズを指定する
	const INT drawW = size.x <= 0.0f ? imgW : static_cast<INT>(std::round(size.x));
	const INT drawH = size.y <= 0.0f ? imgH : static_cast<INT>(std::round(size.y));

	//変更前の現在の設定を退避
	const Gdiplus::InterpolationMode oldInterpolationMode = m_graphics->GetInterpolationMode();
	const Gdiplus::PixelOffsetMode oldPixelOffsetMode = m_graphics->GetPixelOffsetMode();

	//この関数内専用の設定を適用
	switch (interpolationMode)
	{
	case InterpolationMode::NearestNeighbor:
		m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
		m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		break;

	case InterpolationMode::Bilinear:
		m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
		m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeDefault);
		break;

	case InterpolationMode::Bicubic:
		m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeBicubic);
		m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeDefault);
		break;

	case InterpolationMode::HighQualityBilinear:
		m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
		m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		break;

	case InterpolationMode::HighQualityBicubic:
		m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		break;

	default:
		m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
		m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		break;
	}
	
	//描画処理
	const INT drawX = static_cast<INT>(std::round(pos.x + offset.x));
	const INT drawY = static_cast<INT>(std::round(pos.y + offset.y));

	m_graphics->DrawImage(
		it->second.bitmap.get(),
		Gdiplus::Rect(drawX, drawY, drawW, drawH),
		0, 0, imgW, imgH,
		Gdiplus::UnitPixel
	);

	//関数を抜ける前に元の設定へ復元
	m_graphics->SetInterpolationMode(oldInterpolationMode);
	m_graphics->SetPixelOffsetMode(oldPixelOffsetMode);

	//正常に終了したらtrueを返す
	return true;
}

//true : 正常に描画
//false : 描画失敗
bool Game::drawImageWithTint(
	const std::wstring& filePath,
	const Vector2d& pos, 
	const Vector2d& size, 
	COLORREF color, 
	BYTE alpha
)
{
	if (!m_graphics) return false;

	//キャッシュから画像データの取得
	auto it = m_imageCache.find(filePath);
	if (it == m_imageCache.end())
	{
		// 未読み込みなら自動ロードする
		if (!loadImage(filePath)) return false;
		it = m_imageCache.find(filePath);
	}

	Gdiplus::Image* img = it->second.bitmap.get();
	if (!img) return false;

	//色とアルファ値を 0.0f ～ 1.0f の範囲に変換
	float r = GetRValue(color) / 255.0f;
	float g = GetGValue(color) / 255.0f;
	float b = GetBValue(color) / 255.0f;
	float a = alpha / 255.0f;

	//ColorMatrixの定義
	Gdiplus::ColorMatrix matrix = {
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, a,    0.0f,
		r,    g,    b,    0.0f, 1.0f
	};

	Gdiplus::ImageAttributes imgAttr;
	imgAttr.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);

	//描画先領域の設定
	Gdiplus::RectF destRect(
		static_cast<Gdiplus::REAL>(pos.x),
		static_cast<Gdiplus::REAL>(pos.y),
		static_cast<Gdiplus::REAL>(size.x),
		static_cast<Gdiplus::REAL>(size.y)
	);

	//フィルターを適用して描画
	Gdiplus::Status status = m_graphics->DrawImage(
		img,
		destRect,
		0, 0,
		static_cast<Gdiplus::REAL>(img->GetWidth()),
		static_cast<Gdiplus::REAL>(img->GetHeight()),
		Gdiplus::UnitPixel,
		&imgAttr
	);

	return (status == Gdiplus::Ok);
}

//true : 正常に描画
//false : 描画失敗
bool Game::drawImageAlpha(
	const std::wstring& filePath,
	const Vector2d& pos, 
	float alpha, 
	const Vector2d& size
)
{
	if (!m_graphics) return false;

	//キャッシュから画像データの取得
	auto it = m_imageCache.find(filePath);
	if (it == m_imageCache.end())
	{
		// 未読み込みなら自動ロードする
		if (!loadImage(filePath)) return false;
		it = m_imageCache.find(filePath);
	}

	Gdiplus::Image* img = it->second.bitmap.get();
	if (!img) return false;

	//アルファ値を 0.0f ～ 1.0f の範囲に変換
	float a = alpha / 255.0f;

	//ColorMatrixの定義 (RGBは1.0倍でそのまま、Alphaのみ a 倍する)
	Gdiplus::ColorMatrix matrix = {
		1.0f, 0.0f, 0.0f, 0.0f, 0.0f, //Rはそのまま
		0.0f, 1.0f, 0.0f, 0.0f, 0.0f, //Gはそのまま
		0.0f, 0.0f, 1.0f, 0.0f, 0.0f, //Bはそのまま
		0.0f, 0.0f, 0.0f, a,    0.0f, //アルファ値に係数(a)を掛ける
		0.0f, 0.0f, 0.0f, 0.0f, 1.0f
	};

	Gdiplus::ImageAttributes imgAttr;
	imgAttr.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);

	//描画サイズ（sizeが指定されていない場合は画像の元サイズを使用）
	float drawWidth = (size.x == 0.0f && size.y == 0.0f) ? static_cast<float>(img->GetWidth()) : size.x;
	float drawHeight = (size.x == 0.0f && size.y == 0.0f) ? static_cast<float>(img->GetHeight()) : size.y;

	//描画先領域の設定
	Gdiplus::RectF destRect(
		static_cast<Gdiplus::REAL>(pos.x),
		static_cast<Gdiplus::REAL>(pos.y),
		static_cast<Gdiplus::REAL>(drawWidth),
		static_cast<Gdiplus::REAL>(drawHeight)
	);

	//フィルターを適用して描画
	Gdiplus::Status status = m_graphics->DrawImage(
		img,
		destRect,
		0, 0,
		static_cast<Gdiplus::REAL>(img->GetWidth()),
		static_cast<Gdiplus::REAL>(img->GetHeight()),
		Gdiplus::UnitPixel,
		&imgAttr
	);

	return (status == Gdiplus::Ok);
}

//true : 正常に描画
//false : 描画失敗
bool Game::draw9SliceImage(const std::wstring& filePath, const Box& box, int cornerSize)
{
	if (!m_graphics) return false;

	//キャッシュから画像データを取得
	auto it = m_imageCache.find(filePath);
	if (it == m_imageCache.end())
	{
		if (!loadImage(filePath)) return false;
		it = m_imageCache.find(filePath);
	}

	if (it == m_imageCache.end() || !it->second.bitmap) return false;

	const int imgW = it->second.width;
	const int imgH = it->second.height;

	//描画先の座標とサイズ
	const INT dx = static_cast<INT>(std::round(box.pos.x));
	const INT dy = static_cast<INT>(std::round(box.pos.y));
	const INT dw = static_cast<INT>(std::round(box.width));
	const INT dh = static_cast<INT>(std::round(box.height));

	//切り取る角のサイズ
	const INT cw = cornerSize;
	const INT ch = cornerSize;

	//中央部のサイズ
	const INT sw_mid = imgW - cw * 2;
	const INT sh_mid = imgH - ch * 2;
	const INT dw_mid = dw - cw * 2;
	const INT dh_mid = dh - ch * 2;

	//もともとのGdiPlus設定を保存
	const Gdiplus::InterpolationMode oldInterpolationMode
		= m_graphics->GetInterpolationMode();
	const Gdiplus::PixelOffsetMode oldPixelOffsetMode
		= m_graphics->GetPixelOffsetMode();

	//隙間が内容にドットをくっきり描画する（ニアレストネイバー法）
	m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
	m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

	//9つの領域（sx,sy,sw,sh: 元画像の切り取り範囲 / dx,dy,dw,dh: 画面への描画範囲）
	struct Patch { INT sx, sy, sw, sh, dx, dy, dw, dh; };
	Patch patches[9] = {
		{ 0, 0, cw, ch,                      dx, dy, cw, ch },                               //左上
		{ cw, 0, sw_mid, ch,                 dx + cw, dy, dw_mid, ch },                      //上中央
		{ imgW - cw, 0, cw, ch,              dx + dw - cw, dy, cw, ch },                     //右上
		{ 0, ch, cw, sh_mid,                 dx, dy + ch, cw, dh_mid },                      //左中央
		{ cw, ch, sw_mid, sh_mid,            dx + cw, dy + ch, dw_mid, dh_mid },             //中央
		{ imgW - cw, ch, cw, sh_mid,         dx + dw - cw, dy + ch, cw, dh_mid },            //右中央
		{ 0, imgH - ch, cw, ch,              dx, dy + dh - ch, cw, ch },                     //左下
		{ cw, imgH - ch, sw_mid, ch,         dx + cw, dy + dh - ch, dw_mid, ch },            //下中央
		{ imgW - cw, imgH - ch, cw, ch,      dx + dw - cw, dy + dh - ch, cw, ch }            //右下
	};

	//9つのパーツを描画
	for (int i = 0; i < 9; ++i)
	{
		//描画幅や高さが0以下のパーツはスキップ（ボタンが小さすぎる場合のエラー回避）
		if (patches[i].dw <= 0 || patches[i].dh <= 0 || patches[i].sw <= 0 || patches[i].sh <= 0) continue;

		m_graphics->DrawImage(
			it->second.bitmap.get(),
			Gdiplus::Rect(patches[i].dx, patches[i].dy, patches[i].dw, patches[i].dh),
			patches[i].sx, patches[i].sy, patches[i].sw, patches[i].sh,
			Gdiplus::UnitPixel
		);
	}

	//関数を抜ける前に元の設定へ復元
	m_graphics->SetInterpolationMode(oldInterpolationMode);
	m_graphics->SetPixelOffsetMode(oldPixelOffsetMode);

	return true;
}

//true : 正常に描画
//false : 描画失敗
bool Game::draw9SliceImageWithTint(
	const std::wstring& filePath, 
	const Box& box,
	int cornerSize, 
	COLORREF tintColor, 
	BYTE alpha
)
{
	if (!m_graphics) return false;
	
	//キャッシュから画像データを探す
	auto it = m_imageCache.find(filePath);
	//キャッシュにない場合は自動でロードする
	if (it == m_imageCache.end())
	{
		//ロードに失敗した場合はfalseを返す
		if (!loadImage(filePath)) return false;
		//ロードしたら、もう一度探す
		it = m_imageCache.find(filePath);
	}
	
	//キャッシュにない、またはビットマップが無効な場合は描画失敗
	if (it == m_imageCache.end() || !it->second.bitmap) return false;

	//画像サイズを取得
	const int imgW = it->second.width;
	const int imgH = it->second.height;

	//描画先の座標とサイズを整数に変換
	const INT dx = static_cast<INT>(std::round(box.pos.x));
	const INT dy = static_cast<INT>(std::round(box.pos.y));
	const INT dw = static_cast<INT>(std::round(box.width));
	const INT dh = static_cast<INT>(std::round(box.height));
	const INT cw = cornerSize;
	const INT ch = cornerSize;

	//中央部のサイズを計算
	const INT sw_mid = imgW - cw * 2;
	const INT sh_mid = imgH - ch * 2;
	const INT dw_mid = dw - cw * 2;
	const INT dh_mid = dh - ch * 2;

	//色と透明度を適用するためのカラーマトリックスを設定
	float r = GetRValue(tintColor) / 255.0f;
	float g = GetGValue(tintColor) / 255.0f;
	float b = GetBValue(tintColor) / 255.0f;
	float a = alpha / 255.0f;

	//カラーマトリックスを作成
	Gdiplus::ColorMatrix colorMatrix = {
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 0.0f, a,    0.0f,  //元の画像の透明度に alpha を掛ける
		r,    g,    b,    0.0f, 1.0f   //色はtintColorで塗りつぶす
	};

	//ImageAttributesにカラーマトリックスを設定
	Gdiplus::ImageAttributes imageAttr;
	imageAttr.SetColorMatrix(&colorMatrix);

	//描画前の補間モードとピクセルオフセットモードを保存
	const Gdiplus::InterpolationMode oldInterpolationMode = m_graphics->GetInterpolationMode();
	const Gdiplus::PixelOffsetMode oldPixelOffsetMode = m_graphics->GetPixelOffsetMode();
	
	//描画時の補間モードとピクセルオフセットモードを設定
	m_graphics->SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
	m_graphics->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

	//9スライスの各パッチの情報を定義
	struct Patch { INT sx, sy, sw, sh, dx, dy, dw, dh; };
	Patch patches[9] = {
		{ 0, 0, cw, ch,                      dx, dy, cw, ch },
		{ cw, 0, sw_mid, ch,                 dx + cw, dy, dw_mid, ch },
		{ imgW - cw, 0, cw, ch,              dx + dw - cw, dy, cw, ch },
		{ 0, ch, cw, sh_mid,                 dx, dy + ch, cw, dh_mid },
		{ cw, ch, sw_mid, sh_mid,            dx + cw, dy + ch, dw_mid, dh_mid },
		{ imgW - cw, ch, cw, sh_mid,         dx + dw - cw, dy + ch, cw, dh_mid },
		{ 0, imgH - ch, cw, ch,              dx, dy + dh - ch, cw, ch },
		{ cw, imgH - ch, sw_mid, ch,         dx + cw, dy + dh - ch, dw_mid, ch },
		{ imgW - cw, imgH - ch, cw, ch,      dx + dw - cw, dy + dh - ch, cw, ch }
	};

	//9つのパッチを描画
	for (int i = 0; i < 9; ++i)
	{
		//描画幅や高さが0以下のパッチはスキップ（ボタンが小さすぎる場合のエラー回避）
		if (patches[i].dw <= 0 || patches[i].dh <= 0 || patches[i].sw <= 0 || patches[i].sh <= 0) continue;

		//ImageAttributesを適用して描画
		m_graphics->DrawImage(
			it->second.bitmap.get(),
			Gdiplus::Rect(patches[i].dx, patches[i].dy, patches[i].dw, patches[i].dh),
			patches[i].sx, patches[i].sy, patches[i].sw, patches[i].sh,
			Gdiplus::UnitPixel,
			&imageAttr
		);
	}

	//描画後に元の補間モードとピクセルオフセットモードを復元
	m_graphics->SetInterpolationMode(oldInterpolationMode);
	m_graphics->SetPixelOffsetMode(oldPixelOffsetMode);

	return true;
}

//true : フォント読み込み成功
//false : フォント読み込み失敗
bool Game::loadCustomFont(const std::wstring& fontFilePath)
{
	//フォントコレクションが有効な場合のみ追加処理を行う
	if (m_fontCollection)
	{
		//Gdiplus用のコレクションにフォントを追加
		Gdiplus::Status status = m_fontCollection->AddFontFile(fontFilePath.c_str());

		//追加に成功した場合はtrueを返す
		if (status == Gdiplus::Ok) return true;
	}

	return false;
}

//選択したボタンのインデックスを返す
int Game::updateButtons(
	std::vector<Button>& btns, 
	int& btnIndex, 
	class SoundActor& sound,
	const ButtonConfig& config
)
{
	if (btns.empty()) return -1;

	//今のボタンインデックスを保存
	int prevButtonIndex = btnIndex;
	bool isMouseHovering = false;
	int btnCount = (int)(btns.size());

	//指定されたキー配列のどれかが押されているか判定するラムダ式
	auto isKeyReleased = [&](const std::vector<BYTE>& keys) {
		for (BYTE k : keys)
		{
			//指定されたキーが押されたらtrueを返す
			if (m_keyboard.isReleased(k)) return true;
		}

		//指定されたキーが押されなかったらfalseを返す
		return false;
	};

	//キーボードによるインデックス操作
	int moveStep = 0;
	for (const auto& action : config.moveActions)
	{
		if (isKeyReleased(action.keys))
		{
			moveStep = action.indexStep;

			//1フレームに重なって移動させないためのガード
			break;
		}
	}

	if (moveStep != 0)
	{
		for (int i = 0; i < btnCount; ++i)
		{
			btnIndex += moveStep;

			btnIndex = (btnIndex % btnCount + btnCount) % btnCount;

			if (btns[btnIndex].isActive) break;
		}
	}

	//マウスによるインデックス操作
	for (int i = 0; i < btns.size(); ++i)
	{
		if(!btns[i].isActive) continue;

		if (detectPointToBoxCollision(m_mouse.getPos(), btns[i].box))
		{
			btnIndex = i;
			isMouseHovering = true;
			break;
		}
	}

	//カーソル移動のSE再生
	if (btnIndex != prevButtonIndex && !config.moveSE.empty())
	{
		sound.setSEVolume(config.moveSEVolume);
		sound.playSE(config.moveSE.c_str());
	}

	//ボタンの選択状態（見た目）を更新
	for (int i = 0; i < btnCount; ++i)
	{
		//選択中かつ、アクティブな場合のみtrueにする
		btns[i].isSelected = (i == btnIndex) && btns[i].isActive;
	}

	//決定処理
	if (isKeyReleased(config.decideKeys) || (m_mouse.isReleased(VK_LBUTTON) && isMouseHovering))
	{
		if (!config.decideSE.empty())
		{
			sound.setSEVolume(config.decideSEVolume);
			sound.playSE(config.decideSE.c_str());
		}
		return btnIndex;
	}

	return -1;
}

void Game::drawButton(Button& btn,bool is9Slice,int cornerSize)
{
	//画像または矩形の描画
	if (!btn.imgPath.empty())
	{
		Vector2d size(btn.box.width, btn.box.height);
		if (!is9Slice)
		{
			drawImage(btn.imgPath, btn.box.pos, ZeroVec2d, size);

			//ホバー状態なら、画像の上から半透明の矩形を被せて色を加算する
			if (btn.isSelected)
			{
				drawImageWithTint(btn.imgPath, btn.box.pos, size, btn.hoverColor, 120);
			}
		}
		else
		{
			//9スライス描画
			draw9SliceImage(btn.imgPath, btn.box, cornerSize);

			//ホバー状態なら、画像の上から半透明の矩形を被せて色を加算する
			if (btn.isSelected)
			{
				draw9SliceImageWithTint(btn.imgPath, btn.box, cornerSize, btn.hoverColor, 120);
			}
		}
	}
	else
	{
		COLORREF fillColor = btn.isSelected ? btn.hoverColor : btn.fillColor;
		drawRect(btn.box, fillColor, 255, btn.penColor, 255, 3, true);
	}

	//テキスト描画（message が空でない場合）
	if (!btn.text.message.empty())
	{
		if (!m_graphics) return;

		//輪郭パス・線の滑らかさを設定
		m_graphics->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

		//フォントファミリの取得（カスタムフォント箱を優先検索）
		const wchar_t* faceName = btn.text.fontName.empty() ? L"Meiryo UI" : btn.text.fontName.c_str();
		Gdiplus::FontFamily customFamily(faceName, m_fontCollection.get());
		Gdiplus::FontFamily systemFamily(faceName);

		const Gdiplus::FontFamily* targetFamily = nullptr;
		if (customFamily.GetLastStatus() == Gdiplus::Ok) targetFamily = &customFamily;
		else if (systemFamily.GetLastStatus() == Gdiplus::Ok) targetFamily = &systemFamily;
		else targetFamily = Gdiplus::FontFamily::GenericSansSerif();

		//ボタン用に上下左右の中央揃えのフォーマットを作成
		Gdiplus::StringFormat format;
		format.SetAlignment(Gdiplus::StringAlignmentCenter);     //左右の中央揃え
		format.SetLineAlignment(Gdiplus::StringAlignmentCenter); //上下の中央揃え

		//ボタンの矩形領域（この枠の中で中央揃えされる）
		Gdiplus::RectF layoutRect(
			static_cast<Gdiplus::REAL>(btn.box.pos.x),
			static_cast<Gdiplus::REAL>(btn.box.pos.y),
			static_cast<Gdiplus::REAL>(btn.box.width),
			static_cast<Gdiplus::REAL>(btn.box.height)
		);

		//文字列パスを作成
		Gdiplus::GraphicsPath path;
		path.AddString(
			btn.text.message.c_str(),
			-1,
			targetFamily,
			Gdiplus::FontStyleBold, //ボタンの文字なので太字を指定
			static_cast<Gdiplus::REAL>(btn.text.fontSize),
			layoutRect,
			&format
		);

		//外枠（アウトライン）の描画
		if (btn.text.penWidth > 0)
		{
			Gdiplus::Color strokeColor(
				255,
				GetRValue(btn.text.penColor),
				GetGValue(btn.text.penColor),
				GetBValue(btn.text.penColor)
			);

			Gdiplus::Pen pen(strokeColor, static_cast<Gdiplus::REAL>(btn.text.penWidth));
			//角を丸めてフチの継ぎ目を滑らかにする
			pen.SetLineJoin(Gdiplus::LineJoinRound);

			m_graphics->DrawPath(&pen, &path);
		}

		//中身（塗りつぶし）の描画
		Gdiplus::Color brushColor(
			255,
			GetRValue(btn.text.fillColor),
			GetGValue(btn.text.fillColor),
			GetBValue(btn.text.fillColor)
		);
		Gdiplus::SolidBrush brush(brushColor);
		m_graphics->FillPath(&brush, &path);
	}
}

void Game::drawButtons(Button* btns, int buttonNum,bool is9Slice,int cornerSize)
{
	int count = buttonNum;

	for (int i = 0; i < count; ++i)
	{
		if (!btns[i].isActive) continue;

		drawButton(btns[i],is9Slice,cornerSize);
	}
}

//true : セーブデータ読み込み成功
//false : セーブデータ読み込み失敗
bool Game::loadSaveData(const std::wstring& filePath)
{
	//ステージのクリア状況を初期化
	m_stageProgress.clear();

	std::ifstream file(filePath);

	//ファイルが存在しない場合は何もしない
	if (!file.is_open()) return false;

	//CSV形式で読み込む
	std::string line;
	while (std::getline(file, line))
	{
		std::stringstream ss(line);
		std::string tokenStage, tokenStar;

		if (std::getline(ss, tokenStage, ',') && std::getline(ss, tokenStar, ','))
		{
			int stageIndex = std::stoi(tokenStage);
			int starNum = std::stoi(tokenStar);
			m_stageProgress[stageIndex] = starNum;
		}
	}

	//読み込み成功したらtrueを返す
	return true;
}

void Game::saveStageProgress(const std::wstring& filePath,int stageIndex, int starNum)
{
	//ステージの記録を更新していなければ何もしない
	if (m_stageProgress[stageIndex] >= starNum) return;

	//新記録なら更新
	m_stageProgress[stageIndex] = starNum;

	//全ステージのクリア状況をファイルに上書き保存
	std::ofstream file(filePath);
	for (const auto& pair : m_stageProgress)
	{
		file << pair.first << "," << pair.second << "\n";
	}
}

//ステージのインデックスを返す
int Game::getStageNum(int stageIndex)const
{
	auto it = m_stageProgress.find(stageIndex); 
	if (it != m_stageProgress.end()) return it->second;

	//クリアしていない場合は0を返す
	return 0;
}

//シーンのスマートポインタを返す
std::unique_ptr<Scene> Game::createScene(SceneId sceneId)
{
	//新しいシーンを追加するなら、ここの分岐も増やす必要がある
	switch (sceneId)
	{
	case SceneId::TitleScene:
		return std::make_unique<TitleScene>(this);
		break;

	case SceneId::BilliardScene:
		return std::make_unique<BilliardScene>(this);
		break;

	default:
		break;
	}

	return nullptr;
}

void Game::requestScene(SceneId sceneId,std::function<void(Scene*)> onSceneInit)
{
	m_requestedScene = sceneId;
	m_onSceneInit = onSceneInit;
	m_hasRequestedScene = true;
}