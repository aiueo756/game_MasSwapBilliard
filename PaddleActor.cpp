#include "PaddleActor.h"
#include "Scene.h"
#include "Game.h"
#include "BilliardScene.h"

PaddleActor::PaddleActor(
	Scene* scene, 
	float width, float height,
	COLORREF fillColor, 
	COLORREF penColor,
	const Vector2d& pos, 
	const Vector2d& vel
) 
	: Actor2d(scene, pos, vel)
	, m_width(width)
	, m_height(height)
	, m_fillColor(fillColor)
	, m_penColor(penColor)
{
	m_maxSpeed = 256.0f;
}

PaddleActor::~PaddleActor()
{

}

void PaddleActor::update(float deltaTime)
{
	{
		BilliardScene* scene = (BilliardScene*)m_scene;
		GameState state = scene->getState();
		if (state == GameState::Clear || state == GameState::Over) return;
	}
	Game* game = m_scene->getGame();
	int width = game->getWidth();
	const Keyboard& keyboard = game->getKeyboard();

	int vx = 0;
	int vy = 0;
	if (keyboard.isDown(VK_RIGHT)) vx += 1;
	if (keyboard.isDown(VK_LEFT))  vx -= 1;
	if (keyboard.isDown(VK_DOWN))  vy += 1;
	if (keyboard.isDown(VK_UP))    vy -= 1;

	m_vel.x = UnitVecX2d.x * (m_maxSpeed * vx);
	m_vel.y = UnitVecY2d.y * (m_maxSpeed * vy);

	m_pos.x += m_vel.x * deltaTime;
	m_pos.y += m_vel.y * deltaTime;

	float halfWidth = m_width * 0.5f;
	if (m_pos.x - halfWidth < 0.0f) m_pos.x = halfWidth;
	if (m_pos.x + halfWidth > width) m_pos.x = width - halfWidth;

}

void PaddleActor::draw()
{
	{
		BilliardScene* scene = (BilliardScene*)m_scene;
		GameState state = scene->getState();
		if (state == GameState::Clear || state == GameState::Over) return;
	}
	Vector2d p = m_pos - Vector2d(0.5f * m_width, 0.5f * m_height);
	m_scene->getGame()->drawRect(
		Box(p, m_width, m_height),
		m_fillColor, 255,
		m_penColor, 255, 
		3, true
	);
}