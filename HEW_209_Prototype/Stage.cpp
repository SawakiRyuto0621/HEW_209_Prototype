#include "Stage.h"
#include "Wind.h"
#include <cstdlib>
#include <ctime>
#include "Defines.h"

// ********************  開発履歴  ********************
// 2026/11/14  *****  陳  *****  クラス作成
// 2026/11/15  *****  陳  *****  風（パーティクル）が指定の向きに曲線移動
// 2026/11/16  *****  陳  *****  強度指定、ランダムパターンで風の生成、再生成
// 2026/11/17  *****  陳  *****  風の X座標移動速度が stageの移動速度に比例する
// 2026/11/17  *****  陳  *****  風の X座標移動速度が stageの移動速度に比例する
// 2026/12/7   *****  陳  *****  風が2回同じ方向なら次は逆方向になる

//#ifdef _DEBUG
//constexpr float g_testZ_Speed_Ratio = 3.0f; // テスト用、現在速度 / 最低速度の倍率
//#endif


Stage::Stage()
	: m_pos{ 0.0f, 0.0f, 0.0f }
	, m_scale{ 1.0f, 1.0f, 1.0f }
	, m_fWindCreatePosZ(10.0f) // 風の初期Z座標
	, m_fWindCreatePosZPre(20.0f) // 前の風の初期Z座標を記録
	, m_nWindStrength(0) // 風の強度をランダム生成用(０普通、１強、２弱)
	, m_bWindDirectionRight(true) // 風の向きをランダム生成用(true右向き)
	, m_nPreWindStrength(0) // 一致の風が２回生成しないための記録
	, m_bPreWindDirectionRight(true) // 一致の風が２回生成しないための記録
	, m_bCreateWind(false) // 一致の風が２回生成しないためのフラグ
	, m_nStageSpeedRatio(1) // stageの現在速度 / 最低速度の倍率
	, m_pWind(nullptr) // 風
{
	m_bWindDirectionRight = rand() % 2 == 0; // 0か1
	m_nWindStrength = rand() % 3; // 0か1か2
	// 風
	m_pWind = new Wind(m_bWindDirectionRight, m_nWindStrength, m_fWindCreatePosZ); // true右向き, false左 // 0普通1強2弱
}

Stage::~Stage()
{
	if (m_pWind)// 風
	{
		delete m_pWind;
		m_pWind = nullptr;
	}
}

void Stage::Update()
{
	//if (abs(m_fSpeed[2] / 1000 * (FPS * 60 * 60)) > 200) m_fSpeed[2] = 200.0f * 1000 / (FPS * 60 * 60);
	//SetSpeed(m_fSpeed[0], m_fSpeed[1], m_fSpeed[2]);

	if (m_fWindCreatePosZ > m_fWindCreatePosZPre + METER(45.0f)) // *************************** 距離　45m が離れると
	{
		m_pWind->SetWindReborn(true); // Reborn状態に
	}
	if (m_pWind->bIsReborn()) // Reborn状態なら
	{
		if (m_pWind)
		{
			m_bPreWindDirectionRight = m_bWindDirectionRight; // 前の風の向き更新
			m_nPreWindStrength = m_nWindStrength; // 前の風の強度更新
			static bool NextDirectionRight = false;
			static bool NextDirectionSet = false;
			if (NextDirectionSet) m_bWindDirectionRight = NextDirectionRight; // 逆方向に指定(3回同じ方向回避)

			//delete m_pWind; // 後片付け
			//m_pWind = nullptr;

			while (!m_bCreateWind) // 完全一致の風が２回生成しないためのフラグ
			{
				if (!NextDirectionSet) // 指定がないならランダム
				{
					m_bWindDirectionRight = rand() % 2 == 0; // 0か1
				}
				else NextDirectionSet = false;
				m_nWindStrength = rand() % 3; // 0か1か2

				//// 向きが毎回違うように設定
				//if (m_bPreWindDirectionRight != m_bWindDirectionRight /*||
				//	m_nPreWindStrength != m_nWindStrength*/) // どっちらが不一致なら
				//{
				//	m_bCreateWind = true; // ループ脱出
				//}

				if (m_bPreWindDirectionRight == m_bWindDirectionRight) // 方向が 2回同じなら
				{
					NextDirectionRight = !m_bWindDirectionRight; // 次は逆方向に指定
					NextDirectionSet = true;
					m_bCreateWind = true; // ループ脱出
				}
				m_bCreateWind = true; // ループ脱出
			}
			m_bCreateWind = false; // フラグを戻す
			m_pWind->SetDirectionRight(m_bWindDirectionRight);
			m_pWind->SetStrength(m_nWindStrength);
			m_pWind->SetPosZ(m_fWindCreatePosZ);
			//m_pWind = new Wind(m_bWindDirectionRight, m_nWindStrength, m_fWindCreatePosZ); // 再生成
			m_pWind->SetWindReborn(false); // Reborn状態をfalseに
			m_fWindCreatePosZPre = m_fWindCreatePosZ; // 前の生成Z座標を更新
		}
	}
	else m_pWind->Update(); // 風
}

void Stage::Draw()
{
	if (m_pWind->bIsReborn()) return; // Reborn状態なら描画しない
	m_pWind->Draw(); // 風
}

void Stage::SetPos(float x, float y, float z)
{
	m_pos[0] = x;
	m_pos[1] = y;
	m_pos[2] = z;
}

void Stage::SetScale(float x, float y, float z)
{
	m_scale[0] = x;
	m_scale[1] = y;
	m_scale[2] = z;
}

float Stage::GetWindPosZ() // 風の中心の Z座標を取得
{
	return m_pWind->GetPosZ();
}

float Stage::GetWindWidth() // 風の Z座標の幅
{
	return m_pWind->GetWidth();
}

bool Stage::GetWindDirectionRight() // 風の向きが右か取得
{
	return m_pWind->GetWindDirectIonRight();
}

int Stage::GetWindStrength() // 風の強度を取得
{
	return m_nWindStrength;
}

void Stage::SetWindReborn(bool b) // 風のReborn状態を取得
{
	m_pWind->SetWindReborn(b);
}

void Stage::SetWindCreatePosZ(float posZ) // 風の生成Z座標を設定
{
	m_fWindCreatePosZ = posZ;
}
