#include "TitleScene.h"
#include "BilliardScene.h"
#include "Game.h"

#include <algorithm>

TitleScene::TitleScene(Game* game) 
	: Scene(game)
	, m_screenMode(ScreenMode::TitleScene)
	, titleButtonIndex(0)
	, explanationButtonIndex(0) 
	, explanationControllButtonIndex(0)
	, explanationControllImageIndex(0)
	, isActiveExplanationControll(false)
	, explanationRuleButtonIndex(0)
	, explanationRuleImageIndex(0)
	, isActiveExplanationRule(false)
	, stageSelectButtonIndex(0)
{
	//画面サイズ
	int gameWidth = m_game->getWidth();
	int gameHeight = m_game->getHeight();

	//背景画像の読み込み
	m_titleBG.emplace_back(this, L"src\\title_BG_480x740.png");
	//読み込めたか確認
	for (size_t i = 0; i < m_titleBG.size(); ++i)
	{
		if (!m_titleBG[i].isEnabled()) throw std::exception();
	}
	
	//説明画面の画像読み込み
	m_explanationBG.emplace_back(this, L"src\\stageSelect_BG_480x740.png");
	//読み込めたか確認
	for (size_t i = 0; i < m_explanationBG.size(); ++i)
	{
		if (!m_explanationBG[i].isEnabled()) throw std::exception();
	}

	//ゲーム説明画像の読み込み（操作方法）
	m_explanationControllBG.emplace_back(this, L"src\\explanation_image1_480x740.png");
	m_explanationControllBG.emplace_back(this, L"src\\explanation_image2_480x740.png");
	m_explanationControllBG.emplace_back(this, L"src\\explanation_image3_480x740.png");
	//読み込めたか確認
	for (size_t i = 0; i < m_explanationControllBG.size(); ++i)
	{
		if (!m_explanationControllBG[i].isEnabled()) throw std::exception();
	}
	//ゲーム説明画像の読み込み（ルール）
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image4_480x740.png");
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image5_480x740.png");
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image6_480x740.png");
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image7_480x740.png");
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image8_480x740.png");
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image9_480x740.png");
	m_explanationRuleBG.emplace_back(this, L"src\\explanation_image10_480x740.png");
	//読み込めたか確認
	for (size_t i = 0; i < m_explanationRuleBG.size(); ++i)
	{
		if (!m_explanationRuleBG[i].isEnabled()) throw std::exception();
	}
	//ステージ選択画面の背景画像読み込み
	m_stageSelectBG = std::make_unique<SpriteActor>(this, L"src\\stageSelect_BG_480x740.png");
	if (!m_stageSelectBG->isEnabled()) throw std::exception();
	
	//フォントの読み込み
	if (!m_game->loadCustomFont(L"src\\えるまー.ttf")) throw std::exception();

	//BGM再生
	m_sound.setBGMVolume(0.1f);
	m_sound.playBGM(L"src\\Just_Breathe.wav");

	//SE音源読み込み
	m_sound.loadSE(L"src\\ビリヤードのショット.wav");
	m_sound.loadSE(L"src\\ボールがポケットに入る音.wav");
	m_sound.loadSE(L"src\\ボール衝突音.wav");

	//ボタンの初期値
	//タイトル画面のボタン
	titleBtn.emplace_back(
		Button(Box(Vector2d((float)(gameWidth / 2) - 200.0f / 2.0f, 530.0f), 200.0f, 50.0f),
		Text(24, RGB(255, 255, 255), RGB(0, 0, 0), 3, L"えるまー", L"ゲーム開始"),
		L"src\\button_square_gray_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 10))
	);
	titleBtn.emplace_back(
		Button(Box(Vector2d((float)(gameWidth / 2) - 200.0f / 2.0f, 590.0f), 200.0f, 50.0f),
		Text(24, RGB(255, 255, 255), RGB(0, 0, 0), 3, L"えるまー", L"遊び方"),
		L"src\\button_square_gray_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 10))
	);
	titleBtn.emplace_back(
		Button(Box(Vector2d((float)(gameWidth / 2) - 200.0f / 2.0f, 650.0f), 200.0f, 50.0f), 
		Text(24, RGB(255, 255, 255), RGB(0, 0, 0), 3, L"えるまー", L"ゲーム終了"),
		L"src\\button_square_gray_128x128.png", 
		RGB(180, 180, 180), 
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);

	//ボタンのアクションキー設定
	titleBtnConfig.moveActions = {
		{{'W',VK_UP}, -1 },
		{{'S',VK_DOWN},1 }
	};
	//ボタンの決定キー設定
	titleBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//遊び方説明のボタン
	explanationBtn.emplace_back(
		Button(Box(Vector2d(165.0f, 300.0f), 150.0f, 80.0f),
		Text(32, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"操作方法"),
		L"src\\button_square_gray_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);
	explanationBtn.emplace_back(
		Button(Box(Vector2d(165.0f, 500.0f), 150.0f, 80.0f), 
		Text(32, RGB(255, 0, 0), RGB(255,255,255),3, L"えるまー", L"ルール"),
		L"src\\button_square_gray_128x128.png",
		RGB(180, 180, 180), 
		RGB(255, 0, 0),
		RGB(255, 0, 10))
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

	//遊び方説明（操作方法）のボタン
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

	//ステージ選択画面のボタン
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(40.0f, 250.0f), 50.0f, 50.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"01"),
		L"src\\button_square_green_128x128.png", 
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(160.0f, 250.0f), 50.0f, 50.0f), 
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"02"),
		L"src\\button_square_green_128x128.png", 
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(280.0f, 250.0f), 50.0f, 50.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"03"),
		L"src\\button_square_green_128x128.png",
		RGB(180, 180, 180),
		RGB(255, 0, 0), 
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(400.0f, 250.0f), 50.0f, 50.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"04"),
		L"src\\button_square_green_128x128.png",
		RGB(180, 180, 180), 
		RGB(255, 0, 0), 
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(40.0f, 400.0f), 50.0f, 50.0f), 
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"05"),
		L"src\\button_square_green_128x128.png",
		RGB(180, 180, 180), 
		RGB(255, 0, 0), 
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(160.0f, 400.0f), 50.0f, 50.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"06"),
		L"src\\button_square_green_128x128.png", 
		RGB(180, 180, 180), 
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(280.0f, 400.0f), 50.0f, 50.0f), 
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"07"),
		L"src\\button_square_green_128x128.png", 
		RGB(180, 180, 180), 
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);
	stageSelectBtn.emplace_back(
		Button(Box(Vector2d(400.0f, 400.0f), 50.0f, 50.0f),
		Text(24, RGB(255, 0, 0), RGB(255, 255, 255), 3, L"えるまー", L"08"),
		L"src\\button_square_green_128x128.png", 
		RGB(180, 180, 180),
		RGB(255, 0, 0),
		RGB(255, 0, 10))
	);
	
	//ボタンのアクションキー設定
	stageSelectBtnConfig.moveActions = {
		{{'A',VK_LEFT}, -1 },
		{{'D',VK_RIGHT}, 1 },
		{{'W',VK_UP},   -4 },
		{{'S',VK_DOWN},  4 }
	};
	//ボタンの決定キー設定
	stageSelectBtnConfig.decideKeys = {
		VK_SPACE,VK_RETURN
	};

	//ゲームを進行する
	m_isRunning = true;
}

TitleScene::~TitleScene()
{
	
}

void TitleScene::update(float deltaTime)
{
	//キーボードとマウスの取得
	const Keyboard& keyboard = m_game->getKeyboard();
	const Mouse& mouse = m_game->getMouse();

	if (m_screenMode == ScreenMode::TitleScene)
	{
		int decidedButtonIndex = m_game->updateButtons(
			titleBtn,
			titleButtonIndex,
			m_sound, 
			titleBtnConfig
		);

		if (decidedButtonIndex != -1)
		{
			switch (decidedButtonIndex)
			{
			case 0:
				//ステージ選択画面を開く
				m_screenMode = ScreenMode::StageSelectScene;
				break;

			case 1:
				//遊び方を開く
				m_screenMode = ScreenMode::ExplanationScene;
				break;

			case 2:
				//ゲームを強制終了する
				m_isRunning = false;
				break;
			
			default:
				break;
			}
		}
	
	}
	else if(m_screenMode == ScreenMode::ExplanationScene)
	{
		if (!isActiveExplanationControll && !isActiveExplanationRule)
		{
			int decidedButtonIndex = m_game->updateButtons(
				explanationBtn,
				explanationButtonIndex, 
				m_sound,
				explanationBtnConfig
			);

			if (decidedButtonIndex != -1)
			{
				switch (decidedButtonIndex)
				{
				case 0:
					//操作方法の説明画面を開く
					isActiveExplanationControll = true;
					break;

				case 1:
					//ルールの説明画面を開く
					isActiveExplanationRule = true;
					break;

				default:
					break;
				}
			}

			//遊び方から戻る
			if (keyboard.isReleased(VK_ESCAPE))
			{
				m_screenMode = ScreenMode::TitleScene;
				explanationButtonIndex = 0;
				m_sound.setSEVolume(0.2f);
				m_sound.playSE(L"src\\ボール衝突音.wav");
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

			// 操作方法説明画面から戻る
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

			//ルール説明画面から戻る
			if (keyboard.isReleased(VK_ESCAPE))
			{
				explanationRuleImageIndex = 0;
				isActiveExplanationRule = false;
			}
		}
	}
	else if (m_screenMode == ScreenMode::StageSelectScene)
	{
		int decidedButtonIndex = m_game->updateButtons(
			stageSelectBtn, 
			stageSelectButtonIndex,
			m_sound, 
			stageSelectBtnConfig
		);

		if (decidedButtonIndex != -1)
		{
			m_game->requestScene(SceneId::BilliardScene, [decidedButtonIndex](Scene* scene) {

				BilliardScene* bScene = (BilliardScene*)scene;

				//ステージセット
				bScene->setupStage(decidedButtonIndex);
			});
		}

		//ステージ選択画面から戻る
		if (keyboard.isReleased(VK_ESCAPE))
		{
			m_screenMode = ScreenMode::TitleScene;
			m_sound.setSEVolume(0.2f);
			m_sound.playSE(L"src\\ボール衝突音.wav");
		}
	}
}

void TitleScene::draw()
{
	if (m_screenMode == ScreenMode::TitleScene)
	{
		//背景画像を描画
		m_titleBG[0].draw();

		//ボタンを描画
		m_game->drawButtons(titleBtn.data(), (int)(titleBtn.size()), true, 10); 
	}
	else if(m_screenMode == ScreenMode::ExplanationScene)
	{
		//操作方法、ルールどっちの説明画面を開くか選ぶ画面
		if (!isActiveExplanationControll && !isActiveExplanationRule)
		{
			//背景画像を描画
			m_explanationBG[0].draw();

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

			//ボタンを描画
			m_game->drawButtons(explanationBtn.data(), (int)(explanationBtn.size()), true, 10);
			
			//UIテキストを描画
			m_game->drawCustomString(
				L"遊び方", Vector2d((float)(m_game->getWidth() / 2), 150.0f),
				64, L"えるまー",
				RGB(255, 0, 0), 255,
				RGB(255, 255, 255), 255,
				5, true, true
			);
		}
		//操作説明画面
		else if (isActiveExplanationControll)
		{
			//説明画像を描画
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
		//ルール説明画面
		else if (isActiveExplanationRule)
		{
			//説明画像を描画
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
	else if (m_screenMode == ScreenMode::StageSelectScene)
	{
		//ステージ選択の背景を描画
		m_stageSelectBG->draw();

		//ステージ選択ボタンの描画
		m_game->drawButtons(stageSelectBtn.data(), (int)(stageSelectBtn.size()), true, 10);

		//ステージの獲得スターを描画
		for (size_t i = 0; i < stageSelectBtn.size(); ++i)
		{
			//獲得した星が0個の時
			if (m_game->getStageNum(i) == 0)
			{
				m_game->drawImage(
					L"src\\star_not_achieved_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x - 5.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f),
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_not_achieved_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 25.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f),
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_not_achieved_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 55.0f, stageSelectBtn[i].box.pos.y - 20.0f), 
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
			}
			//獲得した星が1個の時
			else if (m_game->getStageNum(i) == 1)
			{
				m_game->drawImage(
					L"src\\star_achievement_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x - 5.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_not_achieved_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 25.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_not_achieved_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 55.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f),
					Vector2d(30.0f, 30.0f)
				);
			}
			//獲得した星が2個の時
			else if (m_game->getStageNum(i) == 2)
			{
				m_game->drawImage(
					L"src\\star_achievement_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x - 5.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_achievement_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 25.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_not_achieved_512x512.png",
					Vector2d(stageSelectBtn[i].box.pos.x + 55.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
			}
			//獲得した星が3個の時
			else if (m_game->getStageNum(i) == 3)
			{
				m_game->drawImage(
					L"src\\star_achievement_512x512.png",
					Vector2d(stageSelectBtn[i].box.pos.x - 5.0f, stageSelectBtn[i].box.pos.y - 20.0f), 
					Vector2d(-15.0f, -15.0f), 
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_achievement_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 25.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f),
					Vector2d(30.0f, 30.0f)
				);
				m_game->drawImage(
					L"src\\star_achievement_512x512.png", 
					Vector2d(stageSelectBtn[i].box.pos.x + 55.0f, stageSelectBtn[i].box.pos.y - 20.0f),
					Vector2d(-15.0f, -15.0f),
					Vector2d(30.0f, 30.0f)
				);
			}
		}

		//UI枠を描画
		m_game->drawRect(
			Box(Vector2d(0.0f, 620.0f), 480.0f, 140.0f),
			RGB(255, 255, 255), 220, 
			RGB(10, 10, 10), 0,
			0, true
		);

		//UI画像を描画
		m_game->drawImage(
			L"src\\key_W_362x362.png",
			Vector2d(60.0f, 640.0f), 
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_A_362x362.png",
			Vector2d(30.0f,  670.0f), 
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_S_362x362.png", 
			Vector2d(60.0f, 670.0f),
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_D_362x362.png",
			Vector2d(90.0f, 670.0f), 
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_up_arrow_362x362.png", 
			Vector2d(200.0f, 640.0f),
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_left_arrow_362x362.png", 
			Vector2d(170.0f, 670.0f), 
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_down_arrow_362x362.png", 
			Vector2d(200.0f, 670.0f),
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_right_arrow_362x362.png",
			Vector2d(230.0f, 670.0f), 
			ZeroVec2d, 
			Vector2d(30.0f, 30.0f)
		);
		m_game->drawImage(
			L"src\\key_space_976x308.png", 
			Vector2d(315.0f, 660.0f), 
			ZeroVec2d, 
			Vector2d(93.0f, 30.0f)
		);

		//UIテキストを描画
		m_game->drawCustomString(
			L"or", 
			Vector2d(130.0f, 660.0f),
			32, L"えるまー", 
			RGB(0, 0, 0), 255,
			RGB(0, 0, 0), 255, 
			0, true
		);
		m_game->drawCustomString(
			L"移動", Vector2d(110.0f, 700.0f), 
			32, L"えるまー", 
			RGB(255, 0, 0), 255,
			RGB(0, 0, 0), 255,
			3, true
		);
		m_game->drawCustomString(
			L"決定", 
			Vector2d(330.0f, 700.0f),
			32, L"えるまー",
			RGB(255, 0, 0), 255,
			RGB(0, 0, 0), 255,
			3, true
		);
		m_game->drawCustomString(
			L"ステージ選択", Vector2d((float)(m_game->getWidth() / 2), 100.0f),
			64, L"えるまー",
			RGB(255, 0, 0), 255,
			RGB(255, 255, 255), 255,
			5, true, true
		);
	}
}

void TitleScene::debug()
{

}