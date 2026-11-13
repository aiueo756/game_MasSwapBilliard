#pragma once

#include "Scene.h"
#include "GameUtil.h"
#include "SpriteActor.h"
#include "SoundActor.h"

class TitleScene : public Scene
{
public:
	TitleScene(class Game* game);
	~TitleScene();

	void update(float deltaTime) override;
	void draw() override;

	//画面モード
	enum class ScreenMode
	{
		TitleScene			//タイトル画面
		, ExplanationScene	//遊び方画面
		, StageSelectScene	//ステージ選択画面
	};
	void setScreenMode(ScreenMode screenMode) { m_screenMode = screenMode; }
private:
	void debug()override;

	//現在のスクリーンモード
	ScreenMode m_screenMode;

	//タイトル画面のボタン
	//ボタン
	std::vector<Button> titleBtn;
	//ボタンインデックス
	int titleButtonIndex;
	//ボタン設定
	ButtonConfig titleBtnConfig;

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
	//操作説明画像用のインデックス
	int explanationControllImageIndex;
	//操作説明画面のアクティブ状態
	bool isActiveExplanationControll;

	//遊び方（ルール説明）
	//ボタン
	std::vector<Button> explanationRuleBtn;
	//ボタンインデックス
	int explanationRuleButtonIndex;
	//ボタン設定
	ButtonConfig explanationRuleBtnConfig;
	//ルール説明画像用のインデックス
	int explanationRuleImageIndex;
	//ルール説明画面のアクティブ状態
	bool isActiveExplanationRule;

	//ステージ選択画面のボタン
	//ボタン
	std::vector<Button> stageSelectBtn;
	//ボタンインデックス
	int stageSelectButtonIndex;
	//ボタン設定
	ButtonConfig stageSelectBtnConfig;

	//タイトル画面の背景画像
	std::vector<SpriteActor> m_titleBG;
	//遊び方画面の背景画像
	std::vector<SpriteActor> m_explanationBG;
	//遊び方（操作説明）画面の画像
	std::vector<SpriteActor> m_explanationControllBG;
	//遊び方（ルール説明）画面の画像
	std::vector<SpriteActor> m_explanationRuleBG;
	//ステージ選択画面の画像
	std::unique_ptr<SpriteActor> m_stageSelectBG;

	//サウンド
	SoundActor m_sound;
};

typedef TitleScene::ScreenMode ScreenMode;