#include "FadeOld.h"
#include "Defines.h"

// ********************  開発履歴  ********************
// 2026/12/7  *****  陳  *****  作成

constexpr float FadePosX = 1600.0f; // 画像の初期 X座標
constexpr float FadeEndPosX = -2000.0f; // 終了時 X座標

FadeOld::FadeOld()
	: m_pTexture(nullptr)
	, m_pos{ FadePosX, 0.0f }
	, m_animeFrame(0) //  現在の経過時間
	, m_maxFrame(0) //  最大アニメーション時間
	, m_isFadeOut(false)  //  フェードアウトフラグ
	, m_nFadeTime(0)
{
	m_pTexture = new Texture();
	if (FAILED(m_pTexture->Create("Assets/Model/Fade.tga")))
	{
		MessageBox(NULL, "FadeOld.cpp, Texture Load, Fade.tga", "Error", MB_OK);
	}
}

FadeOld::~FadeOld()
{
	if (m_pTexture) { delete m_pTexture; m_pTexture = nullptr; }
}

void FadeOld::Update()
{
	//if (!IsFinish())
	m_animeFrame++;
}
void FadeOld::Draw()
{
	// フェードが終了したら表示しない
	//if (IsFinish()) return;
	//  透明度の計算
	float alpha = 0.0f;
	if (m_isFadeOut)
	{
		alpha = (float)m_animeFrame / m_maxFrame; // Fade Outで透明度を0→1(画像表示)
		if (m_pos.x != FadePosX) m_pos.x = FadePosX;
	}
	else
	{
		if(alpha != 1.0f) alpha = 1.0f;
		// 座標を1600 → -2000
		m_pos.x = FadePosX - (FadePosX + abs(FadeEndPosX)) * m_animeFrame / m_maxFrame; // Fade Inで移動

		if (m_animeFrame == m_maxFrame) alpha = 0.0f; // 仮Fade finish
	}
	//alpha = 1.0f;
	Sprite::SetSize(DirectX::XMFLOAT2(1600.0f * 2, 900.0f * 2)); // Size
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, alpha });
	Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, 2.0f));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
	//  変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
	// 変換行列をGPUに渡すための前処理 
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(T * S));
	Sprite::SetWorld(fMat);

	Sprite::SetTexture(m_pTexture);
	Sprite::Draw();

	Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, 1.0f));
	Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
}

void FadeOld::Start(float time, bool isOut)
{
	m_animeFrame = 0; // 経過時間のリセット
	m_maxFrame = FPS * time; //  秒数からフレームに変換
	m_isFadeOut = isOut;
	m_nFadeTime = time;
}

bool FadeOld::IsFinish()
{
	return m_animeFrame >= m_maxFrame;
}

bool FadeOld::IsFadeOut()
{
	return m_isFadeOut;
}

int FadeOld::GetFadeTime()
{
	return m_nFadeTime;
}

