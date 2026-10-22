#pragma once

#include "Actor2d.h"
#include "Game.h"

class SpriteActor :public Actor2d
{
public:
	SpriteActor(
		class Scene* scene,
		const std::wstring& filePath,
		const Vector2d& pos = ZeroVec2d,
		const Vector2d& vel = ZeroVec2d,
		const Vector2d& size = ZeroVec2d,
		float angleDeg = 0.0f,
		bool centerFlag = false ,
		InterpolationMode interpolationMode = InterpolationMode::NearestNeighbor
	);
	virtual ~SpriteActor();

	virtual void update(float deltaTime)override;
	virtual void draw()override;

	void setPos(Vector2d pos) { m_pos = pos; }
	void setAngle(float angle) { m_angleDeg = angle; }
	void setPivot(Vector2d pivot) { m_pivot = pivot; }

protected:
	//画像パス
	std::wstring m_imgPath;

	//画像のサイズ（px）
	Vector2d m_size;

	//角度（度数）
	float m_angleDeg;
	
	//回転軸
	Vector2d m_pivot;

	//オフセット（画像の中心を座標に合わせるときに使う）
	Vector2d m_offset;
	
	//描画の補間モード
	InterpolationMode m_interpolationMode;
};