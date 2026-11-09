#pragma once

#include <Windows.h>

class Keyboard
{
public:
	Keyboard();
	~Keyboard();

	//キーボードの状態を初期化する関数
	void initialize(HWND hwnd);
	//キーボードの状態を更新する関数
	void input();

	//キーボードが押されたか判定する関数
	bool isPressed(BYTE key) const;
	//キーボードが離されたか判定する関数
	bool isReleased(BYTE key) const;
	//キーボードが押されているか判定する関数
	bool isDown(BYTE key) const;
	//キーボードが離されているか判定する関数
	bool isUp(BYTE key) const;

private:
	//ウィンドウハンドル
	HWND m_hwnd;	

	//キーボードのキー数
	static const int KeyNum = 256;
	
	//キーの状態を保持する配列
	BYTE m_keyStates[KeyNum];
	//前回のキーの状態を保持する配列
	BYTE m_keyOldStates[KeyNum];
};
