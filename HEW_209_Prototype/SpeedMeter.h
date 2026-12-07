#pragma once
#include <DirectXMath.h>
#include "Sprite.h"

class Model;

class SpeedMeter
{
private:
	Texture* m_pTexture; // 数字のTexture
	Texture* m_pTextureWord; // 文字(km/h)のTexture
	DirectX::XMFLOAT2 m_pos; // 数字の2D座標
	ID3D11Buffer* m_pNumberBuf;
	ID3D11ShaderResourceView* m_pNumberTex;
	int m_nSpeed; // 速度記録
	DirectX::XMFLOAT2 m_posWord; // 文字(km/h)の座標
	int m_nAnimeCnt;
	bool m_bSpeedAdded;

public:
	SpeedMeter();
	~SpeedMeter();
	void Update();
	void Draw();
	void SetSpeed(int speed); // 速度記録の設定

private:
	void UpdateSpeedTexcoord(); // 速度の数字のTexcoord
};

