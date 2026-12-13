#include "WindParticles.h"
#include "Geometory.h"
#include "Defines.h"
#include <cstdlib>
#include <ctime>
#include "Model.h"
#include "ShaderList.h"

// ********************  開発履歴  ********************
// 2026/11/14  *****  陳  *****  クラス作成
// 2026/11/15  *****  陳  *****  風（パーティクル）が指定の向きに曲線移動
// 2026/11/16  *****  陳  *****  強度指定、ランダムパターンで風の生成、再生成
// 2026/11/17  *****  陳  *****  風の X座標移動速度が stageの移動速度に比例する
// 2026/12/7   *****  陳  *****  WaveCountの初期値をランダムにして位置をばらす

constexpr float g_fParticleSpeedX_Normal = METER(12.0f) / FPS; // ****** 一旦x座標移動速度の設定(1フレイムの移動量)(普通)
constexpr float g_fParticleSpeedX_Strong = METER(18.0f) / FPS; // ****** 一旦x座標移動速度の設定(1フレイムの移動量)(強)
constexpr float g_fParticleSpeedX_Weak = METER(8.0f) / FPS; // ****** 一旦x座標移動速度の設定(1フレイムの移動量)(弱)

constexpr float g_fParticleX_Distance = METER(5.0f); // パーティクル間の X座標距離
constexpr float g_WaveX_Move = METER(30.0f / 2); // 曲線終点までの距離
constexpr float g_WaveY_Move_Normal = METER(7.0f); // 制御点の高さ
constexpr float g_WaveY_Move_Strong = METER(5.0f); // 制御点の高さ
constexpr float g_WaveY_Move_Weak = METER(6.0f); // 制御点の低さ

float g_leafScale[3] = { 0.05f, 0.5f, 0.3f };
constexpr float g_leafRotataAngleX = DirectX::XMConvertToRadians(180.0f);
constexpr float g_leafRotataAngleZ = DirectX::XMConvertToRadians(90.0f);
constexpr float g_leafRotateAnimStart = 0.0f;
constexpr float g_leafRotateAnimEnd = DirectX::XMConvertToRadians(360.0f);
static float g_leafRotateAnim = 0.0f;
//static int g_LeafPattenA = 0;
//static int g_LeafPattenB = 7;
//static int g_LeafPattenC = 14;

constexpr float g_posStartX = 5.0f;
constexpr float g_posStartY = 6.0f;

WindParticles::WindParticles(float posZ, bool directionRight,float width,
	int pattern, int strength) // 生成時Z座標, 右向きか、Z座標の幅、違うパーティクルのパターン、強度
	: m_pModel(nullptr)
	, m_pos{ g_posStartX, g_posStartY, posZ} // ***** 初期位置座標を調整
	, m_scale{ 0.2f, 0.2f, 0.2f } // 0.2f
	, m_MaterialAmbient{1.0f, 1.0f, 1.0f}
	//, m_fSpeed{ 0.0f, 0.0f, 0.0f}
	, m_fWaveCnt(0.0f) // ベジェ曲線用カウント
	, m_fStartZ_Pos(posZ)  // 生成時Z座標
	, m_fStartPos{ 0.0f, 0.0f, posZ } // ベジェ曲線初期位置
	, m_fPaPos{ 0.0f, 0.0f, posZ } // ベジェ曲線制御点Pa
	, m_fPbPos{ 0.0f, 0.0f, posZ } // ベジェ曲線制御点Pb
	, m_fEndPos{ 0.0f, 0.0f, posZ } // ベジェ曲線終点
	//, m_fAccelerateWithPlayer(1.0f)
	//, m_fPosChangeBySpeedX(0.0f)
	, m_bDirectionRight(directionRight) // 右に向くか
	, m_fWindWidth(width) // Z座標の幅
	, m_nFrontBackPattern(pattern) // 違うパーティクルで違う位置パターン
	, m_nStrength(strength) // 強度
	, m_bReborn(false) // Reborn状態
{
	m_pModel = new Model();
	if (!m_pModel->Load
	("Assets/Model/happa2.fbx", 2.0f)) // 倍率と反転は省略可
	{
		MessageBox(NULL, "WindParticles.cpp, happa2.fbx", "Error", MB_OK);
	};

	switch(strength) // 強度によるベジェ曲線制御点初期化
	{
	case 0:
		ConstructorWindNormal(m_fStartZ_Pos); // 普通
		break;
	case 1:
		ConstructorWindStrong(m_fStartZ_Pos); // 強
		break;
	case 2:
		ConstructorWindWeak(m_fStartZ_Pos); // 弱
		break;
	default:
		break;
	}
	m_fWaveCnt = -1.0f / ((rand() % 5 + 1) * 2); // 1.0f / ((1～5) * 2) // 曲線の初期 Countで位置をばらす
}

WindParticles::~WindParticles()
{
	if (m_pModel) { delete m_pModel; m_pModel = nullptr; }
}

void WindParticles::Update()
{
	if (bReborn())
	{
		m_pos[2] = m_fStartZ_Pos; // Z座標 reset
		m_fWaveCnt = 0.0f; // 曲線カウント reset
		g_leafRotateAnim = g_leafRotateAnimStart;
	}
	// ベジェ曲線
	if (m_fWaveCnt >= 1.0f) // 0から1
	{
		m_fWaveCnt = 0.0f;
		//g_LeafPattenA = rand() % 5;
		//g_LeafPattenB = rand() % 5 * 2;
		//g_LeafPattenC = rand() % 5 * 3;
	}
	else
	{ // ベジェ曲線移動
		m_pos[0] = m_fStartPos[0] * (1.0f - m_fWaveCnt) * (1.0f - m_fWaveCnt) * (1.0f - m_fWaveCnt)
			+ m_fPaPos[0] * (1.0f - m_fWaveCnt) * (1.0f - m_fWaveCnt) * (3.0f * m_fWaveCnt)
			+ m_fPbPos[0] * (1.0f - m_fWaveCnt) * 3.0f * m_fWaveCnt * m_fWaveCnt
			+ m_fEndPos[0] * m_fWaveCnt * m_fWaveCnt * m_fWaveCnt; // x座標移動
		m_pos[1] = m_fStartPos[1] * (1.0f - m_fWaveCnt) * (1.0f - m_fWaveCnt) * (1.0f - m_fWaveCnt)
			+ m_fPaPos[1] * (1.0f - m_fWaveCnt) * (1.0f - m_fWaveCnt) * (3.0f * m_fWaveCnt)
			+ m_fPbPos[1] * (1.0f - m_fWaveCnt) * 3.0f * m_fWaveCnt * m_fWaveCnt
			+ m_fEndPos[1] * m_fWaveCnt * m_fWaveCnt * m_fWaveCnt; // y座標移動

		g_leafRotateAnim = g_leafRotateAnimEnd * m_fWaveCnt * -1.0f; // 風の中で回る
			// m_pos[2] -= g_testZ_Speed; // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~テスト用に奥から手前に Z座標移動
		if (!m_bReborn) // 通常状態
		{
			switch (m_nStrength) // 強度で X座標移動速度を調整
			{
			case 0: // 普通
				m_fWaveCnt += 1.0f / (g_WaveX_Move / 
					(g_fParticleSpeedX_Normal /** m_fAccelerateWithPlayer*/)); 
				// 1 / (g_WaveX_Moveまで必須のフレイム数)
				break;
			case 1: // 強
				m_fWaveCnt += 1.0f / (g_WaveX_Move /
					(g_fParticleSpeedX_Strong /** m_fAccelerateWithPlayer*/)); 
				// 1 / (g_WaveX_Moveまで必須のフレイム数)
				break;
			case 2: // 弱
				m_fWaveCnt += 1.0f / (g_WaveX_Move /
					(g_fParticleSpeedX_Weak /** m_fAccelerateWithPlayer*/)); 
				// 1 / (g_WaveX_Moveまで必須のフレイム数)
				break;
			default:
				break;
			}
		}
	}
}

void WindParticles::Draw()
{
	if (bReborn()) return; // Reborn状態なら描画しない
	//変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);
	DirectX::XMMATRIX S;
	DirectX::XMMATRIX Rx = DirectX::XMMatrixRotationX(0.0f);
	DirectX::XMMATRIX Ry = DirectX::XMMatrixRotationY(0.0f);
	DirectX::XMMATRIX Rz = DirectX::XMMatrixRotationZ(0.0f);

	if (m_nFrontBackPattern % 2) // Leaf
		
		/*(m_nFrontBackPattern == g_LeafPattenA ||
		m_nFrontBackPattern == g_LeafPattenB ||
		m_nFrontBackPattern == g_LeafPattenC)*/
	{
		S = DirectX::XMMatrixScaling(g_leafScale[0], g_leafScale[1], g_leafScale[2]);
		if(!m_bDirectionRight) Rz = DirectX::XMMatrixRotationZ(g_leafRotataAngleZ + g_leafRotateAnim);
		else Rz = DirectX::XMMatrixRotationZ(-1.0f * (g_leafRotataAngleZ + g_leafRotateAnim));
	}
	else // Box
	{
		S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);
	}
	DirectX::XMMATRIX R = Rx * Ry * Rz;
	DirectX::XMMATRIX mat = S * R * T;

	//変換行列をGPUに渡すための前処理
	mat = DirectX::XMMatrixTranspose(mat); // 行列を転置する
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, mat);

	//描画処理
	if (m_nFrontBackPattern % 2)
		/*(m_nFrontBackPattern == g_LeafPattenA ||
		m_nFrontBackPattern == g_LeafPattenB ||
		m_nFrontBackPattern == g_LeafPattenC) */// leaf
	{
		// シェーダーに必要なデータを設定 
		ShaderList::SetWorld(fMat);
		// SetView, Projectionはすでに設定しているので省略

		// モデルに使用する各種シェーダーを設定 
		m_pModel->SetVertexShader(ShaderList::GetVS(ShaderList::VS_WORLD));
		m_pModel->SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT));
		// メッシュ別にモデルを表示 
		for (int i = 0; i < m_pModel->GetMeshNum(); ++i) {

			// モデルのメッシュを取得 
			const Model::Mesh* mesh = m_pModel->GetMesh(i);

			// メッシュに割り当てられているマテリアルを取得 
			Model::Material material = *m_pModel->GetMaterial(mesh->materialID);

			material.ambient.x = m_MaterialAmbient.x; // xは赤(r)を示す 
			material.ambient.y = m_MaterialAmbient.y; // yは緑(g)を示す 
			material.ambient.z = m_MaterialAmbient.z; // zは青(b)を示す 
			// シェーダーへマテリアルを設定 
			ShaderList::SetMaterial(material);

			// 深度テストの有効化 
			SetDepthTest(DEPTH_ENABLE);

			// モデルの描画(内部的に一括で行っていた描画処理を、メッシュごとの描画処理に変更) 
			m_pModel->Draw(i);

		}
	}
	else
	{
		Geometory::SetWorld(fMat);
		Geometory::DrawBox();
	}
}

void WindParticles::SetPos(float x, float y, float z)
{
	m_pos[0] = x;
	m_pos[1] = y;
	m_pos[2] = z;
}

void WindParticles::SetScale(float x, float y, float z)
{
	m_scale[0] = x;
	m_scale[1] = y;
	m_scale[2] = z;
}

//void WindParticles::PosChangeBySpeed(float x, float y, float z)
//{
//	m_fPosChangeBySpeedX = x;
//}

bool WindParticles::bReborn() // Reborn状態の取得
{
	return m_bReborn;
}

void WindParticles::ConstructorWindNormal(float posZ) // 曲線制御点、終点（強度：普通）
{
	ParticlesLocation();
	if (m_bDirectionRight) // -------------------------------------------------------------------------- 右向き
	{
		m_fPaPos[0] = m_fStartPos[0] + g_WaveX_Move * 0.9f;
		m_fPaPos[1] = m_fStartPos[1] + g_WaveY_Move_Normal;
		m_fPaPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pa
		m_fPbPos[0] = m_fStartPos[0] + g_WaveX_Move * 0.1f;
		m_fPbPos[1] = m_fStartPos[1] - g_WaveY_Move_Normal;
		m_fPbPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pb
		m_fEndPos[0] = m_fStartPos[0] + g_WaveX_Move;
		m_fEndPos[1] = m_fStartPos[1];
		m_fEndPos[2] = m_fStartPos[2]; // ベジェ曲線終点
	}
	else // ---------------------------------------------------------------------------------------- 左向き
	{
		m_fPaPos[0] = m_fStartPos[0] - g_WaveX_Move * 0.9f;
		m_fPaPos[1] = m_fStartPos[1] + g_WaveY_Move_Normal;
		m_fPaPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pa
		m_fPbPos[0] = m_fStartPos[0] - g_WaveX_Move * 0.1f;
		m_fPbPos[1] = m_fStartPos[1] - g_WaveY_Move_Normal;
		m_fPbPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pb
		m_fEndPos[0] = m_fStartPos[0] - g_WaveX_Move;
		m_fEndPos[1] = m_fStartPos[1];
		m_fEndPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線終点
	}
}

void WindParticles::ConstructorWindStrong(float posZ) // 曲線制御点、終点（強度：強）
{
	ParticlesLocation();
	if (m_bDirectionRight) // -------------------------------------------------------------------------- 右向き
	{
		m_fPaPos[0] = m_fStartPos[0] + g_WaveX_Move * 1.0f;
		m_fPaPos[1] = m_fStartPos[1] + g_WaveY_Move_Strong;
		m_fPaPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pa
		m_fPbPos[0] = m_fStartPos[0] + g_WaveX_Move * 0.0f;
		m_fPbPos[1] = m_fStartPos[1] - g_WaveY_Move_Strong;
		m_fPbPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pb
		m_fEndPos[0] = m_fStartPos[0] + g_WaveX_Move;
		m_fEndPos[1] = m_fStartPos[1];
		m_fEndPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線終点
	}
	else // ---------------------------------------------------------------------------------------- 左向き
	{
		m_fPaPos[0] = m_fStartPos[0] - g_WaveX_Move * 1.0f;
		m_fPaPos[1] = m_fStartPos[1] + g_WaveY_Move_Strong;
		m_fPaPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pa
		m_fPbPos[0] = m_fStartPos[0] - g_WaveX_Move * 0.0f;
		m_fPbPos[1] = m_fStartPos[1] - g_WaveY_Move_Strong;
		m_fPbPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pb
		m_fEndPos[0] = m_fStartPos[0] - g_WaveX_Move;
		m_fEndPos[1] = m_fStartPos[1];
		m_fEndPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線終点
	}
}

void WindParticles::ConstructorWindWeak(float posZ) // 曲線制御点、終点（強度：弱）
{
	ParticlesLocation();
	if (m_bDirectionRight) // -------------------------------------------------------------------------- 右向き
	{
		m_fPaPos[0] = m_fStartPos[0] + g_WaveX_Move * 0.4f;
		m_fPaPos[1] = m_fStartPos[1] - g_WaveY_Move_Weak;
		m_fPaPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pa
		m_fPbPos[0] = m_fStartPos[0] + g_WaveX_Move * 0.6f;
		m_fPbPos[1] = m_fStartPos[1] - g_WaveY_Move_Weak;
		m_fPbPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pb
		m_fEndPos[0] = m_fStartPos[0] + g_WaveX_Move;
		m_fEndPos[1] = m_fStartPos[1];
		m_fEndPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線終点
	}
	else // ---------------------------------------------------------------------------------------- 左向き
	{
		m_fPaPos[0] = m_fStartPos[0] - g_WaveX_Move * 0.4f;
		m_fPaPos[1] = m_fStartPos[1] - g_WaveY_Move_Weak;
		m_fPaPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pa
		m_fPbPos[0] = m_fStartPos[0] - g_WaveX_Move * 0.6f;
		m_fPbPos[1] = m_fStartPos[1] - g_WaveY_Move_Weak;
		m_fPbPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線制御点 Pb
		m_fEndPos[0] = m_fStartPos[0] - g_WaveX_Move;
		m_fEndPos[1] = m_fStartPos[1];
		m_fEndPos[2] = posZ/*m_fStartPos[2]*/; // ベジェ曲線終点
	}
}

void WindParticles::ParticlesLocation() // 左右向きでの初期位置
{
	if (m_bDirectionRight) // -------------------------------------------------------------------------- 右向き
	{
		m_fStartPos[0] = g_posStartX * -1.0f; m_fStartPos[1] = g_posStartY; m_fStartPos[2] = m_pos[2]; // ベジェ曲線の初期位置座標
		switch (m_nFrontBackPattern) // 15個に分ける
		{
		case 0: // 真ん中
			break;
		case 1: // 真ん中、左1
			m_pos[0] -= g_fParticleX_Distance;
			m_fStartPos[0] -= g_fParticleX_Distance;
			break;
		case 2: // 真ん中、右1
			m_pos[0] += g_fParticleX_Distance;
			m_fStartPos[0] += g_fParticleX_Distance;
			break;
		case 3: // // 真ん中、左2
			m_pos[0] -= g_fParticleX_Distance * 2;
			m_fStartPos[0] -= g_fParticleX_Distance * 2;
			break;
		case 4: // 真ん中、右2
			m_pos[0] += g_fParticleX_Distance * 2;
			m_fStartPos[0] += g_fParticleX_Distance * 2;
			break;
		case 5: // 奥
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			break;
		case 6: // 奥、左1
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance;
			m_fStartPos[0] -= g_fParticleX_Distance;
			break;
		case 7: // 奥、右1
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance;
			m_fStartPos[0] += g_fParticleX_Distance;
			break;
		case 8: // 奥、左2
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance * 2;
			m_fStartPos[0] -= g_fParticleX_Distance * 2;
			break;
		case 9: // 奥、右2
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance * 2;
			m_fStartPos[0] += g_fParticleX_Distance * 2;
			break;
		case 10: // 手前
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			break;
		case 11: // 手前、左1
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance;
			m_fStartPos[0] -= g_fParticleX_Distance;
			break;
		case 12: // 手前、右1
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance;
			m_fStartPos[0] += g_fParticleX_Distance;
			break;
		case 13: // 手前、左2
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance * 2;
			m_fStartPos[0] -= g_fParticleX_Distance * 2;
			break;
		case 14: // 手前、右2
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance * 2;
			m_fStartPos[0] += g_fParticleX_Distance * 2;
			break;
		default:
			break;
		}
	}
	else // -------------------------------------------------------------------------- 左向き
	{
		m_fStartPos[0] = g_posStartX; m_fStartPos[1] = g_posStartY; m_fStartPos[2] = m_pos[2];
		switch (m_nFrontBackPattern) // 15個に分ける
		{
		case 0: // 真ん中
			break;
		case 1: // 真ん中、左1
			m_pos[0] -= g_fParticleX_Distance;
			m_fStartPos[0] -= g_fParticleX_Distance;
			break;
		case 2: // 真ん中、右1
			m_pos[0] += g_fParticleX_Distance;
			m_fStartPos[0] += g_fParticleX_Distance;
			break;
		case 3: // 真ん中、左2
			m_pos[0] -= g_fParticleX_Distance * 2;
			m_fStartPos[0] -= g_fParticleX_Distance * 2;
			break;
		case 4: // 真ん中、右2
			m_pos[0] += g_fParticleX_Distance * 2;
			m_fStartPos[0] += g_fParticleX_Distance * 2;
			break;
		case 5: // 奥
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			break;
		case 6: // 奥、左1
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance;
			m_fStartPos[0] -= g_fParticleX_Distance;
			break;
		case 7: // 奥、右1
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance;
			m_fStartPos[0] += g_fParticleX_Distance;
			break;
		case 8: // 奥、左2
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance * 2;
			m_fStartPos[0] -= g_fParticleX_Distance * 2;
			break;
		case 9: // 奥、右2
			m_pos[2] += m_fWindWidth / 2;
			m_fStartPos[2] += m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance * 2;
			m_fStartPos[0] += g_fParticleX_Distance * 2;
			break;
		case 10: // 手前
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			break;
		case 11: // 手前、左1
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance;
			m_fStartPos[0] -= g_fParticleX_Distance;
			break;
		case 12: // 手前、右1
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance;
			m_fStartPos[0] += g_fParticleX_Distance;
			break;
		case 13: // 手前、左2
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] -= g_fParticleX_Distance * 2;
			m_fStartPos[0] -= g_fParticleX_Distance * 2;
			break;
		case 14: // 手前、右2
			m_pos[2] -= m_fWindWidth / 2;
			m_fStartPos[2] -= m_fWindWidth / 2;
			m_pos[0] += g_fParticleX_Distance * 2;
			m_fStartPos[0] += g_fParticleX_Distance * 2;
			break;
		default:
			break;
		}
	}
}

void WindParticles::SetWindReborn(bool b)
{
	m_bReborn = b;
}

void WindParticles::SetStrength(int strength)
{
	m_nStrength = strength;
}

void WindParticles::SetPosZ(float posZ)
{
	m_pos[2] = posZ;
	switch (m_nStrength)
	{
	case 0: // 普通
		ConstructorWindNormal(posZ);
		break;
	case 1: // 強
		ConstructorWindStrong(posZ);
		break;
	case 2: // 弱
		ConstructorWindWeak(posZ);
		break;
	default:
		break;
	}
	m_fWaveCnt = -1.0f / ((rand() % 5 + 1) * 2); // 1.0f / ((1～5) * 2) // 曲線の初期 Countで位置をばらす
}

