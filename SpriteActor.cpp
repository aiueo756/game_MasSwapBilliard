#include "SpriteActor.h"
#include "Scene.h"

SpriteActor::SpriteActor(
	Scene* scene, 
	const std::wstring& filePath,
	const Vector2d& pos,
	const Vector2d& vel, 
	const Vector2d& size,
	float angleDeg,
	bool centerFlag,
	InterpolationMode interpolationMode
) 
	: Actor2d(scene,pos,vel)
	, m_imgPath(filePath)
	, m_size(size)
	, m_angleDeg(angleDeg)
	, m_pivot(ZeroVec2d)
	, m_offset(ZeroVec2d)
	,m_interpolationMode(interpolationMode)
{
	int w, h;
	m_enabled = m_scene->getGame()->loadImage(m_imgPath, w, h);
	if (!m_enabled) return
;
	if (centerFlag && size == ZeroVec2d)
	{
		m_offset = Vector2d(-0.5f * w, -0.5f * h);
	}
	else if (centerFlag && size != ZeroVec2d)
	{
		m_offset = Vector2d(-0.5f * size.x, -0.5f * size.y);
	}
}

SpriteActor::~SpriteActor()
{
	m_scene->getGame()->releaseImage(m_imgPath);
}

void SpriteActor::update(float deltaTime)
{
	m_pos += m_vel * deltaTime;
}

void SpriteActor::draw()
{
	m_scene->getGame()->drawImage(
		m_imgPath,
		m_pos, 
		m_offset,
		m_size,
		m_interpolationMode
	);
}