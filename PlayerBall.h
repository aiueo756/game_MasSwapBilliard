#pragma once

#include "BallActor.h"

class PlayerBall : public BallActor
{
public:
	PlayerBall(
		class Scene* scene,
		const std::wstring& filePath, 
		float radius,
		COLORREF color,
		const Vector2d& pos = ZeroVec2d,
		const Vector2d& vel = ZeroVec2d,
		bool centerFlag = false
	);
	~PlayerBall();

	void update(float deltaTime)override;
	void draw()override;

	//ボールステータス
	enum class BallState
	{
		Normal
		, Swap
		, Heavy
		, Light
	};
	BallState getBallState()const { return m_ballState; }
	void setBallState(BallState ballState) 
	{ 
		m_ballState = ballState; 
		m_initialBallState = ballState;

		adaptBallState();
	}

	//ボールステータスを変更する関数
	void changeBallState();

	//球を撞く強さ（パーセント）
	float m_hitPowerPercent;
	//球を撞く角速度
	float m_hitAngleDegVel;
	//球を撞く角度（度数）
	float m_hitAngleDeg;

private:
	//ボールステータス適応する関数
	void adaptBallState();

	//今のボールステータス
	BallState m_ballState;
	//最初のボールステータス（ステージをリスタートする際に使う）
	BallState m_initialBallState;
};

typedef PlayerBall::BallState BallState;