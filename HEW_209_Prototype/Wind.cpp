#include "Wind.h"
#include "WindWave.h"
#include "WindArea.h"
#include "defines.h"

// ********************  開発履歴  ********************
// 2026/11/14  *****  陳  *****  クラス作成
// 2026/11/15  *****  陳  *****  風（パーティクル）が指定の向きに曲線移動
// 2026/11/16  *****  陳  *****  強度指定、ランダムパターンで風の生成、再生成
// 2026/11/17  *****  陳  *****  風の X座標移動速度が stageの移動速度に比例する

constexpr float g_fWindWidth = METER(3.0f);  // 風の幅

Wind::Wind(bool directionRight, int strength, float posZ)
	: m_pWindWave(nullptr)
	, m_pos{ 0.0f, 0.0f, posZ } // 初期 Z座標を設定
	, m_scale{ 1.0f, 1.0f, 1.0f }
	, m_fWindWidth(g_fWindWidth) // Z座標の幅
	, m_nStrength(strength)
	, m_bDirectionRight(directionRight) // 右向きか
	, m_bReborn(false) // Reborn状態
{
	m_pWindWave = new WindWave(m_pos[2], directionRight, m_fWindWidth, strength); // Z座標、向き、Z座標幅、強度
	m_pWindArea = new WindArea(m_pos[2], directionRight, m_fWindWidth, strength); // Z座標、向き、Z座標幅、強度
}

Wind::~Wind()
{
	if (m_pWindArea) {
		delete m_pWindArea;
		m_pWindArea = nullptr;
	}
	if (m_pWindWave) {
		delete m_pWindWave;
		m_pWindWave = nullptr;
	}
}

void Wind::Update()
{
	//if (m_bReborn) // Reborn状態なら消す
	//{
	//	if (m_pWindArea) {
	//		delete m_pWindArea;
	//		m_pWindArea = nullptr;
	//	}
	//	if (m_pWindWave) {
	//		delete m_pWindWave;
	//		m_pWindWave = nullptr;
	//	}
	//	return; // 処理を終わる
	//}

	m_pWindWave->Update();
	m_pWindArea->Update();
	m_pos[2] = m_pWindArea->GetPosZ();
}

void Wind::Draw()
{
	if (m_bReborn) return; // Rebornなら描画しない

	m_pWindWave->Draw();
	m_pWindArea->Draw();
}

void Wind::SetPos(float x, float y, float z)
{
	m_pos[0] = x;
	m_pos[1] = y;
	m_pos[2] = z;
}

float Wind::GetPosX() // X座標の取得
{
	return m_pWindArea->GetPosX();
}

float Wind::GetPosZ() // Z座標の取得
{
	return m_pos[2];
}

float Wind::GetWidth() // Z座標の幅取得
{
	return g_fWindWidth;
}

void Wind::SetScale(float x, float y, float z)
{
	m_scale[0] = x;
	m_scale[1] = y;
	m_scale[2] = z;
}

bool Wind::GetWindDirectIonRight() // 右向きか取得
{
	return m_bDirectionRight;
}

bool Wind::bIsReborn() // Reborn状態の取得
{
	return m_pWindWave->bIsReborn();
}

void Wind::SetWindReborn(bool b) // Reborn状態を設定
{
	m_bReborn = b;
	m_pWindWave->SetWindReborn(b);
	m_pWindArea->SetWindReborn(b);
}

void Wind::SetDirectionRight(bool b)
{
	m_bDirectionRight = b;
	m_pWindWave->SetDirectionRight(b);
	m_pWindArea->SetDirectionRight(b);
}

void Wind::SetStrength(int strength)
{
	m_nStrength = strength;
	m_pWindWave->SetStrength(strength);
	m_pWindArea->SetStrength(strength);
}

void Wind::SetPosZ(float posZ)
{
	m_pos[2] = posZ;
	m_pWindWave->SetPosZ(posZ);
	m_pWindArea->SetPosZ(posZ);
}
