#pragma once
#include <DirectXMath.h>
#include "Sprite.h"

class Model;

class Timer
{
private:
	Texture* m_pTexture; // ”š‚ÌTexture
	//Texture* m_pTextureWord; // •¶š()‚ÌTexture
	DirectX::XMFLOAT2 m_pos; // ”š‚Ì2DÀ•W
	ID3D11Buffer* m_pNumberBuf;
	ID3D11ShaderResourceView* m_pNumberTex;
	float m_fTime; // Time Count
	int m_nAnimeCnt;
	//DirectX::XMFLOAT2 m_posWord; // •¶š()‚ÌÀ•W

public:
	Timer();
	~Timer();
	void Update();
	void Draw();
	void SetTimer(float time); // Time Count‚Ìİ’è
	float GetTimer(); // Time Count‚Ìæ“¾

private:
	void UpdateTimeTexcoord(); // Time‚Ì”š‚ÌTexcoord
};

