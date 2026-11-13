#pragma once

#include "GMath.h"

#include <Windows.h>
#include <string>
#include <vector>
#include <memory>
#include <gdiplus.h>

#pragma comment(lib,"gdiplus.lib")

//円の表現
struct Circle
{
	Vector2d pos;
	float radius;

	Circle() 
		: pos(ZeroVec2d)
		, radius(1.0f) 
	{}

	Circle(Vector2d p, float r) 
		: pos(p)
		, radius(r) 
	{}
};

//矩形表現
struct Box
{
	Vector2d pos;
	float width;
	float height;

	Box() 
		: pos(ZeroVec2d)
		, width(1.0f)
		, height(1.0f) 
	{}

	Box(Vector2d p, float w, float h) 
		: pos(p)
		, width(w)
		, height(h) 
	{}
};

//線分表現
struct Segment
{
	Vector2d start;
	Vector2d end;

	Segment() 
		: start(ZeroVec2d)
		, end(UnitVecX2d) 
	{}

	Segment(const Vector2d& s, const Vector2d& e) 
		: start(s)
		, end(e) 
	{}
};
//点と円の衝突（内外）判定をする関数
bool detectPointToCircleCollision(const Vector2d& p, const Circle& c);
//点と矩形の衝突（内外）判定をする関数
bool detectPointToBoxCollision(const Vector2d& p, const Box& box);
//円と円の衝突判定をする関数
bool detectCircleCollision(const Circle& c1, const Circle& c2);
//円と線分の衝突判定をする関数
bool detectCircleToSegmentCollision(const Circle& c, const Segment& seg);
//円と円の接触率を出す関数
float detectCircleOverlapPercent(const Circle& c1, const Circle& c2, bool baseOnSmaller = false);
//レイと円の最短交差判定をする関数
bool intersectRayCircle(
	const Vector2d& rayOrigin,
	const Vector2d& rayDir, 
	const Vector2d& circlePos,
	float combinedRadius, 
	float& outDistance
);
//レイとAABBの交差判定をする関数
bool intersectRayAABB(
	const Vector2d& rayOrigin,
	const Vector2d& rayDir, 
	const Box& b, 
	float radius,
	float& outDistance,
	Vector2d& outNormal
);
//レイと角丸矩形の交差判定をする関数
bool intersectRayRoundedBox(
	const Vector2d& rayOrigin,
	const Vector2d& rayDir,
	const Box& b, 
	float radius, 
	float& outDist,
	Vector2d& outNormal
);
//矩形を線分に分割する関数
void separateBoxToSegments(const Box& rect, Segment& left, Segment& right, Segment& top, Segment& bottom);

//画像構造体（BMP以外も対応）
struct GdiPlusImageData
{
	std::unique_ptr<Gdiplus::Bitmap> bitmap;
	int width;
	int height;

	GdiPlusImageData() 
		: bitmap(nullptr)
		, width(0)
		, height(0) 
	{}
};

//テキスト構造体
struct Text
{
	int fontSize;
	COLORREF fillColor;
	COLORREF penColor;
	int penWidth;
	std::wstring fontName;
	std::wstring message;

	Text(
		const int fSize = 12,
		const COLORREF& fColor = RGB(180, 180, 180),
		const COLORREF& pColor = RGB(180, 180, 180),
		int pWidth = 3,
		const std::wstring& fName = L"", 
		const std::wstring& msg = L""
	)
		: fontSize(fSize)
		, fillColor(fColor)
		, penColor(pColor)
		, penWidth(pWidth)
		, fontName(fName)
		, message(msg) 
	{}
};

//ボタンのキー操作とインデックス移動量の構造体
struct ButtonMoveAction
{
	//対象キー（複数対応）
	std::vector<BYTE> keys;
	//インデックス移動量
	int indexStep;

	ButtonMoveAction(const std::vector<BYTE>& k,int iStep = 1)
		: keys(k)
		, indexStep(iStep) 
	{}
};

//ボタンUIのカスタマイズ用構造体
struct ButtonConfig
{
	//移動アクションのリスト
	std::vector<ButtonMoveAction> moveActions;

	//決定キーのリスト
	std::vector<BYTE> decideKeys;

	//効果音のファイルパス
	std::wstring moveSE;
	std::wstring decideSE;

	//効果音の音量
	float moveSEVolume;
	float decideSEVolume;

	ButtonConfig(
		const std::vector<ButtonMoveAction>& mActions,
		const std::vector<BYTE>& dKeys,
		const std::wstring& mSE = L"",
		const std::wstring& dSE = L"",
		float mSEVolume = 0.3f,
		float dSEVolume = 0.2f
	)
		: moveActions(mActions)
		, decideKeys(dKeys)
		, moveSE(mSE)
		, decideSE(dSE)
		, moveSEVolume(mSEVolume)
		, decideSEVolume(dSEVolume)
	{}

	ButtonConfig()
		: moveActions
		{
			ButtonMoveAction(std::vector<BYTE>{'W', VK_UP}, -1),
			ButtonMoveAction(std::vector<BYTE>{'S', VK_DOWN}, 1)
		}
		, decideKeys(std::vector<BYTE>{ VK_SPACE, VK_RETURN })
		, moveSE(L"src\\ビリヤードのショット.wav")
		, decideSE(L"src\\ボール衝突音.wav")
		, moveSEVolume(0.3f)
		, decideSEVolume(0.2f)
	{}
};

//ボタン構造体
struct Button
{
	Box box;
	Text text;
	std::wstring imgPath;
	COLORREF fillColor;
	COLORREF penColor;
	COLORREF hoverColor;
	bool isSelected;
	bool isActive;

	Button(
		const Box& b = Box(),
		const Text& t = Text(),
		const std::wstring& filePath = L"",
		const COLORREF& fColor = RGB(180, 180, 180),
		const COLORREF& pColor = RGB(220, 220, 220),
		const COLORREF& hColor = RGB(100, 100, 100),
		bool selected = false,
		bool active = true
	)
		: box(b)
		, text(t)
		, imgPath(filePath)
		, fillColor(fColor)
		, penColor(pColor)
		, hoverColor(hColor)
		, isSelected(selected) 
		, isActive(active)
	{}
};

