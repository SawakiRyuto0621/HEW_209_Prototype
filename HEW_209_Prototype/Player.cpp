#include "Player.h"
#include "Geometory.h"
#include "Input.h"
#include "Defines.h"
#include "ShaderList.h"

constexpr float g_MinimumSpeed = METER(3.0f) / FPS; //最低限速度
constexpr float g_MaximumSpeed = METER(200.0f * 1000) / (FPS * 60 * 60); //最高速度
bool g_bEscape = false; // 獲物が逃走したときの移動フラグ
bool g_bEscapeTurn = false;
bool g_bCatch = false;
float g_CatchStartPosZ = 0.0f;

//float g_MoveByWindX;

Player::Player()
	: m_pos(0.0f, 0.0f, 0.0f)
	, m_scale{1.0f, 1.0f, 1.0f}
	, m_moveSpeed(0.0f, 0.0f, g_MinimumSpeed) // 移動スピード
	, m_turnAngle(0.0f) // 旋回角度
	, m_upAngle(0.0f) // 上下角度
	, m_bTurn(false) // 左右旋回フラグ
	, m_bUpDown(false) // 上下フラグ
	, m_bBoost(false)  // 加速フラグ
	, m_bKeyPress(false)
	, m_collision()//ボックスの当たり判定情報
	, m_pShadowTex(nullptr) //影の見た目
	, m_shadowPos(0.0f, 0.0f, 0.0f)
	, m_shadowCollision() //影の当たり判定情報
	, m_bBlink(false) // 点滅中かどうか
	, m_fBlinkTimer(0.0f) // 点滅時間
	, m_fBlinkCount(0.0f) // 点滅切り替え時間
	, m_isVisible(true) // 表示状態
	, m_playerParticle() // プレイヤーパーティクル
	, m_fMaxSpeedTimer(0.0f)
	, m_bMaxSpeedReached(false)
{

   // ゲーム開始時に前回の演出状態を初期化
   // 逃走演出の初期化
	g_bEscape = false;
	g_bEscapeTurn = false;

	// 捕獲演出の初期化
	g_bCatch = false;
	g_CatchStartPosZ = 0.0f;

	// プレイヤーの当たり判定サイズ
	m_collision.size = DirectX::XMFLOAT3(5.0f, 5.0f, 5.0f);

	m_pModel = new Model();
	if (!m_pModel->Load("Assets/Model/Falcon2.fbx", 0.03f)) {
		MessageBox(NULL, "Falcon.fbx.fbx", "error", MB_OK);
	}

	m_pShadowTex = new Texture();
	if (FAILED(m_pShadowTex->Create("Assets/Texture/Shadow.png")))
	{
		MessageBox(NULL, "shadow テクスチャの読み込みに失敗しました。", "エラー", MB_OK);
	}
}

Player::~Player()
{
	if (m_pShadowTex)
	{
		delete m_pShadowTex;
		m_pShadowTex = nullptr;
	}
}

void Player::Update()
{

	   // 捕獲演出中
	if (g_bCatch)
	{

		// 前方に飛び続ける
		if (m_pos.z < g_CatchStartPosZ + METER(80.0f))
		{
			m_pos.z += METER(7.5f) / FPS;
			m_pos.y += METER(5.5f) / FPS; // 少しずつ上昇

		}
		// 当たり判定を更新
		m_collision.center = m_pos;

		// 影の位置を更新
		m_shadowPos.x = m_pos.x;
		m_shadowPos.z = m_pos.z;
		m_shadowCollision.center = m_shadowPos;

		return;
	}
	// プレイヤー前進（仮）
	m_pos.z += m_moveSpeed.z;
	// スピードが上がっていたら徐々に減速
	ControlSpeed();
	/*if (m_moveSpeed.z > g_MinimumSpeed)
	{
		m_moveSpeed.z -= METER(0.1f) / FPS;
	}*/

	// デバック
	if(1)
	if (IsKeyPress('O')) { 
		m_pos.z = 0.0f; 
		m_moveSpeed.z = g_MinimumSpeed;
	}

	// 風の押し出し
	//if (g_MoveByWindX < 0) { if (m_pos.x > METER(-15.0f)) { m_pos.x += g_MoveByWindX; } }
	//else if (g_MoveByWindX > 0) { if (m_pos.x < METER(15.0f)) { m_pos.x += g_MoveByWindX; } }

	const float speed = METER(7.0f) / FPS;

	if (IsKeyPress('A') || IsKeyPress('D') || IsKeyPress('W') || IsKeyPress('S'))
	{ 
	
		if (IsKeyPress('A')) // 左旋回
		{
			m_bTurn = true;
			// 移動制限まで移動
			if (m_pos.x > METER(-15.0f)) { m_pos.x -= speed; }
			// 旋回角度
			if (m_turnAngle < DirectX::XMConvertToRadians(25.0f))
				m_turnAngle += DirectX::XMConvertToRadians(1.0f);
			m_moveSpeed.x = -speed;
		}
		else if (IsKeyPress('D')) // 右旋回
		{
			m_bTurn = true;
			// 移動制限まで移動
			if (m_pos.x < METER(15.0f)) { m_pos.x += speed; }
			// 旋回角度
			if (m_turnAngle > DirectX::XMConvertToRadians(-25.0f))
				m_turnAngle -= DirectX::XMConvertToRadians(1.0f);
			m_moveSpeed.x = speed;
		}
			
		if (IsKeyPress('W'))
		{
			m_bUpDown = true;
			if (m_upAngle > DirectX::XMConvertToRadians(-25.0f))
				m_upAngle -= DirectX::XMConvertToRadians(1.0f);
			if (IsKeyPress('W'))
				if (m_pos.y < METER(6.0f)) { m_pos.y += speed; }

		}
		else if (IsKeyPress('S'))
		{
			m_bUpDown = true;
			if (m_upAngle < DirectX::XMConvertToRadians(25.0f))
				m_upAngle += DirectX::XMConvertToRadians(1.0f);
			if (IsKeyPress('S'))
				if (m_pos.y > METER(0.5f))
				{
					m_bBoost = true;
					m_pos.y -= speed;
				}

		}

		
		m_bKeyPress = true;
	
	}
	else 
	{
		m_bTurn = false;
		m_bUpDown = false;
		m_bKeyPress = false;
		//m_angle = 0.0f;
		// 旋回の角度を徐々に戻す
		if (m_turnAngle < DirectX::XMConvertToRadians(0.0f))
			m_turnAngle += DirectX::XMConvertToRadians(1.0f);
		else if(m_turnAngle > DirectX::XMConvertToRadians(0.0f))
			m_turnAngle -= DirectX::XMConvertToRadians(1.0f);
		// 上下の角度を徐々に戻す
		if (m_upAngle < DirectX::XMConvertToRadians(0.0f))
			m_upAngle += DirectX::XMConvertToRadians(1.0f);
		else if (m_upAngle > DirectX::XMConvertToRadians(0.0f))
			m_upAngle -= DirectX::XMConvertToRadians(1.0f);


		m_moveSpeed.x = 0.0f;
	}

	//// 捕獲演出中
	//if (g_bCatch)
	//{
	//	// 前方に飛び込む
	//	m_pos.z += METER(6.0f) / FPS;

	//	// 少し浮き上がる
	//	m_pos.y += METER(4.0f) / FPS;

	//	// 通常操作は行わない
	//	return;
	//}

	// プレイヤーの当たり判定
	m_collision.center = m_pos;

	// 影をプレイヤーの真下に移動
	m_shadowPos.x = m_pos.x;
	m_shadowPos.z = m_pos.z;

	// 影の当たり判定
	m_shadowCollision.center = m_shadowPos;

	// 加速中か判定
	bool isAccele =
		m_moveSpeed.z > g_MinimumSpeed;

	// パーティクルの表示切り替え
	m_playerParticle.SetActive(isAccele);
	// パーティクル更新
	if (isAccele){
		m_playerParticle.Update(
			m_pos,
			m_turnAngle,
			m_upAngle);
	}

	Blink();
}

void Player::Draw()
{
	// 変換行列の計算
	DirectX::XMMATRIX mat;
	// Falconモデルの向きを調整
	DirectX::XMMATRIX ModelRotation =
		DirectX::XMMatrixRotationX(
			DirectX::XMConvertToRadians(-45.0f));

	DirectX::XMMATRIX ModelRotationY =
		DirectX::XMMatrixRotationY(
			DirectX::XMConvertToRadians(180.0f));
	DirectX::XMMATRIX Z = DirectX::XMMatrixRotationZ(m_turnAngle);
	DirectX::XMMATRIX X = DirectX::XMMatrixRotationX(m_upAngle);
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, m_pos.z);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);

	mat = S * ModelRotation * ModelRotationY * X * Z * T;

	//if (m_bTurn)
	//{
	//	DirectX::XMMATRIX Z = DirectX::XMMatrixRotationZ(m_turnAngle);
	//	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, m_pos.z);
	//	DirectX::XMMATRIX S =DirectX::XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);
	//	mat = S * ModelRotation  * Z * T;
	//}
	//else if (m_bUpDown)
	//{
	//	DirectX::XMMATRIX X = DirectX::XMMatrixRotationX(m_upAngle);
	//	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, m_pos.z);
	//	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);
	//	mat = S * ModelRotation * X * T;
	//}
	//else
	//{
	//	DirectX::XMMATRIX Z = DirectX::XMMatrixRotationZ(m_turnAngle);
	//	DirectX::XMMATRIX X = DirectX::XMMatrixRotationX(m_upAngle);
	//	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos.x, m_pos.y, m_pos.z);
	//	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale.x, m_scale.y, m_scale.z);
	//	mat = S * ModelRotation  * X * Z * T;
	//}
	// プレイヤーの行列を保存
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat,DirectX::XMMatrixTranspose(mat));

	// 影の大きさ計算
	// 影とプレイヤーの高さの差
	float distance = m_pos.y - m_shadowPos.y;

	// 調整用の値
	const float maxDistance = 6.0f;
	const float minScale = 0.2f;
	const float maxScale = 1.0f;

	// 距離に応じて影を小さくする
	float rate = distance / maxDistance;

	float scale = maxScale - rate * (maxScale - minScale);

	// サイズ制限
	if (scale < minScale)
		scale = minScale;

	if (scale > maxScale)
		scale = maxScale;

	DirectX::XMMATRIX shadowS =
		DirectX::XMMatrixScaling(scale, scale, scale);

	DirectX::XMMATRIX shadowR =
		DirectX::XMMatrixRotationX(DirectX::XM_PIDIV2);

	DirectX::XMMATRIX shadowT =
		DirectX::XMMatrixTranslation(
			m_shadowPos.x,
			m_shadowPos.y,
			m_shadowPos.z);

	DirectX::XMMATRIX shadowMat =
		shadowS * shadowR * shadowT;

	DirectX::XMStoreFloat4x4(
		&fMat,
		DirectX::XMMatrixTranspose(shadowMat));

	// 影の描画
	SetDepthTest(DEPTH_DISABLE);

	Sprite::SetWorld(fMat);
	Sprite::SetSize({ 3.0f, 3.0f });

	// 影のテクスチャ全体を使用
	Sprite::SetUVPos({ 0.0f, 0.0f });
	Sprite::SetUVScale({ 1.0f, 1.0f });

	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	Sprite::SetTexture(m_pShadowTex);

	Sprite::Draw();

	SetDepthTest(DEPTH_ENABLE);
	if (m_isVisible)
	{
		// プレイヤーの描画
		DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(mat));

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

				/*DirectX::XMFLOAT4X4 bones[200];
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


		/*Geometory::SetWorld(fMat);
		Geometory::DrawBox();*/

		Sprite::SetColor({
		1.0f, 1.0f, 1.0f, 1.0f
			}); // 透明度を元に戻す
	}

	// パーティクル描画
	m_playerParticle.Draw();

//#if _DEBUG
//	// 当たり判定のデバッグ表示
//	Collision::Draw(m_collision);
//#endif
}
void Player::SetPos(DirectX::XMFLOAT3 pos)
{
	m_pos = pos;

	// 当たり判定も同じ位置にする
	m_collision.center = m_pos;
	m_collision.rotationZ = m_turnAngle;
}

DirectX::XMFLOAT3 Player::GetPos()
{
	DirectX::XMFLOAT3 playerPos = m_pos;
	return playerPos;
}

float Player::GetPosZ()
{
	return m_pos.z;
}

float Player::GetPosY()
{
	return m_pos.y;
}

void Player::SetScale(float x, float y, float z)
{
	m_scale.x = x;
	m_scale.y = y;
	m_scale.z = z;

	m_collision.size.x = 1.0f * x;
	m_collision.size.y = 0.5f * y;
	m_collision.size.z = 0.5f * z;
}

bool Player::GetKeyPress()
{
	return m_bKeyPress;
}

DirectX::XMFLOAT3 Player::GetPlayerSpeed() // Playerの速度を取得(現在は主にX)
{
	return m_moveSpeed;
}

void Player::AddSpeed(float x, float y, float z) //速度変更
{
	float minSpeed = METER(20.0f * 1000) / (FPS * 60 * 60); //最低速度
	float maxSpeed = METER(200.0f * 1000) / (FPS * 60 * 60);//最高速度(200で約80表示になる...?)
	/*if (m_moveSpeed.z + z * 2 >= minSpeed)
	{
		m_moveSpeed.x += x;
		m_moveSpeed.y += y;
		m_moveSpeed.z += z;
	}*/

	m_moveSpeed.x += x;
	m_moveSpeed.y += y;
	m_moveSpeed.z += z;

	// 最高速度を超えないようにする
	if (m_moveSpeed.z > maxSpeed)
	{
		m_moveSpeed.z = maxSpeed;
	}

	// 最低速度を下回らないようにする
	if (m_moveSpeed.z < g_MinimumSpeed)
	{
		m_moveSpeed.z = g_MinimumSpeed;
	}

	// 最高速度を超えないようにする
	if (m_moveSpeed.z > g_MaximumSpeed)
	{
		m_moveSpeed.z = g_MaximumSpeed;
	}
}

const Collision::Box& Player::GetCollisionBox()
{
	return m_collision;

}

void Player::SetShadowPos(DirectX::XMFLOAT3 pos)
{
	m_shadowPos = pos;
	// 影の当たり判定位置を更新
	m_shadowCollision.center = m_shadowPos;
}

Collision::Box Player::GetShadowCollision()
{
	return  m_shadowCollision;
}

void Player::Blink()
{
	if (m_bBlink)
	{
		float deltaTime = 1.0f / 60.0f;
		m_fBlinkTimer += deltaTime;
		m_fBlinkCount += deltaTime;

		// 0.1秒ごとに表示を切り替える
		if (m_fBlinkCount >= 0.1f)
		{
			m_isVisible = !m_isVisible;
			m_fBlinkCount = 0.0f;
		}
		// 赤色と白色を切り替える(ステージ事変わるので一旦保留）
		if (m_isVisible)
		{
			//Sprite::SetColor({1.0f, 0.0f, 0.0f, 1.0f});
		}
		else
		{
			Sprite::SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		}

		// 1秒経過したら点滅終了
		if (m_fBlinkTimer >= 1.0f)
		{
			m_bBlink = false;
			m_isVisible = true;

			Sprite::SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		}
	}
}

void Player::StartBlink()
{
	
	m_fBlinkTimer = 0.0f;
	m_fBlinkCount = 0.0f;
	m_isVisible = true;
	m_bBlink = true;
}

bool Player::IsBlink()
{
	return m_bBlink;
}

void Player::StartEscape(float targetZ)
{
	g_bEscape = true;
	m_pos.y = 5.0f;

	if (!g_bEscapeTurn)
	{
		if (m_pos.z < targetZ ) // 茂みの前まで
		{
			m_pos.x = 0.0f;
			m_pos.z += METER(11.0f) / FPS;
			if (m_pos.z >= targetZ)
			{
				m_pos.z = targetZ;
				g_bEscapeTurn = true;
			}
		}
	}
	else if( m_pos.x < METER(50.0f)) // 旋回して追いかけるのを終える（仮
	{
		m_pos.x += METER(15.0f) / FPS;
		m_pos.z += METER(3.0f) / FPS;
		if (m_turnAngle > DirectX::XMConvertToRadians(-25.0f))
			m_turnAngle -= DirectX::XMConvertToRadians(1.0f);
	}
	// 当たり判定を更新
	m_collision.center = m_pos;
	// 影をプレイヤーの真下に移動
	m_shadowPos.x = m_pos.x;
	m_shadowPos.z = m_pos.z;
	m_shadowCollision.center = m_shadowPos;
}

void Player::StartCatch()
{
	if (g_bCatch)
		return;

	g_bCatch = true;
	g_CatchStartPosZ = m_pos.z;
	//float nowPos = m_pos.z;
	//if()
	/*m_pos.y += METER(4.0f) / FPS;
	m_pos.z += METER(8.0f) / FPS;*/
}

void Player::ControlSpeed()
{
	// 最高速度に到達したら
	if (m_moveSpeed.z >= g_MaximumSpeed)
	{
		m_moveSpeed.z = g_MaximumSpeed;
		m_bMaxSpeedReached = true;
	}

	// 最高速度を1秒間維持
	if (m_bMaxSpeedReached)
	{
		m_fMaxSpeedTimer += 1.0f / FPS;

		// 1秒経過したら減速開始
		if (m_fMaxSpeedTimer >= 0.5f)
		{
			m_bMaxSpeedReached = false;
		}
	}
	else
	{
		// スピードが上がっていたら徐々に減速
		if (m_moveSpeed.z > g_MinimumSpeed)
		{
			// 現在の速度の割合
			float speedRate = m_moveSpeed.z / g_MaximumSpeed;

			// 速度が速いほど減速量を大きくする
			float deceleration = METER(0.1f) * speedRate;

			m_moveSpeed.z -= deceleration / FPS;

			// 最低速度を下回らないようにする
			if (m_moveSpeed.z < g_MinimumSpeed)
			{
				m_moveSpeed.z = g_MinimumSpeed;
			}
		}
	}
}
//void Player::SetMoveByWindX(float movementX)
//{
//	g_MoveByWindX = movementX;
//}
//
//float Player::GetMoveByWindX()
//{
//	return g_MoveByWindX;
//}
