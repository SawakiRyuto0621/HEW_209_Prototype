#include "WindAura.h"

// ********************  開発履歴  ********************
// 2026/12/6  *****  陳  *****  作成
// 2026/12/8  *****  林  *****  ScreenBlurテストのためDrawコメントアウト

WindAura::WindAura()
	: m_pTexture(nullptr)
	, m_pos{ 0.0f, 0.0f }
	, m_bInWind(false)
{
	m_pTexture = new Texture();
	if (FAILED(m_pTexture->Create("Assets/Model/inWind.png")))
	{
		MessageBox(NULL, "WindAura.cpp, Texture Load, inWind.png", "Error", MB_OK);
	}
}

WindAura::~WindAura()
{
	if (m_pTexture) { delete m_pTexture; m_pTexture = nullptr; }
}

void WindAura::Update()
{
}

void WindAura::Draw()
{
	if (!m_bInWind) return;

	//ScreenBlurテストのため一旦コメントアウト
	/* 
	Sprite::SetSize(DirectX::XMFLOAT2(1600.0f * 2, 900.0f * 2)); // Size
	Sprite::SetUVScale(DirectX::XMFLOAT2(2.0f, 2.0f));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
	//  変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
	// 変換行列をGPUに渡すための前処理 
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(S * T));
	Sprite::SetWorld(fMat);

	Sprite::SetTexture(m_pTexture);
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 0.3f });
	Sprite::Draw();

	Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, 1.0f));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));	
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	*/
}

void WindAura::SetInWind(bool b)
{
	m_bInWind = b;
}

//void WindAura::SetSpeed(int speed)
//{
//}
