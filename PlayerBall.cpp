#include "PlayerBall.h"
#include "Game.h"
#include "PaddleActor.h"
#include "BilliardScene.h"
#include "BlockActor.h"

PlayerBall::PlayerBall(
	Scene* scene, 
	const std::wstring& filePath, 
	float radius,
	COLORREF color,
	const Vector2d& pos, 
	const Vector2d& vel,
	bool centerFlag
) 
	: BallActor(scene, filePath, radius, color, pos, vel, centerFlag)
	, m_hitPowerPercent(0.0f)
	, m_hitAngleDegVel(0.0f)
	, m_hitAngleDeg(-90.0f)
	, m_ballState(BallState::Normal)
	, m_initialBallState(m_ballState)
{
	//画像が指定されたとき
	if (!m_imgPath.empty())
	{
		//画像が読み込めたか確認
		int w, h;
		m_enabled = m_scene->getGame()->loadImage(m_imgPath, w, h);

		//座標の位置に画像の中心を持ってくるとき
		if (centerFlag)
		{
			m_offset = Vector2d(-0.5f * w, -0.5f * h);
		}
	}

	//ステータス適応
	adaptBallState();
}

PlayerBall::~PlayerBall()
{
	if(m_imgPath != L"") m_scene->getGame()->releaseImage(m_imgPath);
}

void PlayerBall::update(float deltaTime)
{
	if (isDead()) return;

	//摩擦力
	float friction = 150.0f;			
	//速度の長さ
	float speed = sqrtf(m_vel.x * m_vel.x + m_vel.y * m_vel.y);		

	if (speed > 0.0f)
	{
		//１フレームにかかる摩擦力
		float speedReduction = friction * deltaTime;				

		if (speed <= speedReduction)
		{
			m_vel.x = 0.0f;
			m_vel.y = 0.0f;
		}
		else
		{
			//進行方向の向き（単位ベクトル）を保ったまま、全体の速さを引き算する
			m_vel.x -= (m_vel.x / speed) * speedReduction;
			m_vel.y -= (m_vel.y / speed) * speedReduction;
		}
	}

	//座標更新
	m_pos += m_vel * deltaTime;

	//ゲーム画面の大きさ取得
	Game* game = m_scene->getGame();
	int width = game->getWidth();
	int height = game->getHeight();

	//画面端との当たり判定
	//左側
	if (m_pos.x - m_radius < 0.0f)
	{
		m_pos.x = m_radius;
		m_vel.x *= -0.5f;
	}
	//右側
	if (m_pos.x + m_radius > width)
	{
		m_pos.x = width - m_radius;
		m_vel.x *= -0.5f;
	}
	//上側
	if (m_pos.y - m_radius < 0.0f)
	{
		m_pos.y = m_radius;
		m_vel.y *= -0.5f;
	}
	//下側
	if (m_pos.y + m_radius > height)
	{
		m_pos.y = height - m_radius;
		m_vel.y *= -0.5f;
	}

	//ポケット、ブロックとの衝突処理
	{
		BilliardScene* bScene = (BilliardScene*)m_scene;

		//ポケットとの衝突
		std::vector<Actor*> pockets = bScene->getPockets();
		for (auto i = pockets.begin(); i < pockets.end(); ++i)
		{
			BallActor* pocket = (BallActor*)(*i);
			Circle  p = pocket->getCircle();

			if (detectCircleOverlapPercent(getCircle(), p) > 0.4f)
			{
				m_sound.setSEVolume(0.3f);
				m_sound.playSE(L"src\\ボールがポケットに入る音.wav");

				setDead();
			}
		}

		//ブロックとの衝突判定
		std::vector<Actor*> blocks = bScene->getBlocks();
		for (auto it = blocks.begin(); it != blocks.end(); ++it)
		{
			BlockActor* block = (BlockActor*)(*it);

			if (impactBlock(block))
			{
				changeBallState();
			}
		}

		
	}
}

void PlayerBall::draw()
{
	//m_scene->getGame()->drawCircle(getCircle(), m_color, 255, m_color, 0, 0, true);

	//画像パスが空欄のとき、画像を描画しない
	if (!m_imgPath.empty())
	{
		// 画像(64px)の内側にある球体実寸(60px)を当たり判定直径(m_radius * 2)に合わせる係数		
		constexpr float BALL_SCALE = 64.0f / 60.0f;

		// 描画する画像全体のサイズと、中心合わせのオフセット
		float drawSize = m_radius * 2.0f * BALL_SCALE;
		float halfSize = drawSize * 0.5f;

		m_scene->getGame()->drawImage(
			m_imgPath,
			m_pos, 
			Vector2d(-halfSize, -halfSize),
			Vector2d(drawSize, drawSize)
		);
	}
}

void PlayerBall::changeBallState()
{
	switch (m_ballState)
	{
	case BallState::Normal:
		m_ballState = BallState::Swap;
		break;

	case BallState::Swap:
		m_ballState = BallState::Heavy;
		break;

	case BallState::Heavy:
		m_ballState = BallState::Light;
		break;

	case BallState::Light:
		m_ballState = BallState::Normal;
		break;

	default:
		break;
	}

	//ステータス変化の効果音
	m_sound.setSEVolume(0.3f);
	m_sound.playSE(L"src\\ナイフを投げる.wav");

	//ステータス適応
	adaptBallState();
}

void PlayerBall::adaptBallState()
{
	switch (m_ballState)
	{
	case BallState::Normal:
		m_mass = 10.0f;
		break;

	case BallState::Swap:
		m_mass = 10.0f;
		break;

	case BallState::Heavy:
		m_mass = 40.0f;
		break;

	case BallState::Light:
		m_mass = 1.0f;
		break;

	default:
		break;
	}
}
