//獲物
#include "Prey.h"
#include "Geometory.h"
#include "ShaderList.h"
#include "Defines.h"
#include "Input.h"

bool g_bEscapeStart = false;

Prey::Prey()
	:m_pos{0.0f,0.0f,0.0f}
	,m_scale{1.0f,1.0f,1.0f}
	//,m_pCamera(nullptr)
	,m_pModel(nullptr), m_pPlayer(nullptr), m_bAppear(false)
	,m_bEscapeEnd(false), m_bCatchStart(false), m_bCatch(false)
	,m_fSpeedRate(0.93f), m_collision{{0.0f,0.0f,0.0f}, {1.0f, 1.0f, 1.0f}}
	,m_bCatchFly(false), m_catchFlyTimer(0.0f)
{
	m_collision.size = DirectX::XMFLOAT3(5.0f, 5.0f, 5.0f);
	// 獲物のモデル(仮)
	m_pModel = new Model();
	//m_pModel = new Model();
	g_bEscapeStart = false;
	if (!m_pModel->Load("Assets/Model/character_duck.fbx", 1.0f)) {
		MessageBox(NULL, "character_duck.fbx", "error", MB_OK);
	}
	/*if (!m_pModel->Load("Assets/Model/Usagi.fbx", 1.0f)) {
		MessageBox(NULL, "character_duck.fbx.fbx", "error", MB_OK);
	}*/

	/*m_pModel->Load("Assets/Model/UsagiRunning.fbx", 1.0f);
	m_pModel->AddAnimation("Assets/Model/UsagiRunning.fbx");
	
	m_pModel->PlayAnime(0, true);*/
}

Prey::~Prey()
{
	if (m_pModel) {
		delete m_pModel;
		m_pModel = nullptr;
	}

	/*if (m_pPlayer) {
		delete m_pPlayer;
		m_pPlayer = nullptr;
	}*/
}

void Prey::Update()
{
	//m_pModel->Step(1.0f / FPS);
	if (g_bEscapeStart) return;


	// 捕獲演出中
	if (m_bCatch)
	{
		if (!m_bCatchFly)
		{
			// プレイヤーと一緒に上昇
			m_pos[1] += METER(5.5f) / FPS;
			m_pos[2] += METER(7.5f) / FPS;

			//m_catchFlyTimer += 1.0f / FPS;

		/*	if (m_catchFlyTimer >= 2.0f)
			{
				m_bCatchFly = true;
			}*/
		}
		//else
		//{
		//	// 斜め上方向に飛び去る
		//	m_pos[0] += METER(5.0f) / FPS;
		//	m_pos[1] += METER(8.0f) / FPS;
		//	m_pos[2] += METER(5.0f) / FPS;
		//}

		m_collision.center.x = m_pos[0];
		m_collision.center.y = m_pos[1];
		m_collision.center.z = m_pos[2];

		return;
	}
	//if (m_bCatch) return;

	//デバック用
	if(1)
	if (IsKeyPress('O'))
	{
		m_pos[2] = m_pPlayer->GetPosZ() + METER(20.0f);
	}

	PreyAppearFlag(); // 獲物の出現判定

	if (m_bAppear)
	{
		float playerSpeed = m_pPlayer->GetPlayerSpeed().z; // プレイヤーの速度を取得

		if (m_pPlayer->GetPosZ() > 600.0f)
		{
			if (m_pos[2] < m_pPlayer->GetPosZ())
			{
				m_pos[2] = m_pPlayer->GetPosZ();
			}
			else
			{
				m_pos[2] += playerSpeed * m_fSpeedRate;
			}
		}
		else
		{
			m_pos[2] += playerSpeed; // プレイヤーの速度に合わせて獲物が前進
		}
	}
	
	m_collision.center.x = m_pos[0];
	m_collision.center.y = m_pos[1];
	m_collision.center.z = m_pos[2];
}

void Prey::Draw()
{
	// 獲物が出現してなかったら描画しない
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

	//m_pModel->SetVertexShader(ShaderList::GetVS(ShaderList::VS_WORLD));
	////m_pModel->SetVertexShader(ShaderList::GetVS(ShaderList::VS_ANIME));
	//m_pModel->SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT));

	//描画処理
	if (m_pModel)
	{
		// モデルを表示するためのワールド行列を計算 

		ShaderList::SetWorld(fMat);

		// モデルに使用する各種シェーダーを設定 
		m_pModel->SetVertexShader(ShaderList::GetVS(ShaderList::VS_WORLD));
		//m_pModel->SetVertexShader(ShaderList::GetVS(ShaderList::VS_ANIME));
		m_pModel->SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT));

		// メッシュ別にモデルを表示 
		for (int i = 0; i < m_pModel->GetMeshNum(); ++i)
		{
			// モデルのメッシュを取得 
			//const Model::Mesh* mesh = m_pModel->GetMesh(i);

			const Model::Mesh* mesh = m_pModel->GetMesh(i);

		/*	DirectX::XMFLOAT4X4 bones[200];
			for (int boneIdx = 0; boneIdx < mesh->bones.size(); ++boneIdx)
			{
				const Model::Bone& bone = mesh->bones[boneIdx];
				DirectX::XMStoreFloat4x4(
					&bones[boneIdx],
					DirectX::XMMatrixTranspose(bone.invOffset * m_pModel->GetBoneMatrix(bone.nodeIndex))
				);
			}
			ShaderList::SetBones(bones);*/

			// メッシュに割り当てられているマテリアルを取得 
			Model::Material material = *m_pModel->GetMaterial(mesh->materialID);

			// シェーダーへマテリアルを設定 
			ShaderList::SetMaterial(material);

			// モデルの描画(内部的に一括で行っていた描画処理を、メッシュごとの描画処理に変更) 
			m_pModel->Draw(i);
		}
	}

	////描画処理
	//Geometory::SetWorld(fMat);
	//Geometory::DrawBox();
//#if _DEBUG
//	// 当たり判定のデバッグ表示
//	Collision::Draw(m_collision);
//#endif
}

void Prey::SetPos(Player* player)
{
	m_pPlayer = player;
	
	/*m_collision.center.x = x;
	m_collision.center.y = y;
	m_collision.center.z = z;*/
}

void Prey::SetScale(float x, float y, float z)
{
	m_scale[0] = x;
	m_scale[1] = y;
	m_scale[2] = z;

	m_collision.size.x = 1.0f * x;
	m_collision.size.y = 1.0f * y;
	m_collision.size.z = 1.0f * z;
}

void Prey::PreyAppearFlag()
{
	// プレイヤーが一定の位置を超えたら、獲物を出現させる
	if (m_pPlayer && m_pPlayer->GetPosZ() > 165.0f && !m_bAppear)
	{
		m_bAppear = true;

		// プレイヤーの前方に出現
		m_pos[2] = m_pPlayer->GetPosZ() + METER(25.0f);
	}
}

void Prey::PreyAppear()
{
	if (m_pPlayer && m_bAppear)
	{
		// プレイヤーの前方に獲物を出現
		m_pos[2] = m_pPlayer->GetPosZ() + METER(15.0f);
	}
}

void Prey::Escape(float targetZ)
{
	if (m_bEscapeEnd)
		return;

	g_bEscapeStart = true;

	m_pos[2] += METER(15.0f) / FPS;

	if (m_pos[2] > targetZ) //茂みまで逃げたかの判定
	{
		m_bEscapeEnd = true;
		m_bAppear = false;
	}
	
}

void Prey::Catch(float playerY, float playerZ)
{
	m_bCatch = true;
	m_bCatchFly = false;
	m_catchFlyTimer = 0.0f;

	m_pos[0] = 0.0f;
	m_pos[1] = playerY - METER(1.8f);
	m_pos[2] = playerZ - METER(0.5f);

	m_collision.center.x = m_pos[0];
	m_collision.center.y = m_pos[1];
	m_collision.center.z = m_pos[2];
}

bool Prey::IsCatch()
{
	return m_bCatch;
}

const Collision::Box& Prey::GetCollisionBox()
{
	return m_collision;
}

bool Prey::GetPreyAppearFlag()
{
	return m_bAppear;
}

DirectX::XMFLOAT3 Prey::GetPos() const
{
	return DirectX::XMFLOAT3(
		m_pos[0],
		m_pos[1],
		m_pos[2]
	);
}
