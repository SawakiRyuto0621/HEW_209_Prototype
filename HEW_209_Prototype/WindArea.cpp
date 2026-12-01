#include "WindArea.h"
#include "geometory.h"
#include "Defines.h"

// ********************  開発履歴  ********************
// 2026/11/14  *****  陳  *****  クラス作成
// 2026/11/18  *****  陳  *****  同じ速度で動く boxを作成

constexpr float g_fAreaLength = METER(20.0f); // X座標の長さ

WindArea::WindArea(float posZ, float width)
	: m_pos{ 0.0f, 0.0f, posZ }
	, m_scale{ g_fAreaLength, 0.1f, width }
	//, m_fSpeed{ 0.0f, 0.0f, 0.0f }
	//, m_fAccelerateWithPlayer(1.0f)
	, m_bWindReborn(false) // Reborn状態
{
}

WindArea::~WindArea()
{
}

void WindArea::Update()
{
	if (m_bWindReborn) return; // Rebornなら更新しない

	//if (m_pos[0] > -g_fAreaLength / 3 && m_pos[0] < g_fAreaLength / 3)
	//{
	//	if(m_pos[0] + m_fSpeed[0] > -g_fAreaLength / 3 &&
	//		m_pos[0] + m_fSpeed[0] < g_fAreaLength / 3)
	//	m_pos[0] += m_fSpeed[0];
	//}

	//m_pos[1] += m_fSpeed[1]; m_pos[2] -= m_fSpeed[2];
}

void WindArea::Draw()
{
	if (m_bWindReborn) return; // Rebornなら描画しない

	//変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);

	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);

	DirectX::XMMATRIX mat = S * T;

	//変換行列をGPUに渡すための前処理
	mat = DirectX::XMMatrixTranspose(mat); // 行列を転置する
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, mat);

	//描画処理
	Geometory::SetWorld(fMat);
	Geometory::DrawBox();
}

void WindArea::SetPos(float x, float y, float z)
{
}

float WindArea::GetPosX() // X座標取得
{
	return m_pos[0];
}

float WindArea::GetPosZ() // Z座標取得
{
	return m_pos[2];
}

void WindArea::SetScale(float x, float y, float z)
{
}

void WindArea::SetWindReborn(bool b) // Reborn状態の設定
{
	m_bWindReborn = b;
}
