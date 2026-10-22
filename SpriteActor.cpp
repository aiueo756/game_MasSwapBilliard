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
	//画像が読み込めなかった場合は、画像の中心に座標を合わせる処理を行わない
	if (!m_enabled) return
;
	//画像の中心に座標を合わせる処理（自動で画像をサイズを取得し、調整する場合）
	if (centerFlag && size == ZeroVec2d)
	{
		m_offset = Vector2d(-0.5f * w, -0.5f * h);
	}
	//画像の中心に座標を合わせる処理（自分でサイズを指定して、調節する場合）
	else if (centerFlag && size != ZeroVec2d)
	{
		m_offset = Vector2d(-0.5f * size.x, -0.5f * size.y);
	}
}

SpriteActor::~SpriteActor()
{
	//読み込んだ画像データを解放する
	m_scene->getGame()->releaseImage(m_imgPath);
}

void SpriteActor::update(float deltaTime)
{
	//座標の更新
	m_pos += m_vel * deltaTime;
}

void SpriteActor::draw()
{
	//画像の描画
	m_scene->getGame()->drawImage(
		m_imgPath,
		m_pos, 
		m_offset,
		m_size,
		m_interpolationMode
	);
}