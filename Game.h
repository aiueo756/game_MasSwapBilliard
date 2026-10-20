#pragma once

#include "Scene.h"
#include "GameUtil.h"
#include "Keyboard.h"
#include "Mouse.h"

#include <Windows.h>
#include <memory>
#include <unordered_map>
#include <functional>
#include <gdiplus.h>

#pragma comment(lib,"gdiplus.lib")

class Game
{
public:
	Game();
	~Game();

	void initialize(HWND hwnd, int width, int height);
	bool loop();

	int getWidth()const { return m_width; }
	int getHeight()const{ return m_height; }

	const Keyboard& getKeyboard()const { return m_keyboard; }
	const Mouse& getMouse()const { return m_mouse; }

	//線描画
	void drawLine(
		const Vector2d& start,
		const Vector2d& end,
		const COLORREF& color = RGB(255, 0, 0),
		int width = 5,
		bool isAntiAlius = false
	);

	//円描画
	void drawCircle(
		const Circle& c, 
		const COLORREF& fillColor = RGB(180, 180, 180), int fillAlpha = 255,
		const COLORREF& penColor = RGB(180, 180, 180), int penAlpha = 255, 
		int penWidth = 3, bool isAntiAlias = false
	);
	//円描画（回転機能付き）
	void drawCircleRotate(
		const Circle& c, 
		const COLORREF& fillColor = RGB(180, 180, 180), int fillAlpha = 255, 
		const COLORREF& penColor = RGB(180, 180, 180), int penAlpha = 255, 
		int penWidth = 3, const Vector2d& pivot = ZeroVec2d, float angleDeg = 0.0f
	);

	//テキスト描画（フォントはデフォルトのみ使用可能）
	void drawString(const wchar_t* str, const Vector2d& pos, COLORREF color, int fsize);
	void drawString(const wchar_t* str, int num, const Vector2d& pos, COLORREF color, int fsize);
	void drawString(const wchar_t* str, double num, const Vector2d& pos, COLORREF color, int fsize);
	//フォント読み込み
	bool loadCustomFont(const std::wstring& fontFilePath);
	//テキスト描画（読み込んだフォントも使用可能）
	void drawCustomString(
		const std::wstring& str,
		const Vector2d& pos, 
		int fontSize = 5, const std::wstring& fontName = L"",
		const COLORREF& fillColor = RGB(180, 180, 180), int fillAlpha = 255,
		const COLORREF& penColor = RGB(180, 180, 180), int penAlpha = 255, 
		int penWidth = 3, 
		bool isAntiAlias = false,
		bool isCenter = false
	);
	void drawCustomString(
		const std::wstring& str, int num,
		const Vector2d& pos, 
		int fontSize = 5, const std::wstring& fontName = L"",
		const COLORREF& fillColor = RGB(180, 180, 180), int fillAlpha = 255, 
		const COLORREF& penColor = RGB(180, 180, 180), int penAlpha = 255, 
		int penWidth = 3, 
		bool isAntiAlias = false,
		bool isCenter = false
	);
	
	//矩形描画
	void drawRect(
		Box rect, 
		const COLORREF& fillColor = RGB(180, 180, 180), int fillAlpha = 255,
		const COLORREF& penColor = RGB(180, 180, 180), int penAlpha = 255,
		int penWidth = 3, 
		bool isAntiAlias = false
	);
	//矩形描画（回転機能付き）
	void drawRectRotate(
		Box rect, 
		const COLORREF& fillColor = RGB(180, 180, 180), int fillAlpha = 255,
		const COLORREF& penColor = RGB(180, 180, 180), int penAlpha = 255,
		int penWidth = 3,
		bool isAntiAlias = false,
		const Vector2d& pivot = ZeroVec2d, 
		float angleDeg = 0.0f
	);

	//三角形描画（回転機能付き）
	void drawTriangleRotate(
		Vector2d pos, float w, float h, 
		COLORREF fillColor,
		COLORREF penColor, 
		float angleDegrees, 
		Vector2d pivot
	);

	//画像の読み込み
	bool loadImage(const std::wstring& filePath, int& imgWidth, int& imgHeight);
	//画像の読み込み（サイズ取得が不要な時用）
	bool loadImage(const std::wstring& filePath);
	//読み込んだ画像の解放
	void releaseImage(GdiPlusImageData& imgData);
	void releaseImage(const std::wstring& filePath);
	//描画の補間モード
	enum class InterpolationMode
	{
		NearestNeighbor			//ニアレストネイバー法（ドット絵向け、エッジをくっきり保つ）
		, Bilinear				//バイリニア法（標準的で処理が軽い）
		, HighQualityBilinear	//高品質バイリニア法（縮小時のピクセル欠けを防ぐ）
		, Bicubic				//バイキュービック法（バイリニア法よりも自然で滑らか）
		, HighQualityBicubic	//高品質バイキュービック法（最高品質で重い）
	};
	//読み込んだ画像を描画
	bool drawImage(
		const std::wstring& filePath, 
		const Vector2d& pos = ZeroVec2d,
		const Vector2d& offset = ZeroVec2d,
		const Vector2d& size = ZeroVec2d,
		InterpolationMode interpolationMode = InterpolationMode::NearestNeighbor
	);
	//画像の透明度を維持したまま、指定色を被せて描画（ホバーエフェクト用）
	bool drawImageWithTint(
		const std::wstring& filePath,
		const Vector2d& pos,
		const Vector2d& size,
		COLORREF color, 
		BYTE alpha
	);
	//読み込んだ画像を描画（アルファ値付き）
	bool drawImageAlpha(
		const std::wstring& filePath,
		const Vector2d& pos, 
		float alpha = 255.0f, 
		const Vector2d& size = Ones2d
	);
	//9スライス（ナインパッチ）描画
	bool draw9SliceImage(const std::wstring& filePath, const Box& box, int cornerSize);
	//画像の透明度を維持したまま、指定色を被せて描画（9スライス対応ホバーエフェクト用）
	bool draw9SliceImageWithTint(
		const std::wstring& filePath,
		const Box& box,
		int cornerSize,
		COLORREF tintColor,
		BYTE alpha
	);

	//ボタンの選択、決定などの更新
	int updateButtons(
		std::vector<Button>& btns, 
		int& btnIndex,
		class SoundActor& sound,
		const ButtonConfig& config = ButtonConfig()
	);
	//ボタンの描画（単体）
	void drawButton(Button& btn,bool is9Slice = false,int cornerSize = 10);
	//ボタンの描画（配列）
	void drawButtons(Button* btns,int buttonNum,bool is9Slice = false,int cornerSize = 10);

	//セーブデータの書き込み（ステージクリア時にだけ呼ぶ）
	void saveStageProgress(const std::wstring& filePath,int stageIndex, int starNum);
	//ステージの星の数を取得する
	int getStageNum(int stageIndex)const;

	//シーン用ID
	//※新しいシーンを作るたびに、要素を追加する必要がある
	enum class SceneId
	{
		None			//なし
		,TitleScene		//タイトルシーン
		,BilliardScene	//ビリヤードシーン
	};
	//外部のシーンクラスからシーン遷移を行う
	void requestScene(SceneId sceneId,std::function<void(Scene*)> onSceneInit = nullptr);
private:
	//OSがウィンドを識別するためのハンドル
	HWND m_hwnd;
	
	//クライアント領域のサイズ
	//横幅
	int m_width;
	//縦幅
	int m_height;

	//ダブルバッファリング
	//裏画面の画像データ
	HBITMAP m_backBuffer;
	//裏画面に絵を描くためのデバイスコンテキスト
	HDC m_backBufferDC;
	//描画前の背景色
	COLORREF m_backColor;

	//フレームレート
	static const float FrameRate;
	//物理演算を破綻させないための1フレームの最大制限時間
	static const float MaxDeltaTime;

	//ミリ秒以下の高精度な時間を計測するタイマー用
	LARGE_INTEGER m_startTime;
	LARGE_INTEGER m_endTime;
	LARGE_INTEGER m_freqTime;

	//Gdiplusの初期化などを管理するトークン
	ULONG_PTR m_gdiplusToken;
	//Gdiplusを使った描画を実際に行うオブジェクト
	std::unique_ptr<Gdiplus::Graphics> m_graphics;

	//キーボードの実体
	Keyboard m_keyboard;
	//マウスの実体
	Mouse m_mouse;

	//現在のシーンを管理するためのスマートポインタ
	std::unique_ptr<Scene> m_scene;
	//読み込んだ画像データを保管するためのキャッシュ
	std::unordered_map<std::wstring, GdiPlusImageData> m_imageCache;

	//セーブデータの読み込み（Game初期化時に一回だけ呼ぶ）
	bool loadSaveData(const std::wstring& filePath);

	//Gdiplus用のフォントデータを管理するフォントコレクション
	std::unique_ptr<Gdiplus::PrivateFontCollection> m_fontCollection;

	//新しいシーンを作成する関数
	//新しいシーン作成には、外部シーンからrequestSceneを呼んでもらう必要がある
	std::unique_ptr<Scene> createScene(SceneId sceneId);
	//新しいシーン作成をリクエストされたかのフラグ
	bool m_hasRequestedScene;
	//リクエストされたシーンID
	SceneId m_requestedScene;

	//[ステージインデックス、獲得した星の数]を管理するマップ
	std::unordered_map<int, int> m_stageProgress;

	//予約された処理を記憶しておく変数
	std::function<void(Scene*)> m_onSceneInit;
	
	//キーボードやマウスなどの入力処理をする関数
	void input();
	//ゲーム全体の更新処理をする関数
	void update(float deltaTime);
	//ゲーム全体の描画処理をする関数
	void draw();

	//バックバッファを全消去する関数
	void clear();
	//バックバッファを表画面に転送する関数
	void flip();
	//フレームレート同期、デルタタイムを計測する関数
	bool tick(float& deltaTime);
};

typedef Game::InterpolationMode InterpolationMode;
typedef Game::SceneId SceneId;