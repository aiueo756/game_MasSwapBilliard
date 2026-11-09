#include "Keyboard.h"

Keyboard::Keyboard()
	: m_hwnd(nullptr)
	, m_keyStates{ 0 }
	, m_keyOldStates{ 0 }
{
	//KeyboardクラスではGameクラスのコンストラクタでm_hwndを
	//引数にinitialize()を呼んでもらう必要があるため、ここでは初期化しない
}

Keyboard::~Keyboard()
{
}

void Keyboard::initialize(HWND hwnd)
{
	m_hwnd = hwnd;

	//キー入力状態のバッファを0に初期化
	memset(m_keyStates, 0, KeyNum * sizeof(BYTE));
	memset(m_keyOldStates, 0, KeyNum * sizeof(BYTE));
}

void Keyboard::input()
{
	//前回のキー入力状態を保存
	memcpy(m_keyOldStates, m_keyStates, KeyNum * sizeof(BYTE));
	
	if (GetForegroundWindow() != m_hwnd)
	{
		//ウィンドウがアクティブでない場合は、すべてのキーを離された状態にする
		memset(m_keyStates, 0, KeyNum * sizeof(BYTE));
		return;
	}

	//すべてのキーの状態を毎フレーム調べる
	for (int i = 0; i < KeyNum; ++i)
	{
		//GetAsyncKeyStateは、キーが押されていると最上位ビット(0x8000)が立つ
		if (GetAsyncKeyState(i) & 0x8000)
		{
			//押されている状態として0x80をセット
			m_keyStates[i] = 0x80; 
		}
		else
		{
			//離されている状態
			m_keyStates[i] = 0x00; 
		}
	}
}

//true : 指定したキーを押した瞬間
//false : 指定したキーが動作していない
bool Keyboard::isPressed(BYTE key)const
{
	//前回は押されていなくて、今回は押されている場合にtrueを返す
	if (m_keyOldStates[key] & 0x80) return false;
	if (m_keyStates[key] & 0x80) return true;
	return false;
}

//true : 指定したキーが離された瞬間
//false : 指定したキーが動作していない
bool Keyboard::isReleased(BYTE key)const
{
	//前回は押されていて、今回は押されていない場合にtrueを返す
	if (m_keyStates[key] & 0x80) return false;
	if (m_keyOldStates[key] & 0x80) return true;
	return false;
}

//true : 指定したキーが押されているとき
//false : 指定したキーが動作していない
bool Keyboard::isDown(BYTE key)const
{
	//指定したキーが押されている場合にtrueを返す
	if (m_keyStates[key] & 0x80) return true;
	return false;
}

//true : 指定したキーが押されていないとき
//false : 指定したキーが動作していない
bool Keyboard::isUp(BYTE key)const
{
	if (m_keyStates[key] & 0x80) return false;
	//指定したキーが押されていない場合にtrueを返す
	return true;
}