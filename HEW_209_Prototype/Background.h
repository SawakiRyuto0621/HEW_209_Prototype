#pragma once
#include <DirectXMath.h>
#include "Sprite.h"

class Model;

class Background
{
private:
	Texture* m_pTexture; // 数字のTexture
	DirectX::XMFLOAT2 m_pos; // 数字の2D座標
	ID3D11Buffer* m_pNumberBuf;
	ID3D11ShaderResourceView* m_pNumberTex;
	//int m_nSpeed; // 速度記録

public:
	Background();
	~Background();
	void Update();
	void Draw();
	//void SetSpeed(int speed); // 速度記録の設定

private:
};

