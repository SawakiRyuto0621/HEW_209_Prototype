#include "WindAura.h"



WindAura::WindAura()
	: m_pTexture(nullptr)
	, m_pNumberBuf(nullptr)
	, m_pNumberTex(nullptr)
	, m_pos{ 0.0f, 0.0f }
{
	m_pTexture = new Texture();
	if (FAILED(m_pTexture->Create("Assets/Model/sky.jpg")))
	{
		MessageBox(NULL, "WindAura.cpp, Texture Load, sky.jpg", "Error", MB_OK);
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

//void WindAura::SetSpeed(int speed)
//{
//}
