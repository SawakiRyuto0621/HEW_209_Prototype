#include "Bush.h"
#include "Geometory.h"
#include "ShaderList.h"
#include "Defines.h"

Bush::Bush()
	: m_pos{ 0.0f, 0.0f, 0.0f }
	, m_scale{ 1.0f, 1.0f, 1.0f }
	, m_bAppear(false)
	, m_bBushSet(false)
	, m_pTimer(nullptr)
{
}

Bush::~Bush()
{
}

void Bush::Update(float playerPosZ)
{
	BushAppearFlag();
	BushAppear(playerPosZ);
}

void Bush::Draw()
{
	if (!m_bAppear)
		return;

	//変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);

	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);

	DirectX::XMMATRIX mat = S * T;

	//変換行列をGPUに渡すための前処理
	mat = DirectX::XMMatrixTranspose(mat); // 行列を転置する
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, mat);

	// 変換行列を設定
	Geometory::SetWorld(fMat);
	Geometory::DrawBox();

	////描画処理
	//Geometory::SetWorld(fMat);
	//Geometory::DrawBox();
	//描画処理
	//if (m_pModel)
	//{
	//	// モデルを表示するためのワールド行列を計算 

	//	ShaderList::SetWorld(fMat);

	//	// モデルに使用する各種シェーダーを設定 
	//	m_pModel->SetVertexShader(ShaderList::GetVS(ShaderList::VS_WORLD));
	//	m_pModel->SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT));

	//	// メッシュ別にモデルを表示 
	//	for (int i = 0; i < m_pModel->GetMeshNum(); ++i)
	//	{
	//		// モデルのメッシュを取得 
	//		const Model::Mesh* mesh = m_pModel->GetMesh(i);

	//		// メッシュに割り当てられているマテリアルを取得 
	//		Model::Material material = *m_pModel->GetMaterial(mesh->materialID);

	//		// シェーダーへマテリアルを設定 
	//		ShaderList::SetMaterial(material);

	//		// モデルの描画(内部的に一括で行っていた描画処理を、メッシュごとの描画処理に変更) 
	//		m_pModel->Draw(i);
	//	}
	//}

}

//座標の設定
void Bush::SetPos(float x, float y, float z)
{
	m_pos[0] = x;
	m_pos[1] = y;
	m_pos[2] = z;
}

//拡大率の設定
void Bush::SetScale(float x, float y, float z)
{
	m_scale[0] = x;
	m_scale[1] = y;
	m_scale[2] = z;
}

// Timerの設定
void Bush::SetTimer(Timer* timer)
{
	m_pTimer = timer;
}

// 茂みの出現フラグ
void Bush::BushAppearFlag()
{
	if (!m_pTimer)
		return;

	if (m_pTimer->GetTimer() <= 0.5f) // 設定時間より下回ったら出現
	{
		m_bAppear = true;
	}
	else
	{
		m_bAppear = false;
	}
}
// 茂みの出現位置
void Bush::BushAppear(float PosZ)
{
	if (m_bAppear && !m_bBushSet)
	{
		m_pos[2] = PosZ + METER(85.0f); // プレイヤーの前方に出現
		m_bBushSet = true;
	}
}

float Bush::GetPosZ()
{
	return m_pos[2];
}

void Bush::Escape()
{
	m_pos[2] = m_pos[2] + METER(50.0f);
}