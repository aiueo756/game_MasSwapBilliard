#include "BilliardScene.h"
#include "Game.h"
#include "BlockActor.h"
#include "TitleScene.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <sstream>

const float BilliardScene::BallRadius = 20.0f;
const float BilliardScene::PocketRadius = 26.0f;
const COLORREF BilliardScene::BallColor = RGB(255, 255, 30);
const COLORREF BilliardScene::PlayerColor = RGB(255, 0, 0);
const COLORREF BilliardScene::PocketColor = RGB(0, 0, 0);

BilliardScene::BilliardScene(class Game* game)
	: Scene(game)
	, m_currentStageIndex(-1)
	, m_maxShots(0)
	, m_remainingShots(0)
	, m_quotaRemainingShots(0)
	, m_starNum(0)
	, m_starImageAlpha{0.0f}
	, m_normalBallNum(0)
	, isBallsMoving(false)
	, isPlayerMoving(false)
	, m_state(GameState::Play)
	, pauseButtonIndex(0)
	, gameOverButtonIndex(0)
	, gameClearButtonIndex(0)
	, explanationButtonIndex(0)
	, explanationControllButtonIndex(0)
	, isActiveExplanationControll(false)
	, explanationControllImageIndex(0)
	, explanationRuleButtonIndex(0)
	, isActiveExplanationRule(false)
	, explanationRuleImageIndex(0)
{
	//背景画像の読み込み
	m_backImage.emplace_back(this, L"src\\billiard_BG_480x740.png");
	m_backImage.emplace_back(this, L"src\\billiard_table_480x640.png", Vector2d(0.0f, 100.0f));
	//読み込めたか確認
	for (size_t i = 0; i < m_backImage.size(); ++i)
	{
		if (!m_backImage[i].isEnabled()) throw std::exception();
	}

	//ステータスアイコンの画像読み込み
	m_iconImage.emplace_back(
		this, 
		L"src\\ball_status_normal_64x64.png",
		Vector2d(50.0f, 50.0f), 
		ZeroVec2d, 
		ZeroVec2d,
		0.0f, 
		true
	);
	m_iconImage.emplace_back(
		this, 
		L"src\\ball_status_swap_64x64.png",
		Vector2d(180.0f, 50.0f),
		ZeroVec2d, 
		ZeroVec2d,
		0.0f,
		true
	);
	m_iconImage.emplace_back(
		this,
		L"src\\ball_status_mass_up_64x64.png",
		Vector2d(310.0f, 50.0f),
		ZeroVec2d, 
		ZeroVec2d,
		0.0f, 
		true
	);
	m_iconImage.emplace_back(
		this,
		L"src\\ball_status_mass_down_64x64.png",
		Vector2d(440.0f, 50.0f),
		ZeroVec2d, 
		ZeroVec2d,
		0.0f, 
		true
	);
	//読み込めたか確認
	for (size_t i = 0; i < m_iconImage.size(); ++i)
	{
		if (!m_iconImage[i].isEnabled()) throw std::exception();
	}

	//矢印アイコン画像の読み込み
	m_iconArrowImage.emplace_back(
		this, 
		L"src\\arrow_right_white_64x64.png", 
		Vector2d(115.0f, 50.0f),
		ZeroVec2d,
		ZeroVec2d,
		0.0f, 
		true
	);
	m_iconArrowImage.emplace_back(
		this,
		L"src\\arrow_right_white_64x64.png",
		Vector2d(245.0f, 50.0f), 
		ZeroVec2d, 
		ZeroVec2d,
		0.0f, 
		true
	);
	m_iconArrowImage.emplace_back(
		this,
		L"src\\arrow_right_white_64x64.png",
		Vector2d(375.0f, 50.0f), 
		ZeroVec2d,
		ZeroVec2d,
		0.0f,
		true
	);
	//読み込めたか確認
	for (size_t i = 0; i < m_iconArrowImage.size(); ++i)
	{
		if (!m_iconArrowImage[i].isEnabled()) throw std::exception();
	}

	//ゲーム説明画像の読み込み（操作方法）
	m_explanationControllBG.emplace_back(
		this,
		L"src\\explanation_image1_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationControllBG.emplace_back(
		this,
		L"src\\explanation_image2_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationControllBG.emplace_back(
		this, 
		L"src\\explanation_image3_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	//読み込めたか確認
	for (size_t i = 0; i < m_explanationControllBG.size(); ++i)
	{
		if (!m_explanationControllBG[i].isEnabled()) throw std::exception();
	}

	//遊び方（操作方法）のボタン
	explanationControllBtn.emplace_back(
		Button(Box(Vector2d(161.0f, 680.0f), 60.0f, 60.0f),
		Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"←"),
		L"src\\button_square_gray_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);
	explanationControllBtn.emplace_back(
		Button(Box(Vector2d(239.0f, 680.0f), 60.0f, 60.0f),
			Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"→"),
			L"src\\button_square_gray_128x128.png",
			RGB(180, 180, 180),
			RGB(255, 0, 0),
			RGB(255, 0, 10))
	);

	//ボタンのアクションキー設定
	explanationControllBtnConfig.moveActions = {
		{{'A',VK_LEFT}, -1 },
		{{'D',VK_RIGHT}, 1 }
	};
	//ボタンの決定キー設定
	explanationControllBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};
	
	//ゲーム説明画像の読み込み（ルール）
	m_explanationRuleBG.emplace_back(
		this,
		L"src\\explanation_image4_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationRuleBG.emplace_back(
		this,
		L"src\\explanation_image5_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationRuleBG.emplace_back(
		this,
		L"src\\explanation_image6_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationRuleBG.emplace_back(
		this, 
		L"src\\explanation_image7_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationRuleBG.emplace_back(
		this,
		L"src\\explanation_image8_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationRuleBG.emplace_back(
		this,
		L"src\\explanation_image9_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	m_explanationRuleBG.emplace_back(
		this, 
		L"src\\explanation_image10_480x740.png",
		Vector2d((float)(m_game->getWidth() / 2), (float)(m_game->getHeight() / 2)),
		ZeroVec2d,
		Vector2d(384.0f, 592.0f),
		0.0f,
		true,
		InterpolationMode::HighQualityBicubic
	);
	//読み込めたか確認
	for (size_t i = 0;i < m_explanationRuleBG.size(); ++i)
	{
		if (!m_explanationRuleBG[i].isEnabled()) throw std::exception();
	}

	//遊び方説明（ルール）のボタン
	explanationRuleBtn.emplace_back(
		Button(Box(Vector2d(161.0f, 680.0f), 60.0f, 60.0f),
			Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"←"),
			L"src\\button_square_gray_128x128.png",
			RGB(180, 180, 180),
			RGB(255, 0, 0),
			RGB(255, 0, 10))
	);
	explanationRuleBtn.emplace_back(
		Button(Box(Vector2d(239.0f, 680.0f), 60.0f, 60.0f),
			Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"→"),
			L"src\\button_square_gray_128x128.png",
			RGB(180, 180, 180),
			RGB(255, 0, 0),
			RGB(255, 0, 10))
	);

	//ボタンのアクションキー設定
	explanationRuleBtnConfig.moveActions = {
		{{'A',VK_LEFT}, -1 },
		{{'D',VK_RIGHT}, 1 }
	};
	//ボタンの決定キー設定
	explanationRuleBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//オブジェクト生成
	{
		//ポケット
		//左上
		BallActor* pocket = new BallActor(
			this,
			L"",
			PocketRadius,
			RGB(255, 0, 0),
			Vector2d(43.0f, 143.0f),
			ZeroVec2d,
			true
		);
		m_pockets.push_back(pocket);

		//左中央
		pocket = new BallActor(
			this,
			L"",
			PocketRadius,
			RGB(255, 0, 0),
			Vector2d(35.0f, 419.0f),
			ZeroVec2d,
			true
		);
		m_pockets.push_back(pocket);

		//左下
		pocket = new BallActor(
			this,
			L"",
			PocketRadius,
			RGB(255, 0, 0),
			Vector2d(43.0f, 696.0f),
			ZeroVec2d,
			true
		);
		m_pockets.push_back(pocket);

		//右上
		pocket = new BallActor(
			this,
			L"",
			PocketRadius,
			RGB(255, 0, 0),
			Vector2d(436.0f, 143.0f),
			ZeroVec2d,
			true
		);
		m_pockets.push_back(pocket);

		//右中央
		pocket = new BallActor(
			this,
			L"",
			PocketRadius,
			RGB(255, 0, 0),
			Vector2d(444.0f, 419.0f),
			ZeroVec2d,
			true
		);
		m_pockets.push_back(pocket);

		//右下
		pocket = new BallActor(
			this,
			L"",
			PocketRadius,
			RGB(255, 0, 0),
			Vector2d(436.0f, 696.0f),
			ZeroVec2d,
			true
		);
		m_pockets.push_back(pocket);

		//壁
		//左上
		BlockActor* block = new BlockActor(
			this,
			50.0f, 190.0f,
			RGB(0, 255, 0),
			RGB(0, 255, 0),
			Vector2d(31.0f, 286.5f)
		);
		m_blocks.push_back(block);

		//左下
		block = new BlockActor(
			this,
			50.0f, 190.0f,
			RGB(0, 255, 0),
			RGB(0, 255, 0),
			Vector2d(31.0f, 552.0f)
		);
		m_blocks.push_back(block);

		//右上
		block = new BlockActor(
			this,
			50.0f, 190.0f,
			RGB(0, 255, 0),
			RGB(0, 255, 0),
			Vector2d(448.0f, 286.5f)
		);
		m_blocks.push_back(block);

		//右下
		block = new BlockActor(
			this,
			50.0f, 190.0f,
			RGB(0, 255, 0),
			RGB(0, 255, 0),
			Vector2d(448.0f, 552.0f)
		);
		m_blocks.push_back(block);

		//上
		block = new BlockActor(
			this,
			300.0f, 50.0f,
			RGB(0, 255, 0),
			RGB(0, 255, 0),
			Vector2d(239.0f, 131.0f)
		);
		m_blocks.push_back(block);

		//下
		block = new BlockActor(
			this,
			300.0f, 50.0f,
			RGB(0, 255, 0),
			RGB(0, 255, 0),
			Vector2d(239.0f, 708.0f)
		);
		m_blocks.push_back(block);
	}

	//フォントの読み込み
	if (!m_game->loadCustomFont(L"src\\えるまー.ttf")) throw std::exception();

	//BGM再生
	m_sound.setBGMVolume(0.2f);
	m_sound.playBGM(L"src\\BGM.wav");

	//SE音源読み込み
	m_sound.loadSE(L"src\\ビリヤードのショット.wav");
	m_sound.loadSE(L"src\\ボールがポケットに入る音.wav");
	m_sound.loadSE(L"src\\ボール衝突音.wav");
	m_sound.loadSE(L"src\\ナイフを投げる.wav");
	m_sound.loadSE(L"src\\タップ音.wav");

	//ポーズボタン
	pauseBtn.emplace_back(
		Button(Box(Vector2d(80.0f, 310.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0),RGB(255,255,255),3, L"えるまー", L""),
		L"src\\button_home_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 0))
	);
	pauseBtn.emplace_back(
		Button(Box(Vector2d(200.0f, 310.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_restart_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 0))
	);
	pauseBtn.emplace_back(
		Button(Box(Vector2d(320.0f, 310.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_explanation_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 0))
	);
	//ボタンのアクションキー設定
	pauseBtnConfig.moveActions = {
		{{'A',VK_LEFT},-1 },
		{{'D',VK_RIGHT}, 1 }
	};
	//ボタンの決定キー設定
	pauseBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//ゲームオーバーボタン
	gameOverBtn.emplace_back(
		Button(Box(Vector2d(140.0f, 310.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_home_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 0))
	);
	gameOverBtn.emplace_back(
		Button(Box(Vector2d(260.0f, 310.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_restart_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 0))
	);
	//ボタンのアクションキー設定
	gameOverBtnConfig.moveActions = {
		{{'A',VK_LEFT},-1 },
		{{'D',VK_RIGHT}, 1 }
	};
	//ボタンの決定キー設定
	gameOverBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//ゲームクリアボタン
	gameClearBtn.emplace_back(
		Button(Box(Vector2d(80.0f, 440.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_home_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 0))
	);
	gameClearBtn.emplace_back(
		Button(Box(Vector2d(200.0f, 440.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_restart_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 0))
	);
	gameClearBtn.emplace_back(
		Button(Box(Vector2d(320.0f, 440.0f), 80.0f, 80.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
		L"src\\button_nextStage_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 0))
	);
	//ボタンのアクションキー設定
	gameClearBtnConfig.moveActions = {
		{{'A',VK_LEFT},-1 },
		{{'D',VK_RIGHT}, 1 }
	};
	//ボタンの決定キー設定
	gameClearBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//説明ボタン
	explanationBtn.emplace_back(
		Button(Box(Vector2d(165.0f, 290.0f), 150.0f, 80.0f),
		Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"操作方法"),
		L"src\\button_square_gray_128x128.png", 
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 0))
	);
	explanationBtn.emplace_back(
		Button(Box(Vector2d(165.0f, 400.0f), 150.0f, 80.0f),
		Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"ルール"),
		L"src\\button_square_gray_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 0))
	);
	//ボタンのアクションキー設定
	explanationBtnConfig.moveActions = {
		{{'W',VK_UP}, -1 },
		{{'S',VK_DOWN},1 }
	};
	//ボタンの決定キー設定
	explanationBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//ゲームを進行する
	m_isRunning = true;
}

BilliardScene::~BilliardScene()
{
	//生ポインタで管理しているオブジェクトだけ削除する
	//すべての緑色ボールの削除
	releaseActors(m_balls);

	//すべてのポケットの削除
	releaseActors(m_pockets);

	//すべてのブロックを削除
	releaseActors(m_blocks);
}

void BilliardScene::update(float deltaTime)
{
	const Keyboard& keyboard = m_game->getKeyboard();
	const Mouse& mouse = m_game->getMouse();

	if (m_state == GameState::Play)
	{
		//ゲームステータス変化
		//プレイヤーである手球が落ちたらゲームオーバーにする
		if (m_player->isDead()) m_state = GameState::Over;
		//残りショット数が0回で、すべての球が停止しているならゲームオーバーにする
		if (m_remainingShots == 0 && !isBallsMoving && !isPlayerMoving) m_state = GameState::Over;
		//ばつマークがついている球を落としたらゲームオーバーにする
		if(!m_pocketedBalls.empty() && m_pocketedBalls.back() == BallNumber::SperialBatu) m_state = GameState::Over;

		if (m_normalBallNum == m_pocketedBalls.size())
		{
			//すべての的球（特殊能力なし）をポケットに入れたら星を一つ与える
			m_starNum++;
			
			//ノルマショット数を達成していたら、星を一つ与える
			if (m_remainingShots >= m_quotaRemainingShots) m_starNum++;

			//的球を番号順にポケットに入れていたら、星を一つ与える
			if (!m_pocketedBalls.empty())
			{
				//番号順かどうかのフラグ（最初はtrueにしておく）
				bool isSequential = true; 

				for (size_t i = 0; i < m_pocketedBalls.size(); ++i)
				{
					//2個目以降のボールについて、直前のボールと比較する
					if (i > 0)
					{
						int currentNum = static_cast<int>(m_pocketedBalls[i]);
						int prevNum = static_cast<int>(m_pocketedBalls[i - 1]);

						//直前に落としたボールの番号 + 1 じゃなかったら、番号順ではない
						if (currentNum != prevNum + 1)
						{
							//連続ではなかったらfalseにする
							isSequential = false; 
							break;               
						}
					}
				}

				if (isSequential) m_starNum++;
			}

			//獲得した星の数を更新したら、セーブデータに記録する
			m_game->saveStageProgress(L"src\\savedata.csv", m_currentStageIndex, m_starNum);

			m_state = GameState::Clear;
		}

		//プレイヤー（手球）操作
		if(!m_player->isDead())
		{
			//プレイヤー（手球）以外の球が動いているか確認する
			for (auto it = m_balls.begin(); it != m_balls.end(); ++it)
			{
				Actor2d* actor2d = (Actor2d*)(*it);

				isBallsMoving = false;
				if (actor2d->getVel().x != 0.0f || actor2d->getVel().y != 0.0f)
				{
					//動いていたら、isBallsMoveingをtrueにして抜ける
					isBallsMoving = true;
					break;
				}
			}

			//プレイヤー（手球）が動いているか確認する
			isPlayerMoving = false;
			if (m_player->getVel().x != 0.0f || m_player->getVel().y != 0.0f)
			{
				//動いていたら、isPlayerMovingをtrueにする
				isPlayerMoving = true;
			}

			//すべての球が停止しているときだけ、プレイヤー（手球）操作を可能にする
			if (!isBallsMoving && !isPlayerMoving)
			{
				//ショット角度を調節
				//逆時計周り
				if (keyboard.isDown(VK_LEFT) || keyboard.isDown('A'))
				{
					//角加速度
					float aVel = 120.0f;				
					m_player->m_hitAngleDegVel += aVel * deltaTime;	

					//速度を制限する
					m_player->m_hitAngleDegVel = (std::clamp)(m_player->m_hitAngleDegVel, 0.0f, 100.0f);

					m_player->m_hitAngleDeg -= m_player->m_hitAngleDegVel * deltaTime;

				}
				//時計周り
				else if (keyboard.isDown(VK_RIGHT) || keyboard.isDown('D'))
				{
					//角加速度
					float aVel = 120.0f;				
					m_player->m_hitAngleDegVel += aVel * deltaTime;

					//速度を制限する
					m_player->m_hitAngleDegVel = (std::clamp)(m_player->m_hitAngleDegVel, 0.0f, 100.0f);

					m_player->m_hitAngleDeg += m_player->m_hitAngleDegVel * deltaTime;
				}
				//角度調整を行っていない状態で、角速度が残っているとき
				else if (m_player->m_hitAngleDegVel != 0.0f)
				{
					m_player->m_hitAngleDegVel = 0.0f;
				}

				//ショット力を調節
				if (keyboard.isDown(VK_SPACE))
				{
					//前のショット力を保存しておく
					float prevPower = m_player->m_hitPowerPercent;

					//毎フレームショット力を足す
					m_player->m_hitPowerPercent += 0.5f * deltaTime;

					//ショット力が最大限たまった場合
					if (prevPower < 0.9f && m_player->m_hitPowerPercent >= 0.9f)
					{
						//効果音を鳴らす
						m_sound.setSEVolume(0.4f);
						m_sound.playSE(L"src\\タップ音.wav");
					}

					//ショット力が最大限を超えた場合、ショット力をリセットする
					//※1.0fで最大ショット力だが、少し余裕を持たせておくことでプレイヤーが遊びやすいようにしておく
					if (m_player->m_hitPowerPercent > 1.2f)
					{
						m_player->m_hitPowerPercent = 0.2f;
					}
				}
				if (keyboard.isReleased(VK_SPACE))
				{
					//プレイヤー（手球）に速度与える
					m_player->setVel(unitVecAngle(deg2rad(m_player->m_hitAngleDeg)) * 1100.0f * m_player->m_hitPowerPercent);

					//ショット音再生
					m_sound.setSEVolume(m_player->m_hitPowerPercent);
					m_sound.playSE(L"src\\ビリヤードのショット.wav");

					//ショット角度、速度をリセット
					m_player->m_hitAngleDeg = -90.0f;
					m_player->m_hitPowerPercent = 0.0f;

					//残りのショット数を減らす
					m_remainingShots--;

					//ここでtrueにしないと、動いているのに予想線がちらっと映ってしまう
					isPlayerMoving = true;
				}
			}
		}

		//的球の更新
		updateActors(m_balls, deltaTime);
		//手球の更新
		m_player->update(deltaTime);

		//非アクティブ状態の的球を削除
		removeActors(m_balls);

		//的球同士の衝突判定
		for (size_t i = 0; i < m_balls.size(); ++i)
		{
			BallActor* b1 = (BallActor*)m_balls[i];
			if (b1->isDead()) continue;

			//的球との衝突
			for (size_t j = i + 1; j < m_balls.size(); ++j)
			{
				BallActor* b2 = (BallActor*)m_balls[j];
				if (b2->isDead()) continue;

				if (BallActor::impactBallToBall(b1, b2))
				{
					//ボールがぶつかるSEを再生
					m_sound.setSEVolume(0.2f);
					m_sound.playSE(L"src\\ボール衝突音.wav");
				}
			}
		}

		//手球と的球の衝突判定
		if(!m_player->isDead())
		{
			//的球との衝突
			for (size_t i = 0; i < m_balls.size(); ++i)
			{
				BallActor* b = (BallActor*)m_balls[i];
				if (b->isDead()) continue;

				if (BallActor::impactBallToBall(m_player.get(), b, true))
				{
					//ボールがぶつかるSEを再生
					m_sound.setSEVolume(0.2f);
					m_sound.playSE(L"src\\ボール衝突音.wav");

					//Nextボールなら、手球のステータスを変更する
					if (b->getBallNumber() == BallNumber::SpecialNext)
					{
						m_player->changeBallState();
					}
				}
			}
		}	

		//ポーズに切り替える
		if (keyboard.isReleased(VK_ESCAPE))
		{
			m_state = GameState::Pause;
		}
	}
	else if (m_state == GameState::Over)
	{
		//選択したボタンインデックス
		int decidedButtonIndex = m_game->updateButtons(gameOverBtn, gameOverButtonIndex, m_sound, gameOverBtnConfig);

		if (decidedButtonIndex != -1)
		{
			switch (decidedButtonIndex)
			{
			case 0:
			{
				//ステージ選択画面に戻る
				m_game->requestScene(SceneId::TitleScene, [](Scene* scene) {
					TitleScene* tScene = (TitleScene*)scene;

					tScene->setScreenMode(ScreenMode::StageSelectScene);
					});
				break;
			}

			case 1:
			{
				//ステージをリスタートする
				int stageIndex = m_currentStageIndex;
				m_game->requestScene(SceneId::BilliardScene, [stageIndex](Scene* scene) {
					BilliardScene* bScene = (BilliardScene*)scene;

					//今のステージ読み込み
					bScene->setupStage(stageIndex);
					});
				break;
			}

			default:
				break;
			}
		}
	}
	else if (m_state == GameState::Clear)
	{
		//選択したボタンインデックス
		int decidedButtonIndex = m_game->updateButtons(gameClearBtn, gameClearButtonIndex, m_sound, gameClearBtnConfig);

		if (decidedButtonIndex != -1)
		{
			switch (decidedButtonIndex)
			{
			case 0:
			{
				//ステージ選択画面に戻る
				m_game->requestScene(SceneId::TitleScene, [](Scene* scene) {
					TitleScene* tScene = (TitleScene*)scene;

					tScene->setScreenMode(ScreenMode::StageSelectScene);
					});
				break;
			}

			case 1:
			{
				//ステージをリスタートする
				int stageIndex = m_currentStageIndex;
				m_game->requestScene(SceneId::BilliardScene, [stageIndex](Scene* scene) {
					BilliardScene* bScene = (BilliardScene*)scene;

					//今のステージ読み込み
					bScene->setupStage(stageIndex);
					});
				break;
			}

			case 2:
			{
				//次のステージを生成する
				int nextStageSelect = m_currentStageIndex + 1;
				m_game->requestScene(SceneId::BilliardScene, [nextStageSelect](Scene* scene) {
					BilliardScene* bScene = (BilliardScene*)scene;

					//次のステージ読み込み
					bScene->setupStage(nextStageSelect);
					});
				break;
			}
			default:
				break;
			}
		}
	}
	else if (m_state == GameState::Pause)
	{
		//選択したボタンインデックス
		int decidedButtonIndex = m_game->updateButtons(pauseBtn, pauseButtonIndex, m_sound, pauseBtnConfig);

		if (decidedButtonIndex != -1)
		{
			switch (decidedButtonIndex)
			{
			case 0:
			{
				//ステージ選択画面に戻る
				m_game->requestScene(SceneId::TitleScene, [](Scene* scene) {
					TitleScene* tScene = (TitleScene*)scene;

					tScene->setScreenMode(ScreenMode::StageSelectScene);
					});
				break;
			}

			case 1:
			{
				//ステージをリスタートする
				int stageIndex = m_currentStageIndex;
				m_game->requestScene(SceneId::BilliardScene, [stageIndex](Scene* scene) {
					BilliardScene* bScene = (BilliardScene*)scene;

					//今のステージ読み込み
					bScene->setupStage(stageIndex);
					});
				break;
			}

			case 2:
			{
				//説明画面を開く
				m_state = GameState::Explanation;
				break;
			}
			default:
				break;
			}
		}

		//ポーズ画面から戻る
		if (keyboard.isReleased(VK_ESCAPE))
		{
			m_state = GameState::Play;

			pauseButtonIndex = 0;
		}
	}
	else if (m_state == GameState::Explanation)
	{
		if (!isActiveExplanationControll && !isActiveExplanationRule)
		{
			//選択したボタンインデックス
			int decidedButtonIndex = m_game->updateButtons(explanationBtn, explanationButtonIndex, m_sound, explanationBtnConfig);

			if (decidedButtonIndex != -1)
			{
				switch (decidedButtonIndex)
				{
				case 0:
				{
					//操作説明画面を開く
					isActiveExplanationControll = true;
					break;
				}

				case 1:
				{
					//ゲームルール説明画面を開く
					isActiveExplanationRule = true;
					break;
				}

				default:
					break;
				}
			}

			//ポーズ画面に戻る
			if (keyboard.isReleased(VK_ESCAPE))
			{
				m_state = GameState::Pause;
			}
		}
		else if (isActiveExplanationControll)
		{
			int decidedButtonIndex = m_game->updateButtons(
				explanationControllBtn,
				explanationButtonIndex,
				m_sound,
				explanationControllBtnConfig
			);

			if (decidedButtonIndex != -1)
			{
				switch (decidedButtonIndex)
				{
				case 0:
					explanationControllImageIndex--;
					break;

				case 1:
					explanationControllImageIndex++;
					break;

				default:
					break;
				}

				//インデックスが配列に収まるようにする
				explanationControllImageIndex = std::clamp(
					explanationControllImageIndex, 0, (int)(m_explanationControllBG.size() - 1)
				);
			}

			//ゲーム説明画面（操作方法）から戻る
			if (keyboard.isReleased(VK_ESCAPE))
			{
				explanationControllImageIndex = 0;
				isActiveExplanationControll = false;
			}
		}
		else if (isActiveExplanationRule)
		{
			int decidedButtonIndex = m_game->updateButtons(
				explanationRuleBtn,
				explanationButtonIndex,
				m_sound,
				explanationRuleBtnConfig
			);

			if (decidedButtonIndex != -1)
			{
				switch (decidedButtonIndex)
				{
				case 0:
					explanationRuleImageIndex--;
					break;

				case 1:
					explanationRuleImageIndex++;
					break;

				default:
					break;
				}

				//インデックスが配列に収まるようにする
				explanationRuleImageIndex = std::clamp(
					explanationRuleImageIndex, 0, (int)(m_explanationRuleBG.size() - 1)
				);
			}

			//ゲーム説明画面（ルール）から戻る
			if (keyboard.isReleased(VK_ESCAPE))
			{
				explanationRuleImageIndex = 0;
				isActiveExplanationRule = false;
			}
		}
	}
}

void BilliardScene::draw()
{
	//背景画像の描画
	for (size_t i = 0; i < m_backImage.size(); ++i)
	{
		m_backImage[i].draw();
	}

	//drawActors(m_blocks);
	//drawActors(m_pockets);

	//現在のボールステータスを示す赤い円の描画
	if (m_state == GameState::Play && !m_player->isDead())
	{
		BallState state = m_player->getBallState();
		Vector2d pos = ZeroVec2d;

		switch (state)
		{
		case BallState::Normal:
			pos = m_iconImage[0].getPos();
			break;

		case BallState::Swap:
			pos = m_iconImage[1].getPos();
			break;

		case BallState::Heavy:
			pos = m_iconImage[2].getPos();
			break;

		case BallState::Light:
			pos = m_iconImage[3].getPos();
			break;
			
		default:
			break;
		}

		//アイコン用の円を描画
		m_game->drawCircle(
			Circle(pos, 35.0f), 
			RGB(255, 0, 0), 255,
			RGB(0, 0, 0), 0
		);
	}

	//アイコン画像の描画
	for (size_t i = 0; i < m_iconImage.size(); ++i)
	{
		m_iconImage[i].draw();
	}

	//矢印アイコンを描画
	for (size_t i = 0; i < m_iconArrowImage.size(); ++i)
	{
		m_iconArrowImage[i].draw();
	}

	//的球を描画
	drawActors(m_balls);
	//手球を描画
	if(!m_player->isDead()) m_player->draw();

	//残りショット数とノルマショット数を描画
	//UI枠を描画
	m_game->drawRect(
		Box(Vector2d(85.0f, 105.0f), 310.0f, 40.0f),
		RGB(10, 10, 10), 200, 
		RGB(10, 10, 10), 0,
		0, true
	);
	//UIテキストを描画
	m_game->drawCustomString(
		L"残り:%d", m_remainingShots, 
		Vector2d(90.0f, 110.0f),
		32, L"えるまー", 
		RGB(255, 0, 0), 255, 
		RGB(255, 255, 255), 255,
		3, true
	);
	m_game->drawCustomString(
		L"ノルマ:%d", m_quotaRemainingShots, 
		Vector2d(240.0f, 110.0f), 
		32, L"えるまー",
		RGB(255, 0, 0), 255,
		RGB(255, 255, 255), 255,
		3, true
	);
	
	//ゲームプレイ中
	if (!isBallsMoving && !isPlayerMoving && m_state == GameState::Play && !m_player->isDead())
	{
		Circle p = m_player->getCircle();
		BallState state = m_player->getBallState();

		//ボールを撞く強さを円が広がる演出で表現
		//最大ショット力を示す円を描画
		if (m_player->m_hitPowerPercent >= 0.9f)
		{
			//ショット力が90%以上
			m_game->drawCircle(
				Circle(p.pos, 30.0f),
				RGB(255, 0, 0), 0,
				RGB(255, 0, 0), 255,
				3, true
			);
		}
		else
		{
			//ショット力が90%未満
			m_game->drawCircle(
				Circle(p.pos, 30.0f),
				RGB(255, 0, 0), 0,
				RGB(180, 180, 180), 255,
				3, true
			);
		}

		//ショット力に応じた色の計算
		float power = (std::clamp)(m_player->m_hitPowerPercent, 0.0f, 1.0f);
		int r = 0, g = 0, b = 0;
		if (power <= 0.5f)
		{
			//ショット力0%～50%:緑色から黄色へ
			r = (int)(power * 2.0f * 255.0f);
			g = 255;
		}
		else
		{
			//ショット力50%～100%:黄色から赤色へ
			r = 255;
			g = (int)((1.0f - power) * 2.0f * 255.0f);
		}

		//ショット力を示す色
		COLORREF powerColor = RGB(r, g, b);

		//現在のショット力を示す円を描画
		m_game->drawCircle(
			Circle(p.pos, 30.0f * power),
			powerColor, 200,
			RGB(180, 180, 180), 100,
			0, true
		);

		//ボールの予想線描画
		if (state != BallState::Swap)
		{
			//ステータスがスワップ以外の予想線
			drawGuideLine(m_player.get(), m_player->m_hitAngleDeg);
		}
		else
		{
			//ステータスがスワップの予想線
			drawSwapGuideLine(m_player.get(), m_player->m_hitAngleDeg);
		}
	}

	if (m_state == GameState::Clear)
	{
		//ゲーム画面の明度を下げる
		m_game->drawRect(
			Box(Vector2d(0.0f, 0.0f),
			(float)m_game->getWidth(),
			(float)m_game->getHeight()),
			RGB(10, 10, 10), 100,
			RGB(10, 10, 10), 100,
			3, true
		);

		//ゲームクリア画面の枠
		m_game->draw9SliceImage(
			L"src\\button_square_yellow_128x128.png", 
			Box(Vector2d(m_game->getWidth() / 2 - 200.0f, m_game->getHeight() / 2 - 200.0f), 400.0f, 400.0f),
			10
		);

		//UIテキストを描画
		m_game->drawCustomString(
			L"Game Clear!",
			Vector2d(70.0f, 200.0f), 
			64, L"えるまー", 
			RGB(255, 20, 20), 255,
			RGB(180, 180, 180), 0,
			3, true
		);

		if (gameClearBtn.size() == 2)
		{
			//UIテキストを描画
			m_game->drawCustomString(
				L"ホーム",
				Vector2d(gameClearBtn[0].box.pos.x + gameClearBtn[0].box.width / 2.0f, gameClearBtn[0].box.pos.y + 100.0f),
				25, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(180, 180, 180), 0,
				3, true, true
			);
			m_game->drawCustomString(
				L"リスタート",
				Vector2d(gameClearBtn[1].box.pos.x + gameClearBtn[1].box.width / 2.0f, gameClearBtn[1].box.pos.y + 100.0f),
				25, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(180, 180, 180), 0,
				3, true, true
			);
		}
		else if (gameClearBtn.size() == 3)
		{
			//UIテキストを描画
			m_game->drawCustomString(
				L"ホーム",
				Vector2d(gameClearBtn[0].box.pos.x + gameClearBtn[0].box.width / 2.0f, gameClearBtn[0].box.pos.y + 100.0f),
				25, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(180, 180, 180), 0,
				3, true, true
			);
			m_game->drawCustomString(
				L"リスタート",
				Vector2d(gameClearBtn[1].box.pos.x + gameClearBtn[1].box.width / 2.0f, gameClearBtn[1].box.pos.y + 100.0f),
				25, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(180, 180, 180), 0,
				3, true, true
			);
			m_game->drawCustomString(
				L"次へ",
				Vector2d(gameClearBtn[2].box.pos.x + gameClearBtn[2].box.width / 2.0f, gameClearBtn[2].box.pos.y + 100.0f),
				25, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(180, 180, 180), 0,
				3, true, true
			);
		}

		//ゲームクリア画面のボタン描画
		m_game->drawButtons(gameClearBtn.data(), (int)(gameClearBtn.size()));

		//スター描画
		{
			//フェードイン完了の効果音を鳴らす関数
			auto fadedinSE = [&](float prevAlpha, float currentAlpha) {

				//星がフェードインし終えた1フレームだけ効果音を出す
				if (prevAlpha < 100.0f && currentAlpha >= 100.0f)
				{
					m_sound.setSEVolume(0.3f);
					m_sound.playSE(L"src\\タップ音.wav");
				}
			};

			//フェードイン速度
			float fadeinSpeed = 8.0f;		

			//1つ目の星のアルファ値を保存
			float prevImageAlpha0 = m_starImageAlpha[0];

			//1つ目の星をフェードイン
			if (m_starImageAlpha[0] < 255.0f) m_starImageAlpha[0] += fadeinSpeed;

			//効果音を鳴らす
			fadedinSE(prevImageAlpha0, m_starImageAlpha[0]);

			//1つ目の星を描画
			if (m_starNum != 0) m_game->drawImageAlpha(
				L"src\\star_achievement_512x512.png",
				Vector2d(60.0f, 270.0f), 
				m_starImageAlpha[0], 
				Vector2d(120.0f, 120.0f)
			);

			//1つ目の星が完全に表示されたら
			if (m_starImageAlpha[0] > 255.0f)
			{
				//2つ目の星のアルファ値を保存
				float prevImageAlpha1 = m_starImageAlpha[1];

				//2つ目の星をフェードイン
				if (m_starImageAlpha[1] < 255.0f) m_starImageAlpha[1] += fadeinSpeed;

				//効果音を鳴らす
				fadedinSE(prevImageAlpha1, m_starImageAlpha[1]);

				//2つ目の星を描画
				if (m_starNum == 1) m_game->drawImageAlpha(
					L"src\\star_not_achieved_512x512.png",
					Vector2d(180.0f, 270.0f),
					m_starImageAlpha[1],
					Vector2d(120.0f, 120.0f)
				);
				else if (m_starNum == 2 || m_starNum == 3) m_game->drawImageAlpha(
					L"src\\star_achievement_512x512.png",
					Vector2d(180.0f, 270.0f),
					m_starImageAlpha[1], 
					Vector2d(120.0f, 120.0f)
				);

				//2つ目の星が完全に表示されたら
				if (m_starImageAlpha[1] > 255.0f)
				{
					//3つ目の星のアルファ値を保存
					float prevImageAlpha2 = m_starImageAlpha[2];

					//3つ目の星をフェードイン
					if (m_starImageAlpha[2] < 255.0f) m_starImageAlpha[2] += fadeinSpeed;

					//効果音を鳴らす
					fadedinSE(prevImageAlpha2, m_starImageAlpha[2]);

					//3つ目の星を描画
					if (m_starNum == 1 || m_starNum == 2) m_game->drawImageAlpha(
						L"src\\star_not_achieved_512x512.png",
						Vector2d(300.0f, 270.0f),
						m_starImageAlpha[2], 
						Vector2d(120.0f, 120.0f)
					);
					else if (m_starNum == 3) m_game->drawImageAlpha(
						L"src\\star_achievement_512x512.png",
						Vector2d(300.0f, 270.0f),
						m_starImageAlpha[2],
						Vector2d(120.0f, 120.0f)
					);
				}
			}
		}
	}
	else if (m_state == GameState::Over)
	{
		//ゲーム画面の明度を下げる
		m_game->drawRect(
			Box(Vector2d(0.0f, 0.0f),
			(float)m_game->getWidth(),
			(float)m_game->getHeight()),
			RGB(10, 10, 10), 100,
			RGB(10, 10, 10), 100, 
			3, true
		);

		//ゲームオーバー画面の枠
		m_game->draw9SliceImage(
			L"src\\button_square_red_128x128.png",
			Box(Vector2d(m_game->getWidth() / 2 - 200.0f, m_game->getHeight() / 2 - 200.0f), 400.0f, 300.0f),
			10
		);

		//UIテキストを描画
		m_game->drawCustomString(
			L"Game Over!",
			Vector2d((float)(m_game->getWidth() / 2), 240.0f),
			64, L"えるまー", 
			RGB(0, 0, 0), 255,
			RGB(255, 255, 255), 255,
			5, true, true
		);
		m_game->drawCustomString(
			L"ホーム",
			Vector2d(gameOverBtn[0].box.pos.x + gameOverBtn[0].box.width / 2.0f, gameOverBtn[0].box.pos.y + 100.0f),
			25, L"えるまー",
			RGB(0, 0, 0), 255,
			RGB(255, 255, 255), 255,
			3, true, true
		);
		m_game->drawCustomString(
			L"リスタート",
			Vector2d(gameOverBtn[1].box.pos.x + gameOverBtn[1].box.width / 2.0f, gameOverBtn[1].box.pos.y + 100.0f),
			25, L"えるまー",
			RGB(0, 0, 0), 255,
			RGB(255, 255, 255), 255,
			3, true, true
		);

		//ゲームオーバー画面のボタン描画
		m_game->drawButtons(gameOverBtn.data(), (int)(gameOverBtn.size()));
	}
	else if (m_state == GameState::Pause)
	{
		//ゲーム画面の明度を下げる
		m_game->drawRect(
			Box(Vector2d(0.0f, 0.0f), (float)m_game->getWidth(), (float)m_game->getHeight()),
			RGB(10, 10, 10), 100,
			RGB(10, 10, 10), 100,
			3, true
		);

		//ポーズ画面の枠
		m_game->draw9SliceImage(
			L"src\\button_square_blue_128x128.png",
			Box(Vector2d(m_game->getWidth() / 2 - 200.0f, m_game->getHeight() / 2 - 200.0f), 400.0f, 300.0f),
			10
		);

		//UIテキストを描画
		m_game->drawCustomString(
			L"ポーズ中", 
			Vector2d((float)(m_game->getWidth() / 2), 240.0f),
			64, L"えるまー", 
			RGB(255, 20, 20), 255,
			RGB(255, 255, 255), 255, 
			5, true, true
		);
		m_game->drawCustomString(
			L"ホーム",
			Vector2d(pauseBtn[0].box.pos.x + pauseBtn[0].box.width / 2.0f, pauseBtn[0].box.pos.y + 100.0f),
			25,L"えるまー",
			RGB(255, 255, 255), 255,
			RGB(0, 0, 100), 255,
			3, true, true
		);
		m_game->drawCustomString(
			L"リスタート",
			Vector2d(pauseBtn[1].box.pos.x + pauseBtn[1].box.width / 2.0f, pauseBtn[1].box.pos.y + 100.0f),
			25, L"えるまー",
			RGB(255, 255, 255), 255,
			RGB(0, 0, 100), 255,
			3, true, true
		);
		m_game->drawCustomString(
			L"遊び方",
			Vector2d(pauseBtn[2].box.pos.x + pauseBtn[2].box.width / 2.0f, pauseBtn[2].box.pos.y + 100.0f),
			25, L"えるまー",
			RGB(255, 255, 255), 255,
			RGB(0, 0, 100), 255,
			3, true, true
		);

		//ポーズ画面のボタン描画
		m_game->drawButtons(pauseBtn.data(), (int)(pauseBtn.size()));
	}
	else if (m_state == GameState::Explanation)
	{
		//ゲーム画面の明度を下げる
		m_game->drawRect(
			Box(Vector2d(0.0f, 0.0f), (float)m_game->getWidth(), (float)m_game->getHeight()),
			RGB(10, 10, 10), 100, 
			RGB(10, 10, 10), 100,
			3, true
		);

		if (!isActiveExplanationControll && !isActiveExplanationRule)
		{
			//説明画面の枠
			m_game->draw9SliceImage(
				L"src\\button_square_green_128x128.png",
				Box(Vector2d(m_game->getWidth() / 2 - 200.0f, m_game->getHeight() / 2 - 200.0f), 400.0f, 350.0f),
				10
			);

			//UIテキストを描画
			m_game->drawCustomString(
				L"遊び方",
				Vector2d((float)(m_game->getWidth() / 2), 220.0f),
				64, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(255, 255, 255), 255,
				5, true, true
			);

			//説明画面のボタン描画
			m_game->drawButtons(explanationBtn.data(), (int)(explanationBtn.size()), true, 10);		
		}
		else if (isActiveExplanationControll)
		{
			//操作説明画面の枠
			m_game->draw9SliceImage(
				L"src\\button_square_green_128x128.png",
				Box(Vector2d((float)(m_game->getWidth() / 2) - 230.0f,(float)(m_game->getHeight() / 2) - 350.0f), 460.0f, 660.0f),
				10
			);

			//UIテキストを描画
			m_game->drawCustomString(
				L"操作方法",
				Vector2d((float)(m_game->getWidth() / 2), 50.0f),
				50, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(255, 255, 255), 255,
				5, true, true
			);

			//操作説明画像を描画
			m_explanationControllBG[explanationControllImageIndex].draw();

			//UI枠を描画
			m_game->drawRect(
				Box(Vector2d(0.0f, 690.0f), 140.0f, 50.0f),
				RGB(10, 10, 10), 200, 
				RGB(10, 10, 10), 0,
				0, true
			);

			//UI画像を描画
			m_game->drawImage(
				L"src\\key_Esc_362x362.png", 
				Vector2d(5.0f, 695.0f), 
				ZeroVec2d,
				Vector2d(40.0f, 40.0f)
			);

			//UIテキストを描画
			m_game->drawCustomString(
				L"戻る", 
				Vector2d(65.0f, 700.0f),
				32, L"えるまー", 
				RGB(255, 255, 255), 255,
				RGB(50, 50, 50), 255,
				3, true
			);

			m_game->drawButtons(explanationControllBtn.data(), (int)(explanationControllBtn.size()), true, 10);
		}
		else if (isActiveExplanationRule)
		{
			//操作説明画面の枠
			m_game->draw9SliceImage(
				L"src\\button_square_green_128x128.png",
				Box(Vector2d((float)(m_game->getWidth() / 2) - 230.0f, (float)(m_game->getHeight() / 2) - 350.0f), 460.0f, 660.0f),
				10
			);

			//UIテキストを描画
			m_game->drawCustomString(
				L"ルール",
				Vector2d((float)(m_game->getWidth() / 2), 50.0f),
				50, L"えるまー",
				RGB(255, 20, 20), 255,
				RGB(255, 255, 255), 255,
				5, true, true
			);

			//ゲームルール説明画像を描画
			m_explanationRuleBG[explanationRuleImageIndex].draw();

			//UI枠を描画
			m_game->drawRect(
				Box(Vector2d(0.0f, 690.0f), 140.0f, 50.0f),
				RGB(10, 10, 10), 200,
				RGB(10, 10, 10), 0,
				0, true
			);

			//UI画像を描画
			m_game->drawImage(
				L"src\\key_Esc_362x362.png", 
				Vector2d(5.0f, 695.0f),
				ZeroVec2d, 
				Vector2d(40.0f, 40.0f)
			);
			
			//UIテキストを描画
			m_game->drawCustomString(
				L"戻る", 
				Vector2d(65.0f, 700.0f), 
				32, L"えるまー", 
				RGB(255, 255, 255), 255,
				RGB(50, 50, 50), 255,
				3, true
			);

			m_game->drawButtons(explanationRuleBtn.data(), (int)(explanationRuleBtn.size()), true, 10);
		}
	}

	//ゲーム中にポーズするためのキーと枠を描画
	//ゲーム状態をPlayからPause、PauseからPlayにするキーが同じなので、まとめて書いてる
	if (m_state == GameState::Play || m_state == GameState::Pause || (m_state == GameState::Explanation && !isActiveExplanationControll && !isActiveExplanationRule))
	{
		//UI枠を描画
		m_game->drawRect(
			Box(Vector2d(130.0f, 690.0f), 220.0f, 50.0f), 
			RGB(10, 10, 10), 200,
			RGB(10, 10, 10), 0,
			0, true
		);

		//UI画像を描画
		m_game->drawImage(
			L"src\\key_Esc_362x362.png",
			Vector2d(135.0f, 695.0f),
			ZeroVec2d,
			Vector2d(40.0f, 40.0f)
		);
	}
	//PlayでのUIテキスト
	if (m_state == GameState::Play)
	{
		m_game->drawCustomString(
			L"ポーズ画面",
			Vector2d(180.0f, 700.0f),
			32, L"えるまー",
			RGB(255, 255, 255), 255,
			RGB(50, 50, 50), 255,
			3, true
		);
	}
	//PauseでのUIテキスト
	else if (m_state == GameState::Pause)
	{
		m_game->drawCustomString(
			L"閉じる", 
			Vector2d(210.0f, 700.0f), 
			32, L"えるまー", 
			RGB(255, 255, 255), 255,
			RGB(50, 50, 50), 255, 
			3, true
		);
	}
	//ExplanationでのUIテキスト
	else if (m_state == GameState::Explanation && !isActiveExplanationControll && !isActiveExplanationRule)
	{
		m_game->drawCustomString(
			L"戻る", 
			Vector2d(210.0f, 700.0f),
			32, L"えるまー", 
			RGB(255, 255, 255), 255,
			RGB(50, 50, 50), 255,
			3, true
		);
	}

#ifdef _DEBUG
	//debug();
#endif // DEBUG
}

void BilliardScene::debug()
{
	//メモリ使用率（MB）
	double memoryMB = getProcessMemoryMB();
	m_game->drawString(
		L"メモリ使用率: %.2fMB",
		memoryMB, 
		Vector2d(100.0f, 100.0f), 
		RGB(255, 30, 30), 35
	);

	//CPU使用率（％）
	double cpuUsagePercent = getProcessCPUPercent();
	m_game->drawString(
		L"CPU使用率: %.2f％",
		cpuUsagePercent, 
		Vector2d(100.0f, 150.0f),
		RGB(255, 30, 30), 35
	);

	//GPU使用率（％）
	double gpuUsagePercent = getProcessGPUPercent();
	m_game->drawString(
		L"GPU使用率: %.f％", 
		gpuUsagePercent,
		Vector2d(100.0f, 200.0f), 
		RGB(255, 30, 30), 35
	);
}

void BilliardScene::setupStage(int stageIndex)
{
	//ステージのリスタート、次のステージに移行をするのに今のステージインデックスが必要となるから、ここで保存する
	m_currentStageIndex = stageIndex;
	if (m_currentStageIndex == -1) return;


	//※ステージ数を8個から変更する場合は、ここのコードも変更する必要がある
	switch (m_currentStageIndex)
	{
	case 0:
	{
		//ステージ1

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage00.csv";
		const BallState ballstate = BallState::Normal;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 10;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 6;
		break;
	}

	case 1:
	{
		//ステージ2

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage01.csv";
		const BallState ballstate = BallState::Light;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 8;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 3;
		break;
	}

	case 2:
	{
		//ステージ3

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage02.csv";
		const BallState ballstate = BallState::Swap;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 5;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 3;
		break;
	}

	case 3:
	{
		//ステージ4

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage03.csv";
		const BallState ballstate = BallState::Swap;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 5;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 2;
		break;
	}

	case 4:
	{	
		//ステージ5

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage04.csv";
		const BallState ballstate = BallState::Swap;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 1;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 0;
		break;
	}

	case 5:
	{
		//ステージ6

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage05.csv";
		const BallState ballstate = BallState::Swap;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 2;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 0;
		break;
	}

	case 6:
	{
		//ステージ7

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage06.csv";
		const BallState ballstate = BallState::Normal;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 2;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 1;
		break;
	}

	case 7:
	{
		//ステージ8

		const std::wstring stageFilePath = L"src\\MasSwapBilliard_Stage07.csv";
		const BallState ballstate = BallState::Swap;

		//ステージの読み込み
		if (!loadStageFromCSV(stageFilePath)) throw std::exception();

		//的球の初期ステータス
		m_player->setBallState(ballstate);

		//初期ショット数
		m_maxShots = 13;
		m_remainingShots = m_maxShots;

		//ノルマショット数
		m_quotaRemainingShots = 3;

		//最終ステージには、次のステージに移行するボタンが必要ないので削除する
		gameClearBtn.clear();

		//新しくステージ選択に戻るボタンとリスタートボタンを作る
		gameClearBtn.emplace_back(
			Button(Box(Vector2d(140.0f, 440.0f), 80.0f, 80.0f),
				Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
				L"src\\button_home_128x128.png",
				RGB(180, 180, 180),
				RGB(255, 0, 0),
				RGB(255, 0, 0))
		);
		gameClearBtn.emplace_back(
			Button(Box(Vector2d(260.0f, 440.0f), 80.0f, 80.0f),
				Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L""),
				L"src\\button_restart_128x128.png", 
				RGB(180, 180, 180),
				RGB(255, 0, 0), 
				RGB(255, 0, 0))
		);

		break;
	}

	default:
		break;
	}
}

//true : 正常に終了
//false : 途中で終了
bool BilliardScene::loadStageFromCSV(const std::wstring& filePath)
{
	std::ifstream file(filePath);
	if (!file.is_open())
	{
		//ファイルが見つからない場合
		return false;
	}

	//Tiled のタイルサイズ（画像の幅・高さ）
	const float tileSize = BallRadius * 2.0f;       
	//ビリヤード台の左上の描画開始位置 X
	const float offsetX = 56.0f;			
	//ビリヤード台の左上の描画開始位置 Y
	const float offsetY = 156.0f;				    

	std::string line;
	int gridY = 0; //行番号

	//1行ずつ読み込む
	while (std::getline(file, line))
	{
		//末尾の \r (改行コード) を除去（Windows改行対策）
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}

		std::stringstream ss(line);
		std::string token;

		//列番号
		int gridX = 0; 

		//カンマ区切りで数値を1つずつ取り出す
		while (std::getline(ss, token, ','))
		{
			if (!token.empty())
			{
				int tileID = std::stoi(token);

				//タイル中央のワールド座標を計算
				Vector2d spawnPos(
					offsetX + gridX * tileSize + tileSize * 0.5f,
					offsetY + gridY * tileSize + tileSize * 0.5f
				);

				//CSVデータを基に、球を配置する
				switch (tileID)
				{

				case -1:
				{
					//空のマス（何も生成しない）
					break;
				}

				case 0:
				{
					//手球（白色）を生成
					m_player = std::make_unique<PlayerBall>(
						this,
						L"src\\ball_player_64x64.png",
						BallRadius, 
						PlayerColor, 
						spawnPos,
						ZeroVec2d,
						true
					);
					m_player->setBallNumber(BallNumber::None);
					break;
				}

				case 1:
				{
					//的球（黄色）を生成
					BallActor* ball = new BallActor(
						this,
						L"src\\ball_01_64x64.png", 
						BallRadius, 
						BallColor, 
						spawnPos,
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number01);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 2:
				{
					//的球（青色）を生成
					BallActor* ball = new BallActor(
						this, 
						L"src\\ball_02_64x64.png", 
						BallRadius,
						BallColor,
						spawnPos,
						ZeroVec2d, 
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number02);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 3:
				{
					//的球（赤色）を生成
					BallActor* ball = new BallActor(
						this,
						L"src\\ball_03_64x64.png", 
						BallRadius,
						BallColor, 
						spawnPos, 
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number03);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 4:
				{
					//的球（紫色）を生成
					BallActor* ball = new BallActor(
						this,
						L"src\\ball_04_64x64.png", 
						BallRadius,
						BallColor,
						spawnPos, 
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number04);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 5:
				{
					//的球（紫色）を生成
					BallActor* ball = new BallActor(
						this,
						L"src\\ball_05_64x64.png", 
						BallRadius,
						BallColor, 
						spawnPos,
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number05);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 6:
				{
					//的球（緑色）を生成
					BallActor* ball = new BallActor(
						this,
						L"src\\ball_06_64x64.png",
						BallRadius,
						BallColor,
						spawnPos, 
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number06);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 7:
				{
					//的球（濃い赤色）を生成
					BallActor* ball = new BallActor(
						this, 
						L"src\\ball_07_64x64.png",
						BallRadius,
						BallColor,
						spawnPos, 
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number07);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 8:
				{
					//的球（黒色）を生成
					BallActor* ball = new BallActor(
						this, 
						L"src\\ball_08_64x64.png",
						BallRadius,
						BallColor,
						spawnPos, 
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number08);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 9:
				{
					//的球（黄色のライン）を生成
					BallActor* ball = new BallActor(
						this, 
						L"src\\ball_09_64x64.png", 
						BallRadius,
						BallColor, 
						spawnPos, 
						ZeroVec2d, 
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::Number09);
					m_balls.push_back(ball);
					m_normalBallNum++;

					break;
				}

				case 10:
				{
					//特殊能力付きの的球（やじるし）を生成
					BallActor* ball = new BallActor(
						this,
						L"src\\ball_original_next_64x64.png", 
						BallRadius, 
						BallColor,
						spawnPos, 
						ZeroVec2d, 
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::SpecialNext);
					m_balls.push_back(ball);
					break;
				}

				case 11:
				{
					//特殊能力付きの的球（バッテンマーク）を生成
					BallActor* ball = new BallActor(
						this, 
						L"src\\ball_original_dame_64x64.png",
						BallRadius,
						BallColor,
						spawnPos,
						ZeroVec2d,
						true
					);
					if (!ball->isEnabled()) throw std::exception();
					ball->setBallNumber(BallNumber::SperialBatu);
					m_balls.push_back(ball);
					break;
				}

				default:
					break;
				}
			}
			gridX++;
		}
		gridY++;
	}

	file.close();

	return true;
}

void BilliardScene::drawGuideLine(BallActor* player, float angleDeg)
{
	//ショット角度（ラジアン）
	float rad = deg2rad(angleDeg);		
	//ショット方向
	Vector2d dir = unitVecAngle(rad);						

	//プレイヤーの中心座標
	Vector2d centerPos = player->getPos();	
	//予想線のスタート地点
	Vector2d visualOrigin = centerPos + dir * BallRadius;	
	//プレイヤーの半径
	float playerRadius = BallRadius;						

	//各オブジェクトへの最短距離
	//オブジェクトとの初期距離
	float initDist = 999999.0f;						

	//接触した的球との距離
	float hitDistBall = initDist;				
	//接触した的球のポインタ
	BallActor* hitBall = nullptr;							
	
	//接触した壁との距離
	float hitDistBlock = initDist;					
	//壁と接触後の反射ベクトル
	Vector2d hitBlockNormal = ZeroVec2d;					
	
	//接触したポケットとの距離
	float hitDistPocket = initDist;			
	//接触したポケットのポインタ
	BallActor* hitPocket = nullptr;							

	//ポケットとの交差判定
	for (Actor* actor : m_pockets)
	{
		BallActor* pocket = (BallActor*)actor;
		float dist = 0.0f;
		if (intersectRayCircle(centerPos, dir, pocket->getPos(), PocketRadius, dist))
		{
			if (dist > 0.01f && dist < hitDistPocket)
			{
				hitDistPocket = dist;
				hitPocket = pocket;
			}
		}
	}

	//的球との交差判定
	for (Actor* actor : m_balls)
	{
		BallActor* target = (BallActor*)actor;
		if (target->isDead()) continue;
		float dist = 0.0f;
		if (intersectRayCircle(centerPos, dir, target->getPos(), playerRadius + BallRadius, dist))
		{
			if (dist > 0.01f && dist < hitDistBall)
			{
				hitDistBall = dist;
				hitBall = target;
			}
		}
	}

	//壁との交差判定
	for (Actor* actor : m_blocks)
	{
		BlockActor* block = (BlockActor*)actor;
		if (block->isDead()) continue;
		float dist = 0.0f;
		Vector2d normal;
		if (intersectRayRoundedBox(centerPos, dir, block->getBox(), playerRadius, dist, normal))
		{
			if (dist > -1.0f && dist < hitDistBlock)
			{
				hitDistBlock = (std::max)(0.0f, dist);
				hitBlockNormal = normal;
			}
		}
	}

	//純粋に一番近いものを最終ヒット先とする
	RaycastHit finalHit;
	finalHit.hit = false;
	bool isPocket = false;

	//各オブジェクトとの距離で最小のものを選ぶ
	float minDist = (std::min)({ hitDistPocket, hitDistBall, hitDistBlock });
	
	if (minDist < initDist)
	{
		finalHit.hit = true;
		finalHit.distance = minDist;
		
		//ポケットとの距離が一番小さいとき
		if (minDist == hitDistPocket)
		{
			isPocket = true;
			finalHit.hitPos = hitPocket->getPos();
			finalHit.targetBall = nullptr;
		}
		//的球との距離が一番小さいとき
		else if (minDist == hitDistBall)
		{
			finalHit.hitPos = centerPos + dir * hitDistBall;
			finalHit.normalPos = normalize(finalHit.hitPos - hitBall->getPos());
			finalHit.targetBall = hitBall;
		}
		//壁との距離が一番小さいとき
		else if (minDist == hitDistBlock)
		{
			finalHit.hitPos = centerPos + dir * hitDistBlock;
			finalHit.normalPos = hitBlockNormal;
			finalHit.targetBall = nullptr;
		}
	}

	//描画処理
	if (finalHit.hit)
	{
		//ポケットと接触したとき
		if (isPocket)
		{
			//プレイヤーからポケットまでの線を描画
			m_game->drawLine(visualOrigin, finalHit.hitPos, RGB(0, 0, 0), 3, true);
			
			//接触したポケットがわかるように円でマークする
			m_game->drawCircle(
				Circle(finalHit.hitPos, PocketRadius),
				RGB(255, 0, 0), 120, 
				RGB(255, 255, 255),
				255, 2, true
			);
		}
		//的球と接触したとき
		else
		{
			//的球までの距離
			Vector2d lineEnd = finalHit.hitPos - dir * playerRadius;
			
			//プレイヤーから接触した的球まで線を描画
			m_game->drawLine(visualOrigin, lineEnd, RGB(0, 0, 0), 3, true);
			
			//的球と接触するときのプレイヤー位置を表示
			m_game->drawCircle(
				Circle(finalHit.hitPos, playerRadius),
				RGB(255, 255, 255), 0,
				RGB(0, 0, 0), 255, 
				2, true
			);

			//プレイヤーの重さに応じて、予想線の長さを変更する
			if (finalHit.targetBall != nullptr)
			{
				//プレイヤーの重さ
				float m1 = player->getMass();				
				//接触した的球の重さ
				float m2 = finalHit.targetBall->getMass();			
				//反発係数
				const float restitution = finalHit.targetBall->getRestitution();	

				//接触した的球の法線ベクトルを正規化する
				Vector2d normal = normalize(finalHit.targetBall->getPos() - finalHit.hitPos);

				//プレイヤーの移動ベクトルと正規化した法線ベクトルの内積を求めて、衝突の勢いを求める
				float vn = -(dir.x * normal.x + dir.y * normal.y);
				
				//力積の公式から、弾き返す力の大きさを求める
				float impulse = -(1.0f + restitution) * vn / ((1.0f / m1) + (1.0f / m2));
			
				//正規化した法線ベクトルと弾き返す力の大きさをかけて、力のベクトルを出す
				Vector2d impulseVec = normal * impulse;

				//力積を質量で割ってプレイヤー速度ベクトルを求め、初期速度（dir * 1.0f）から引く
				Vector2d playerDeflectVel = dir - impulseVec * (1.0f / m1);
				
				//力のベクトルから的球の速度ベクトルを求める
				Vector2d targetBallVel = impulseVec * (1.0f / m2);

				//予想線の基本となる長さ
				const float baseLineLength = 80.0f;

				//三平方の定理を使って、的球の速度ベクトルの長さを求める
				float targetSpeed = sqrtf(targetBallVel.x * targetBallVel.x + targetBallVel.y * targetBallVel.y);
				if (targetSpeed > 0.001f)
				{
					//的球の速度ベクトルを正規化して、方向ベクトルを求める
					Vector2d targetDir = targetBallVel * (1.0f / targetSpeed);
					
					//接触した的球の予想線を描画
					m_game->drawLine(
						finalHit.targetBall->getPos(),
						finalHit.targetBall->getPos() + targetDir * (baseLineLength * targetSpeed),
						RGB(255, 0, 0), 3, true
					);
				}

				//三平方の定理を使って、プレイヤーの速度ベクトルの長さを求める
				float playerSpeed = sqrtf(
					playerDeflectVel.x * playerDeflectVel.x + playerDeflectVel.y * playerDeflectVel.y
				);
				if (playerSpeed > 0.001f)
				{
					//プレイヤーの速度ベクトルを正規化して、方向ベクトルを求める
					Vector2d playerDir = playerDeflectVel * (1.0f / playerSpeed);

					//プレイヤーの予想線を描画
					m_game->drawLine(
						finalHit.hitPos,
						finalHit.hitPos + playerDir * (baseLineLength * playerSpeed),
						RGB(255, 255, 0), 3, true
					);
				}
			}
			//壁と接触したとき
			else
			{
				//壁に反射後の方向ベクトルを求める
				Vector2d reflectDir = dir - finalHit.normalPos * 2.0f * (dir.x * finalHit.normalPos.x + dir.y * finalHit.normalPos.y);
				
				//跳ね返った後の予想線を描画
				m_game->drawLine(finalHit.hitPos, finalHit.hitPos + reflectDir * 60.0f, RGB(255, 255, 0), 3, true);
			}
		}
	}
	//オブジェクトと接触していなとき
	else
	{
		//予想線の長さ
		float lineLenght = 300.0f;

		//予想線を描画
		m_game->drawLine(visualOrigin, visualOrigin + dir * lineLenght, RGB(255, 255, 255), 3, true);
	}
}

void BilliardScene::drawSwapGuideLine(BallActor* player, float angleDeg)
{
	//ショット角度（ラジアン）
	float rad = deg2rad(angleDeg);
	
	//ショット方向
	Vector2d dir = unitVecAngle(rad);

	//プレイヤーの中心座標
	Vector2d centerPos = player->getPos();
	//予想線のスタート地点
	Vector2d visualOrigin = centerPos + dir * BallRadius;
	//プレイヤーの半径
	float playerRadius = BallRadius;

	//各オブジェクトへの最短距離
	//オブジェクトの初期距離
	float initDist = 999999.0f;
	
	//接触した的球との距離
	float hitDistBall = initDist;
	//接触した的球のポインタ
	BallActor* hitBall = nullptr;

	//接触した壁との距離
	float hitDistBlock = initDist;
	//壁と接触後の反射ベクトル
	Vector2d hitBlockNormal = ZeroVec2d;

	//接触したポケットとの距離
	float hitDistPocket = initDist;
	//接触したポケットのポインタ
	BallActor* hitPocket = nullptr;

	//ポケットとの交差判定
	for (Actor* actor : m_pockets)
	{
		BallActor* Pocket = (BallActor*)actor;
		float dist = 0.0f;
		if (intersectRayCircle(centerPos, dir, Pocket->getPos(), PocketRadius, dist))
		{
			if (dist > 0.01f && dist < hitDistPocket)
			{
				hitDistPocket = dist;
				hitPocket = Pocket;
			}
		}
	}

	//的球との交差判定
	for (auto actor : m_balls)
	{
		BallActor* target = (BallActor*)actor;
		if (target->isDead()) continue;

		float dist = 0.0f;
		if (intersectRayCircle(centerPos, dir, target->getPos(), playerRadius + BallRadius, dist))
		{
			if (dist > 0.01f && dist < hitDistBall)
			{
				hitDistBall = dist;
				hitBall = target;
			}
		}
	}

	//壁との交差判定
	for (Actor* actor : m_blocks)
	{
		BlockActor* block = (BlockActor*)actor;
		if (block->isDead()) continue;

		float dist = 0.0f;
		Vector2d normal;
		if (intersectRayRoundedBox(centerPos, dir, block->getBox(), playerRadius, dist, normal))
		{
			if (dist > -1.0f && dist < hitDistBlock)
			{
				hitDistBlock = (std::max)(0.0f, dist);
				hitBlockNormal = normal;
			}
		}
	}

	//純粋に一番近いものを最終ヒット先とする
	RaycastHit finalHit;
	finalHit.hit = false;
	bool isPocket = false;

	//各オブジェクトとの距離で最小のものを選ぶ
	float minDist = (std::min)({ hitDistPocket, hitDistBall, hitDistBlock });

	if (minDist < initDist)
	{
		finalHit.hit = true;
		finalHit.distance = minDist;

		//ポケットとの距離が一番小さいとき
		if (minDist == hitDistPocket)
		{
			isPocket = true;
			finalHit.hitPos = hitPocket->getPos();
			finalHit.targetBall = nullptr;
		}
		//的球との距離が一番小さいとき
		else if (minDist == hitDistBall)
		{
			finalHit.hitPos = centerPos + dir * hitDistBall;
			finalHit.normalPos = normalize(finalHit.hitPos - hitBall->getPos());
			finalHit.targetBall = hitBall;
		}
		//壁との距離が一番小さいとき
		else if (minDist == hitDistBlock)
		{
			finalHit.hitPos = centerPos + dir * hitDistBlock;
			finalHit.normalPos = hitBlockNormal;
			finalHit.targetBall = nullptr;
		}
	}

	//描画処理
	if (finalHit.hit)
	{
		//ポケットと接触したとき
		if (isPocket)
		{
			//プレイヤーからポケットまでの線を描画
			m_game->drawLine(visualOrigin, finalHit.hitPos, RGB(0, 255, 255), 3, true);

			//的球と接触するときのプレイヤー位置を表示
			m_game->drawCircle(
				Circle(finalHit.hitPos, PocketRadius),
				RGB(255, 0, 0), 120,
				RGB(0, 255, 255), 255,
				2, true
			);
		}
		//的球と接触したとき
		else
		{
			//的球までの距離
			Vector2d lineEnd = finalHit.hitPos - dir * playerRadius;

			//プレイヤーから接触した的球まで線を描画
			m_game->drawLine(visualOrigin, lineEnd, RGB(0, 255, 255), 3, true);

			if (finalHit.targetBall != nullptr)
			{
				//接触した的球の中心座標
				Vector2d targetPos = finalHit.targetBall->getPos();

				//スワップする的球を円でマークする
				m_game->drawCircle(
					Circle(targetPos, playerRadius), 
					RGB(255, 100, 100), 50,
					RGB(255, 0, 0), 255,
					3, true
				);

				//的球と接触するときのプレイヤー位置を表示
				m_game->drawCircle(
					Circle(finalHit.hitPos, playerRadius),
					RGB(255, 255, 150), 50, 
					RGB(255, 255, 0), 255,
					3, true
				);

				m_game->drawLine(finalHit.hitPos, targetPos, RGB(0, 200, 255), 2, true);

				//プレイヤーの重さ
				float m1 = player->getMass();
				//接触した的球の重さ
				float m2 = finalHit.targetBall->getMass();
				//反発係数
				const float restitution = finalHit.targetBall->getRestitution();

				//接触した的球の法線ベクトルを正規化する
				Vector2d normal = normalize(targetPos - finalHit.hitPos);

				//プレイヤーの移動ベクトルと正規化した法線ベクトルの内積を求めて、衝突の勢いを求める
				float vn = -(dir.x * normal.x + dir.y * normal.y);

				//力積の公式から、弾き返す力の大きさを求める
				float impulse = -(1.0f + restitution) * vn / ((1.0f / m1) + (1.0f / m2));

				//正規化した法線ベクトルと弾き返す力の大きさをかけて、力のベクトルを出す
				Vector2d impulseVec = normal * impulse;

				//力積を質量で割ってプレイヤー速度ベクトルを求め、初期速度（dir * 1.0f）から引く
				Vector2d playerDeflectVel = dir - impulseVec * (1.0f / m1);

				//力のベクトルから的球の速度ベクトルを求める
				Vector2d targetBallVel = impulseVec * (1.0f / m2);

				//予想線の基本となる長さ
				const float baseLineLength = 80.0f;

				//三平方の定理を使って、的球の速度ベクトルの長さを求める
				float targetSpeed = sqrtf(targetBallVel.x * targetBallVel.x + targetBallVel.y * targetBallVel.y);
				if (targetSpeed > 0.001f)
				{
					//的球の速度ベクトルを正規化して、方向ベクトルを求める
					Vector2d targetDir = targetBallVel * (1.0f / targetSpeed);

					//接触した的球の予想線を描画
					m_game->drawLine(
						targetPos,
						targetPos + targetDir * (baseLineLength * targetSpeed),
						RGB(255, 255, 0), 3, true
					);
				}

				//三平方の定理を使って、プレイヤーの速度ベクトルの長さを求める
				float playerSpeed = sqrtf(playerDeflectVel.x * playerDeflectVel.x + playerDeflectVel.y * playerDeflectVel.y);
				if (playerSpeed > 0.001f)
				{
					//プレイヤーの速度ベクトルを正規化して、方向ベクトルを求める
					Vector2d playerDir = playerDeflectVel * (1.0f / playerSpeed);

					//プレイヤーの予想線を描画
					m_game->drawLine(
						finalHit.hitPos,
						finalHit.hitPos + playerDir * (baseLineLength * playerSpeed),
						RGB(255, 0, 0), 3, true
					);
				}
			}
			//壁と接触したとき
			else
			{
				//壁と接触するときのプレイヤー位置を表示
				m_game->drawCircle(
					Circle(finalHit.hitPos, playerRadius), 
					RGB(255, 255, 255), 0, 
					RGB(0, 255, 255), 255,
					3, true
				);

				//壁に反射後の方向ベクトルを求める
				Vector2d reflectDir = dir - finalHit.normalPos * 2.0f * (dir.x * finalHit.normalPos.x + dir.y * finalHit.normalPos.y);
				
				//跳ね返った後の予想線を描画
				m_game->drawLine(finalHit.hitPos, finalHit.hitPos + reflectDir * 60.0f, RGB(255, 255, 0), 3, true);
			}
		}
	}
	//オブジェクトと接触していなとき
	else
	{
		//予想線の長さ
		float lineLenght = 300.0f;

		//予想線を描画
		m_game->drawLine(visualOrigin, visualOrigin + dir * lineLenght, RGB(0, 255, 255), 3, true);
	}
}