#pragma once

#include <Windows.h>
#include "GameUtil.h"

class Mouse
{
public:
	Mouse();
	~Mouse();

	//マウスの状態を初期化する関数
	void initialize(HWND hwnd);
	//マウスの状態を更新する関数
	void input();

	//マウスが押されたか判定する関数
	bool isPressed(BYTE key)const;
	//マウスが離されたか判定する関数
	bool isReleased(BYTE key)const;
	//マウスが押されているか判定する関数
	bool isDown(BYTE key)const;
	//マウスが離されているか判定する関数
	bool isUp(BYTE key)const;

	Vector2d getPos()const { return m_pos; }

private:
	//マウスのボタン数
	static constexpr int KeyNum = 3;
	//マウスのボタンに対応する仮想キーコード
	static constexpr BYTE VK_Keys[KeyNum] = { VK_LBUTTON,VK_RBUTTON,VK_MBUTTON };
	
	//ウィンドウハンドル
	HWND m_hwnd;

	//座標
	Vector2d m_pos;

	//マウスのボタンの状態を保持する配列
	SHORT m_keyStates[KeyNum];
	//前回のマウスのボタンの状態を保持する配列
	SHORT m_keyOldStates[KeyNum];
	
	//マウスのボタンインデックスを取得する関数
	bool keyIndex(BYTE key, int& index)const;

	//クライアント領域のサイズ
	int screenWidth;
	int screenHeight;
};