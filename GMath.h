#pragma once

#include <cmath>

//2次元ベクトル
struct Vector2d
{
	float x;
	float y;

	Vector2d():x(0.0f),y(0.0f){}
	Vector2d(float ix,float iy):x(ix),y(iy){}
	Vector2d(const Vector2d& v):x(v.x),y(v.y){}

	Vector2d operator +(const Vector2d& a) const;
	Vector2d operator -(const Vector2d& a) const;
	Vector2d operator *(float a) const;
	Vector2d operator +=(const Vector2d& a) ;
	Vector2d operator -=(const Vector2d& a);
	Vector2d operator *=(float a); 

	bool operator==(const Vector2d& a) const;
	bool operator!=(const Vector2d& a) const;
};

//2次元ベクトル同士の掛け算
Vector2d operator *(float a,const Vector2d& b);

//2次元ベクトルから長さを出す関数
float length(const Vector2d& v);
//2次元ベクトルから長さの2乗を出す関数
float lengthSq(const Vector2d& v);

//ベクトルの正規化関数
Vector2d normalize(const Vector2d& v);

//角度（ラジアン）の2次元ベクトルを出す関数
Vector2d unitVecAngle(float theta);

//度数をラジアンに変換する関数
float deg2rad(float theta);
//ラジアンを度数に変換する関数
float rad2deg(float theta);

//2次元ベクトルの内積関数
float dot(const Vector2d& a, const Vector2d& b);
//2次元ベクトルの外積関数
float cross(const Vector2d& a, const Vector2d& b);

//すべての要素が0.0fの2次元ベクトル
extern const Vector2d ZeroVec2d;
//すべての要素が1.0fの2次元ベクトル
extern const Vector2d Ones2d;
//X軸が1.0f,Y軸が0.0fの2次元ベクトル
extern const Vector2d UnitVecX2d;
//X軸が0.0f,Y軸が1.0fの2次元ベクトル
extern const Vector2d UnitVecY2d;
//円周率
extern const float PI;
