#pragma once

#include "Actor2d.h"
#include "SoundActor.h"

class BallActor :public Actor2d
{
public:
	BallActor(
		class Scene* scene, 
		const std::wstring& filePath,
		float radius,
		COLORREF color,
		const Vector2d& pos = ZeroVec2d,
		const Vector2d& vel = ZeroVec2d, 
		bool centerFlag = false
	);
	~BallActor();

	void update(float deltaTime)override;
	void draw()override;

	Circle getCircle()const { return Circle(m_pos, m_radius); }
	float getMass()const { return m_mass; }
	float getRestitution()const { return m_restitution; }
	
	//球同士の衝突挙動を行う関数
	static 	bool impactBallToBall(BallActor* b1, BallActor* b2, bool isActiveSwap = false);

	//球を識別するための番号
	enum class BallNumber
	{
	 	 None			//手球（プレイヤー）
		,Number01		//的球（１番）
		,Number02		//的球（２番）
		,Number03		//的球（３番）
		,Number04		//的球（４番）
		,Number05		//的球（５番）
		,Number06		//的球（６番）
		,Number07		//的球（７番）
		,Number08		//的球（８番）
		,Number09		//的球（９番）
		,SpecialNext	//特殊的球（矢印マーク）
		,SperialBatu	//特殊的球（ばつマーク）
	};

	BallNumber getBallNumber()const { return m_number; }
	void setBallNumber(BallNumber ballNumber) { m_number = ballNumber; }

protected:
	//球と壁との衝突挙動を行う関数
	bool impactBlock(class BlockActor* block);

	//重さ
	float m_mass;
	
	//半径
	float m_radius;
	
	//反発係数（0.0f～1.0fの範囲で使う）
	float m_restitution;

	//球を識別するための番号
	BallNumber m_number;

	//画像パス
	std::wstring m_imgPath;
	
	//読み込んだ画像の中心座標（画像内座標）
	Vector2d m_offset;

	//単色の球を描画するときに使う色（主にデバッグ目的）
	COLORREF m_color;

	//サウンドアクターを参照するための変数
	//コンストラクタでの初期値で、ビリヤードシーンから受け取る
	SoundActor& m_sound;
};

typedef BallActor::BallNumber BallNumber;