#pragma once

#include "GameUtil.h"
#include "Keyboard.h"

#include <Windows.h>
#include <vector>
#include <memory>

class Actor
{
public:
	Actor(class Scene* scene);
	virtual ~Actor() = default;

	virtual void update(float deltaTime) = 0;
	virtual void draw() = 0;
	void setDead() { m_dead = true; }
	bool isDead() const { return m_dead; }
	void setVisible(bool visible) { m_visible = visible; }
	bool isVisible()const { return m_visible; }

	void setMaxSpeed(float speed) { m_maxSpeed = speed; }
	float getMaxSpeed()const { return m_maxSpeed; }

protected:
	//シーン用のポインタ
	class Scene* m_scene;
	//アクティブ状態
	bool m_dead;
	//表示状態
	bool m_visible;

	//最大速度
	float m_maxSpeed;
};

//アクターをまとめて更新する関数
void updateActors(std::vector<Actor*>& actors, float deltaTime);
//アクターをまとめて描画する関数
void drawActors(std::vector<Actor*>& actors);
//アクターをまとめて削除する関数
void releaseActors(std::vector<Actor*>& actors);
//非アクティブ状態のアクターをまとめて削除する関数
void removeActors(std::vector<Actor*>& actors);
