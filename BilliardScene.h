#pragma once

#include "Scene.h"
#include "Actor.h"
#include "SpriteActor.h"
#include "BallActor.h"
#include "SoundActor.h"
#include "PlayerBall.h"

class BilliardScene :public Scene
{
public:
	BilliardScene(class Game* game);
	~BilliardScene();

	void update(float deltaTime) override;
	void draw() override;

	std::vector<Actor*>& getBlocks() { return m_blocks; }
	std::vector<Actor*>& getBalls() { return m_balls; }
	std::unique_ptr<PlayerBall>& getPlayer() { return m_player; }
	std::vector<Actor*>& getPockets() { return m_pockets; }

	//ゲームステータス
	enum class GameState
	{
		Play
		,Over
		,Clear
		,Pause
		,Explanation
	};
	GameState getState()const { return m_state; }
	void setState(GameState gameState) { m_state = gameState; }

	void setupStage(int stageIndex);
	
	void setQuotaRemainingShots(int shots) { m_quotaRemainingShots = shots; }
	void setMaxShots(int shots) 
	{
		m_maxShots = shots;
		m_remainingShots = shots;
	}

	void addPocketedBalls(BallNumber ballNumber) { m_pocketedBalls.push_back(ballNumber); }

	SoundActor& getSound() { return m_sound; }
private:
	void debug()override;
	
	//csv形式のデータからステージを生成する関数
	bool loadStageFromCSV(const std::wstring& filePath);

	//手球の予想線描画（ボールステータスがSwap以外のとき）
	void drawGuideLine(BallActor* player, float angleDeg);
	//手球の予想線描画（ボールステータスがSwapのとき）
	void drawSwapGuideLine(BallActor* player, float angleDeg);

	//現在のステージインデックス
	int m_currentStageIndex;

	//ステージ開始時の最大ショット数
	int m_maxShots;
	//残りのショット数
	int m_remainingShots;
	//ショット数のノルマ
	int m_quotaRemainingShots;

	//獲得したスターの数
	int m_starNum;

	//スター画像用のアルファ値
	float m_starImageAlpha[3];

	//番号付き的球（特殊能力なし）の数
	int m_normalBallNum;

	//的球が動いているか
	bool isBallsMoving;
	//手球が動いているか
	bool isPlayerMoving;

	static const float BallRadius;
	static const float PocketRadius;
	static const COLORREF BallColor;
	static const COLORREF PlayerColor;
	static const COLORREF PocketColor;

	//音を鳴らすサウンドアクターの実体
	SoundActor m_sound;

	//的球を管理する配列
	std::vector<Actor*> m_balls;
	//ポケットを管理する配列
	std::vector<Actor*> m_pockets;
	//手球を管理するスマートポインタ
	std::unique_ptr<PlayerBall> m_player;
	//壁用の当たり判定を管理する配列
	std::vector<Actor*> m_blocks;
	//背景画像を管理する配列
	std::vector<SpriteActor> m_backImage;
	//球ステータス用のアイコン画像を管理する配列
	std::vector<SpriteActor> m_iconImage;
	//球ステータス用の矢印アイコン画像を管理する配列
	std::vector<SpriteActor> m_iconArrowImage;
	//遊び方（操作説明画面）用の画像を管理する配列
	std::vector<SpriteActor> m_explanationControllBG;
	//遊び方（ルール説明画面）用の画像を管理する配列
	std::vector<SpriteActor> m_explanationRuleBG;

	//ポーズ画面のボタン
	//ボタン
	std::vector<Button> pauseBtn;
	//ボタンインデックス
	int pauseButtonIndex;
	//ボタン設定
	ButtonConfig pauseBtnConfig;

	//ゲームオーバー画面のボタン
	//ボタン
	std::vector<Button> gameOverBtn;
	//ボタンインデックス
	int gameOverButtonIndex;
	//ボタン設定
	ButtonConfig gameOverBtnConfig;

	//ゲームクリア画面のボタン
	//ボタン
	std::vector<Button> gameClearBtn;
	//ボタンインデックス
	int gameClearButtonIndex;
	//ボタン設定
	ButtonConfig gameClearBtnConfig;

	//遊び方画面のボタン
	//ボタン
	std::vector<Button> explanationBtn;
	//ボタンインデックス
	int explanationButtonIndex;
	//ボタン設定
	ButtonConfig explanationBtnConfig;

	//遊び方（操作説明）
	//ボタン
	std::vector<Button> explanationControllBtn;
	//ボタンインデックス
	int explanationControllButtonIndex;
	//ボタン設定
	ButtonConfig explanationControllBtnConfig;
	//操作説明画面のアクティブ状態
	bool isActiveExplanationControll;
	//操作説明画像用のインデックス
	int explanationControllImageIndex;
	
	//遊び方（ルール説明）
	//ボタン
	std::vector<Button> explanationRuleBtn;
	//ボタンインデックス
	int explanationRuleButtonIndex;
	//ボタン設定
	ButtonConfig explanationRuleBtnConfig;
	//ルール説明画面のアクティブ状態
	bool isActiveExplanationRule;
	//ルール説明画像用のインデックス
	int explanationRuleImageIndex;

	//ゲーム状態
	GameState m_state;

	//ポケットに入った球を管理するための配列
	std::vector<BallNumber> m_pocketedBalls;
};

struct RaycastHit
{
	//オブジェクトとの接触状態
	bool hit;
	//距離
	float distance;
	//オブジェクトとの接触座標
	Vector2d hitPos;
	//オブジェクトとの接触表面の法線ベクトル
	Vector2d normalPos;
	//接触した球を保存するためのポインタ
	BallActor* targetBall;

	RaycastHit() 
		: hit(false)
		, distance(100000000.0f)
		, hitPos(ZeroVec2d)
		, normalPos(ZeroVec2d)
		, targetBall(nullptr) {}

};

typedef BilliardScene::GameState GameState;
