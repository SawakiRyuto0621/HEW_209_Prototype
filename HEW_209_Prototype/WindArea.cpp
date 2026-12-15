#include "WindArea.h"
#include "geometory.h"
#include "Defines.h"
#include "Sprite.h"
#include <vector>
// ********************  開発履歴  ********************
// 2026/11/14  *****  陳  *****  クラス作成
// 2026/11/18  *****  陳  *****  同じ速度で動く boxを作成


constexpr float g_fAreaLength = METER(100.0f); // X座標の長さ
DirectX::XMFLOAT2 g_WindEffectScale = { 1.0f, 1.0f };
constexpr int g_AnimScoreSplitX = 8; // 画像の分割数(横)
constexpr int g_AnimScoreSplitY = 8; // 画像の分割数(縦)
static float g_offsetPosX = g_fAreaLength / 6;

struct TWIND {
	DirectX::XMFLOAT2 m_posTexCoord;
	bool m_use;
	float m_currentAnimNo;
};
static float g_currentAnimNo;

WindArea::WindArea(float posZ, bool directionRight, float width, int strength)
	: m_pos{ 0.0f, 0.0f, posZ }
	, m_scale{ g_fAreaLength, 1.0f, width }
	//, m_fSpeed{ 0.0f, 0.0f, 0.0f }
	//, m_fAccelerateWithPlayer(1.0f)
	, m_nStrength(strength) // 強度
	, m_bWindReborn(false) // Reborn状態
	, m_bDirectionRight(directionRight) // 右に向くか
	, m_pWindTex(nullptr) //風の２Dエフェクト
	, m_WindEffectPos{0.0f, 5.0f, posZ} // 風の２Dエフェクトの位置
{
	m_pWindTex = new Texture();
	if (FAILED(m_pWindTex->Create("Assets/Texture/SideWindEffect2A.png")))
	{
		MessageBox(NULL, "Wind Areaテクスチャの読み込みに失敗しました。", "エラー", MB_OK);
	}
	g_WindEffectScale = { g_fAreaLength, 2.0f };

	if (m_bDirectionRight) { m_pos[0] = -g_offsetPosX; m_WindEffectPos.x = -g_offsetPosX; }
	else { m_pos[0] = g_offsetPosX; m_WindEffectPos.x = g_offsetPosX; }

}

WindArea::~WindArea()
{
	if (m_pWindTex) { delete m_pWindTex; m_pWindTex = nullptr; }
}

void WindArea::Update()
{
	if (m_bWindReborn) return; // Rebornなら更新しない

	if (g_currentAnimNo >= g_AnimScoreSplitX * g_AnimScoreSplitY) g_currentAnimNo = 0.0f;
	else 
		switch (m_nStrength)
		{
		case 0: // 普通
			g_currentAnimNo += 0.5f;
			break;
		case 1: // 強
			g_currentAnimNo += 1.0f;
			break;
		case 2: // 弱
			g_currentAnimNo += 0.25f;
			break;
		}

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

	DirectX::XMMATRIX windEffectS =
		DirectX::XMMatrixScaling(1.0f ,8.0f , 0.0f);

	DirectX::XMMATRIX windEffectT =
		DirectX::XMMatrixTranslation(
			m_WindEffectPos.x,
			m_WindEffectPos.y,
			m_WindEffectPos.z);

	DirectX::XMMATRIX windEffectMat =
		windEffectS * windEffectT;

	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(
		&fMat,
		DirectX::XMMatrixTranspose(windEffectMat));

	// 風のエフェクトの描画
	SetDepthTest(DEPTH_DISABLE);

	Sprite::SetWorld(fMat);
	Sprite::SetSize({ g_WindEffectScale.x, g_WindEffectScale.y });

	float u = ((int)g_currentAnimNo % g_AnimScoreSplitX) / (float)g_AnimScoreSplitX;
	float v = ((int)g_currentAnimNo / g_AnimScoreSplitX) / (float)g_AnimScoreSplitY;

	// 風のエフェクトのテクスチャ全体を使用
	Sprite::SetUVPos(DirectX::XMFLOAT2(u, v));

	if (m_bDirectionRight) {
		Sprite::SetUVScale({ - 1.0f / g_AnimScoreSplitX, 1.0f / g_AnimScoreSplitY });
	}
	else Sprite::SetUVScale({ 1.0f / g_AnimScoreSplitX, 1.0f / g_AnimScoreSplitY }); // 向きを風向きに

	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 0.6f });
	Sprite::SetTexture(m_pWindTex);

	Sprite::Draw();
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	////変換行列の計算
	//DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);

	//DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);

	//DirectX::XMMATRIX mat = S * T;

	////変換行列をGPUに渡すための前処理
	//mat = DirectX::XMMatrixTranspose(mat); // 行列を転置する
	//DirectX::XMFLOAT4X4 fMat;
	//DirectX::XMStoreFloat4x4(&fMat, mat);

	////描画処理
	//Geometory::SetWorld(fMat);
	//Geometory::DrawBox();

	SetDepthTest(DEPTH_ENABLE);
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

	if (!b)
	{
		// 座標をずらして開始位置を調整
		if (m_bDirectionRight) { m_pos[0] = -g_offsetPosX; m_WindEffectPos.x = -g_offsetPosX; }
		else { m_pos[0] = +g_offsetPosX; m_WindEffectPos.x = +g_offsetPosX; }
	}
}
