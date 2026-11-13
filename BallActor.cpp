#include "BallActor.h"
#include "Game.h"
#include "BilliardScene.h"
#include "BlockActor.h"

BallActor::BallActor(
	Scene* scene, 
	const std::wstring& filePath, 
	float radius, 
	COLORREF color,
	const Vector2d& pos,
	const Vector2d& vel, 
	bool centerFlag
) 
	: Actor2d(scene, pos, vel)
	, m_number(BallNumber::None)
	, m_imgPath(filePath)
	, m_offset(ZeroVec2d)
	, m_mass(10.0f)
	, m_radius(radius)
	, m_restitution(1.0f)
	, m_color(color)
	, m_sound(((BilliardScene*)scene)->getSound()) 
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
}

BallActor::~BallActor()
{
	//画像を読み込んだとき、画像を解放する
	if(m_imgPath != L"") m_scene->getGame()->releaseImage(m_imgPath);
}

void BallActor::update(float deltaTime)
{
	if (isDead()) return;

	//摩擦力
	float friction = 150.0f;		
	//速度の長さ
	float speed = length(m_vel);									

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
			//進行方向の向きを保ったまま、全体の速さを引き算する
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
		
		//ポケットとの衝突判定
		std::vector<Actor*> pockets = bScene->getPockets();
		for (auto i = pockets.begin(); i < pockets.end(); ++i)
		{
			BallActor* pocket = (BallActor*)(*i);
			Circle  p = pocket->getCircle();

			if (detectCircleOverlapPercent(getCircle(), p) > 0.4f)
			{
				//ポケットに入る効果音
				m_sound.setSEVolume(0.3f);
				m_sound.playSE(L"src\\ボールがポケットに入る音.wav");

				//的球（ばつマーク）ならゲームオーバーにする
				if (m_number == BallNumber::SperialBatu) bScene->setState(GameState::Over);
				//特殊的球以外のとき
				else if (m_number != BallNumber::SpecialNext && m_number != BallNumber::SperialBatu)
				{
					//自身の識別用番号をゲームシーンに追加
					bScene->addPocketedBalls(m_number);
				}		

				//非アクティブ状態にする
				setDead();
			}
		}

		//ブロックとの衝突判定
		std::vector<Actor*> blocks = bScene->getBlocks();
		for (auto it = blocks.begin(); it != blocks.end(); ++it)
		{
			BlockActor* block = (BlockActor*)(*it);

			impactBlock(block);
		}
	}
}

void BallActor::draw()
{
	//m_scene->getGame()->drawCircle(getCircle(), m_color, 255, m_color, 0, 0, true);

	//画像パスが空欄のとき、画像を描画しない
	if (!m_imgPath.empty())
	{
		//画像(64px)の内側にある球体実寸(60px)を当たり判定直径(m_radius * 2)に合わせる係数		
		constexpr float BALL_SCALE = 64.0f / 60.0f;

		//描画する画像全体のサイズと、中心合わせのオフセット
		float drawSize = m_radius * 2.0f * BALL_SCALE;
		float halfSize = drawSize * 0.5f;

		//画像描画
		m_scene->getGame()->drawImage(
			m_imgPath,
			m_pos, 
			Vector2d(-halfSize, -halfSize),
			Vector2d(drawSize, drawSize)
		);
	}
}

//true : 正常に終了
//false : 途中で終了
bool BallActor::impactBallToBall(BallActor* b1, BallActor* b2,bool isActiveSwap)
{
	BilliardScene* bscene = (BilliardScene*)b1->m_scene;

	Circle c1 = b1->getCircle();
	Circle c2 = b2->getCircle();

	//球が衝突していなかったらfalseを返して終了
	if (!detectCircleCollision(c1, c2)) return false;

	//2つの球の距離を求める
	float dx = b2->m_pos.x - b1->m_pos.x;
	float dy = b2->m_pos.y - b1->m_pos.y;
	float dis = std::sqrt(dx * dx + dy * dy);

	//完全に中心が重なっている場合の0除算ガード
	if (dis < 0.0001f)
	{
		dx = 1.0f;
		dy = 0.0f;
		dis = 1.0f;
	}

	//各座標を正規化し、方向として扱いやすくする
	float nx = dx / dis;
	float ny = dy / dis;

	//物理的な完全位置補正（めり込み問題を解消するため）
	float overlap = c1.radius + c2.radius - dis;
	if (overlap > 0.0f)
	{
		float invM1 = 1.0f / b1->m_mass;
		float invM2 = 1.0f / b2->m_mass;
		float invSum = invM1 + invM2;

		//判定の境界線から確実に抜け出させるため +0.2px のクリアランスを確保
		float pushDistance = overlap + 0.2f;

		b1->m_pos.x -= nx * (pushDistance * invM1 / invSum);
		b1->m_pos.y -= ny * (pushDistance * invM1 / invSum);
		b2->m_pos.x += nx * (pushDistance * invM2 / invSum);
		b2->m_pos.y += ny * (pushDistance * invM2 / invSum);
	}
	 
	//静止癒着の解消：微小な分離速度の注入
	float vx_rel = b2->m_vel.x - b1->m_vel.x;
	float vy_rel = b2->m_vel.y - b1->m_vel.y;
	float vn = vx_rel * nx + vy_rel * ny;

	//すでに十分な速度で離れているなら終了
	if (vn > 5.0f) return false;

	//ボールが停止または微小速度のとき（vn が 0 付近）
	if (std::abs(vn) <= 5.0f)
	{
		//めり込み量に応じた押し出し速度（ピクセル/秒）を付与して物理的に引き離す
		float separationSpeed = (std::max)(overlap * 30.0f, 15.0f);

		b1->m_vel.x -= nx * separationSpeed;
		b1->m_vel.y -= ny * separationSpeed;
		b2->m_vel.x += nx * separationSpeed;
		b2->m_vel.y += ny * separationSpeed;

		return false; 
	}

	//勢いのある衝突（通常インパルス計算）
	float impulse = -(1.0f + b1->m_restitution) * vn / ((1.0f / b1->m_mass) + (1.0f / b2->m_mass));
	float impulseX = impulse * nx;
	float impulseY = impulse * ny;

	//重さがある球ほど動きづらく、ない球程動きやすい
	b1->m_vel.x -= impulseX / b1->m_mass;
	b1->m_vel.y -= impulseY / b1->m_mass;
	b2->m_vel.x += impulseX / b2->m_mass;
	b2->m_vel.y += impulseY / b2->m_mass;

	//スワップ処理
	if (isActiveSwap && bscene->getPlayer()->getBallState() == BallState::Swap)
	{
		//球同士の座標を入れ替え
		std::swap(b1->m_pos, b2->m_pos);
		//球同士の速度を入れ替え
		std::swap(b1->m_vel, b2->m_vel);

		//スワップ後に球同士がめり込まなように、反射方向に1pxだけ動かす
		b1->m_pos.x += nx * 1.0f;
		b1->m_pos.y += ny * 1.0f;
		b2->m_pos.x -= nx * 1.0f;
		b2->m_pos.y -= ny * 1.0f;
	}

	//処理が正常に終了したらtrueを返す
	return true; 
}

//true : 正常に終了
//false : 途中で終了
bool BallActor::impactBlock(BlockActor* block)
{
	//壁が非アクティブ状態ならfalseを返して終了
	if (block->isDead()) return false;
	
	Box rect = block->getBox();

	//ボールの中心から、ブロックの領域内で最も近い点を探す
	float closestX = (std::max)(rect.pos.x, (std::min)(m_pos.x, rect.pos.x + rect.width));
	float closestY = (std::max)(rect.pos.y, (std::min)(m_pos.y, rect.pos.y + rect.height));

	//ボールの中心から最近傍点へのベクトルと、その距離の2乗を求める
	Vector2d diff(m_pos.x - closestX, m_pos.y - closestY);
	float distSq = diff.x * diff.x + diff.y * diff.y;

	//距離が半径より小さければ衝突している
	if (distSq < m_radius * m_radius)
	{
		float dist = std::sqrt(distSq);
		Vector2d normal;

		if (dist > 0.0001f)
		{
			//通常の衝突：跳ね返る方向（法線）を計算
			//辺に当たれば真っ直ぐ、角に当たれば斜めになる
			normal = Vector2d(diff.x / dist, diff.y / dist);
		}
		else
		{
			//万が一ボールが完全に壁にめり込んだ場合のフェイルセーフ
			float distLeft = m_pos.x - rect.pos.x;
			float distRight = (rect.pos.x + rect.width) - m_pos.x;
			float distTop = m_pos.y - rect.pos.y;
			float distBottom = (rect.pos.y + rect.height) - m_pos.y;

			float minDist = (std::min)({ distLeft, distRight, distTop, distBottom });

			if (minDist == distLeft)       normal = Vector2d(-1.0f, 0.0f);
			else if (minDist == distRight) normal = Vector2d(1.0f, 0.0f);
			else if (minDist == distTop)   normal = Vector2d(0.0f, -1.0f);
			else                           normal = Vector2d(0.0f, 1.0f);
		}

		//位置の補正（壁へのめり込みをピッタリ表面まで押し出す）
		m_pos.x = closestX + normal.x * m_radius;
		m_pos.y = closestY + normal.y * m_radius;

		//速度の反射計算（内積を使って法線方向の力だけを反転させる）
		float vn = m_vel.x * normal.x + m_vel.y * normal.y;

		//壁に向かって動いている時だけ反射させる（壁の中でガタガタ震えるバグを防止）
		if (vn < 0.0f)
		{
			//反発係数
			float restitution = 0.8f;

			//球の重さに応じて反射の強さを変える（重い球ほど反射しにくい）
			restitution -= m_mass * 0.01f;
			//反発係数が0未満にならないように制限する
			restitution = (std::max)(0.0f, restitution);
			

			//反発係数に応じた速度を代入
			m_vel.x = m_vel.x - (1.0f + restitution) * vn * normal.x;
			m_vel.y = m_vel.y - (1.0f + restitution) * vn * normal.y;
		}
	}
	else
	{
		//壁と衝突していなかったらfalseを返す
		return false;
	}

	//正常に終了したらtrueを返す
	return true;
}