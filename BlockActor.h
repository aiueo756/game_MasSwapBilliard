#pragma once

#include "Actor2d.h"

class BlockActor :public Actor2d
{
public:
	BlockActor(
		class Scene* scene,
		float width, float height,
		COLORREF fillColor,
		COLORREF penColor, 
		const Vector2d& pos = ZeroVec2d,
		const Vector2d& vel = ZeroVec2d
	);
	~BlockActor();

	void update(float deltaTime) override;
	void draw()override;

	Box getBox() const {
		return Box(m_pos - Vector2d(0.5f * m_width, 0.5f * m_height), m_width, m_height);
	}

private:
	//ブロックの幅と高さ
	float m_width;
	float m_height;

	//ブロックの塗りつぶし色と枠線色
	COLORREF m_fillColor;
	COLORREF m_penColor;
};