#include "Mouse.h"

Mouse::Mouse() 
	: m_hwnd(nullptr)
	, m_keyStates{ 0 }
	, m_keyOldStates{ 0 }
	, m_pos(ZeroVec2d)
	, screenWidth(0)
	, screenHeight(0)
{
	//MouseクラスではGameクラスのコンストラクタでm_hwndを
	//引数にinitialize()を呼んでもらう必要があるため、ここでは初期化しない
}

Mouse::~Mouse()
{
}

void Mouse::initialize(HWND hwnd)
{
	m_hwnd = hwnd;

	//ボタン入力状態のバッファを0に初期化
	memset(m_keyStates, 0, KeyNum * sizeof(SHORT));
	memset(m_keyOldStates, 0, KeyNum * sizeof(SHORT));
}

void Mouse::input()
{
	//前回のボタン入力状態を保存
	memcpy(m_keyOldStates, m_keyStates, KeyNum * sizeof(SHORT));

	if (GetForegroundWindow() != m_hwnd)
	{
		//ウィンドウがアクティブでない場合は、すべてのボタンを離された状態にする
		memset(m_keyStates, 0, KeyNum * sizeof(SHORT));
		return;
	}
	else
	{
		//クライアント領域でのマウス座標を取得
		POINT p;
		GetCursorPos(&p);
		ScreenToClient(m_hwnd, &p);
		m_pos = Vector2d((float)p.x, (float)p.y);
	}
	//すべてのマウスボタンの状態を毎フレーム調べる
	for (int i = 0; i < KeyNum; ++i)
	{
		m_keyStates[i] = GetAsyncKeyState(VK_Keys[i]);
	}
}

//true : 正常にインデックスを取得できた
//false : インデックスを取得できなかった
bool Mouse::keyIndex(BYTE key, int& index)const
{
	for (index = 0; index < KeyNum; ++index)
	{
		if (key == VK_Keys[index]) break;
	}
	//インデックスが範囲外ならfalseを返す
	if (index >= KeyNum) return false;

	return true;
}

//true : 指定したマウスボタンを押した瞬間
//false : 指定したマウスボタンが動作していない
bool Mouse::isPressed(BYTE key)const
{
	int index = 0;
	if (!keyIndex(key, index)) return false;

	//前回は押されていなくて、今回は押されている場合にtrueを返す
	if (m_keyOldStates[index] & 0x8000) return false;
	if (m_keyStates[index] & 0x8000) return true;
	return false;
}

//true : 指定したマウスボタンが離された瞬間
//false : 指定したマウスボタンが動作していない
bool Mouse::isReleased(BYTE key)const
{
	int index = 0;
	if (!keyIndex(key, index)) return false;

	//前回は押されていて、今回は押されていない場合にtrueを返す
	if (m_keyStates[index] & 0x8000) return false;
	if (m_keyOldStates[index] & 0x8000) return true;
	return false;
}

//true : 指定したマウスボタンが押されているとき
//false : 指定したマウスボタンが動作していない
bool Mouse::isDown(BYTE key)const
{
	int index = 0;
	if (!keyIndex(key, index)) return false;

	//現在押されている場合にtrueを返す
	if (m_keyStates[index] & 0x8000) return true;
	return false;
}

//true : 指定したマウスボタンが離されているとき
//false : 指定したマウスボタンが動作していない
bool Mouse::isUp(BYTE key)const
{
	int index = 0;
	if (!keyIndex(key, index)) return false;

	if (m_keyStates[index] & 0x8000) return false;
	//現在押されていない場合にtrueを返す
	return true;
}