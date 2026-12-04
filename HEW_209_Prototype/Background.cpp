#include "Background.h"



Background::Background()
	: m_pTexture(nullptr)
	, m_pNumberBuf(nullptr)
	, m_pNumberTex(nullptr)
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
	Sprite::SetSize(DirectX::XMFLOAT2(2.0f, 2.0f)); // Size
	//  変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, 0.0f);
	// 変換行列をGPUに渡すための前処理 
	T = DirectX::XMMatrixTranspose(T); // 転置
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, T);
	Sprite::SetWorld(fMat);

	Sprite::SetTexture(m_pTexture);
	Sprite::Draw();
}

//void Background::SetSpeed(int speed)
//{
//}
