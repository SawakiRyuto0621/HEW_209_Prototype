#pragma once
#include <DirectXMath.h>
#include "Sprite.h"

class Model;

class WindAura
{
private:
	Texture* m_pTexture; // 数字のTexture
	DirectX::XMFLOAT2 m_pos; // 数字の2D座標
	//int m_nSpeed; // 速度記録
	bool m_bInWind;

public:
	WindAura();
	~WindAura();
	void Update();
	void Draw();
	//void SetSpeed(int speed); // 速度記録の設定
	void SetInWind(bool b);

private:
};

