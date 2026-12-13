#include "Background.h"

// ********************  開発履歴  ********************
// 2026/12/4  *****  陳  *****  作成

Background::Background()
	: m_pTexture(nullptr)
	, m_pos{ 0.0f, 0.0f }
{
	m_pTexture = new Texture();
	if (FAILED(m_pTexture->Create("Assets/Model/sky.jpg")))
	{
		MessageBox(NULL, "Background.cpp, Texture Load, sky.jpg", "Error", MB_OK);
	}
}

Background::~Background()
{
	if (m_pTexture) { delete m_pTexture; m_pTexture = nullptr; }
}

void Background::Update()
{
}

void Background::Draw()
{
	Sprite::SetSize(DirectX::XMFLOAT2(1600.0f * 2, 900.0f * 2)); // Size
	Sprite::SetUVScale(DirectX::XMFLOAT2(2.0f, 1.0f));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.85f));
	//  変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
	// 変換行列をGPUに渡すための前処理 
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(S * T));
	Sprite::SetWorld(fMat);

	Sprite::SetTexture(m_pTexture);
	Sprite::Draw();

	Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, 1.0f));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
}

//void Background::SetSpeed(int speed)
//{
//}
