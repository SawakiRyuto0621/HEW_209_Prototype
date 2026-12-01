#include "Player.h"
#include "Geometory.h"
#include "Input.h"
#include "Defines.h"

Player::Player()
	: m_pos{0.0f, 0.0f,0.0f} , m_scale{1.0f, 1.0f, 1.0f}, m_moveSpeed{0.0f, 0.0f, METER(3.0f) / FPS } // 移動スピード
	, m_turnAngle(0.0f) // 旋回角度
	, m_upAngle(0.0f) // 上下角度
	, m_bTurn(false) // 左右旋回フラグ
	, m_bUpDown(false) // 上下フラグ
	, m_bBoost(false)  // 加速フラグ
	, m_bKeyPress(false)
	, m_collision{ {5.0f,5.0f,5.0f }, { 1.0f,1.0f,1.0f } } //ボックスの当たり判定情報
{
	
}

Player::~Player()
{

}

void Player::Update()
{
	// プレイヤー前進（仮）
	m_pos[2] += m_moveSpeed.z;
	// スピードが上がっていたら徐々に減速
	if (m_moveSpeed.z > METER(3.0f) / FPS)
	{
		m_moveSpeed.z -= METER(0.1f) / FPS;
	}

	// デバック
	if(1)
	if (IsKeyPress('O')) { 
		m_pos[2] = 0.0f; 
		m_moveSpeed.z = METER(3.0f) / FPS;
	}


	const float speed = METER(7.0f) / FPS;

	if (IsKeyPress('A') || IsKeyPress('D') || IsKeyPress('W') || IsKeyPress('S'))
	{ 
		/*if (!m_bBoost)
		{*/
			if (IsKeyPress('A')) // 左旋回
			{
				m_bTurn = true;
				// 移動制限まで移動
				if (m_pos[0] > METER(-15.0f)) { m_pos[0] -= speed; }
				// 旋回角度
				if (m_turnAngle < DirectX::XMConvertToRadians(25.0f))
					m_turnAngle += DirectX::XMConvertToRadians(1.0f);
				m_moveSpeed.x = -speed;
			}
			else if (IsKeyPress('D')) // 右旋回
			{
				m_bTurn = true;
				// 移動制限まで移動
				if (m_pos[0] < METER(15.0f)) { m_pos[0] += speed; }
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
				if (IsKeyPress('W') && IsKeyPress(VK_SPACE))
					if (m_pos[1] < METER(6.0f)) { m_pos[1] += speed; }

			}
			else if (IsKeyPress('S'))
			{
				m_bUpDown = true;
				if (m_upAngle < DirectX::XMConvertToRadians(25.0f))
					m_upAngle += DirectX::XMConvertToRadians(1.0f);
				if (IsKeyPress('S') && IsKeyPress(VK_CONTROL))
					if (m_pos[1] > METER(0.5f))
					{
						m_bBoost = true;
						m_pos[1] -= speed;
					}

			}

		//}
		
		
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

	m_collision.center = { m_pos[0], m_pos[1], m_pos[2] };
}

void Player::Draw()
{
	//変換行列の計算
	DirectX::XMMATRIX mat;
	
	if (m_bTurn)
	{
		DirectX::XMMATRIX Z = DirectX::XMMatrixRotationZ(m_turnAngle);
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);
		mat = S * Z * T;
	}
	else if(m_bUpDown)
	{
		DirectX::XMMATRIX X = DirectX::XMMatrixRotationX(m_upAngle);
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);
		mat = S * X * T;
	}
	else 
	{
		DirectX::XMMATRIX Z = DirectX::XMMatrixRotationZ(m_turnAngle);
		DirectX::XMMATRIX X = DirectX::XMMatrixRotationX(m_upAngle);
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_pos[0], m_pos[1], m_pos[2]);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(m_scale[0], m_scale[1], m_scale[2]);
		mat = S * X * Z * T;
	}
	
	//変換行列をGPUに渡すための前処理
	mat = DirectX::XMMatrixTranspose(mat); // 行列を転置する
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, mat);

	//描画処理
	Geometory::SetWorld(fMat);
	Geometory::DrawBox();

	#if _DEBUG
	// 当たり判定のデバッグ表示
	Collision::Draw(m_collision);
	#endif

}

void Player::SetPos(float x, float y, float z)
{
	m_pos[0] = x;
	m_pos[1] = y;
	m_pos[2] = z;

	m_collision.center.x = x;
	m_collision.center.y = y;
	m_collision.center.z = z;
}

DirectX::XMFLOAT3 Player::GetPos()
{
	DirectX::XMFLOAT3 playerPos = { m_pos[0], m_pos[1], m_pos[2] };
	return playerPos;
}

float Player::GetPosZ()
{
	return m_pos[2];
}

void Player::SetScale(float x, float y, float z)
{
	m_scale[0] = x;
	m_scale[1] = y;
	m_scale[2] = z;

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
	float maxSpeed = METER(150.0f * 1000) / (FPS * 60 * 60);//最高速度
	if (m_moveSpeed.z + z * 2 >= minSpeed)
	{
		m_moveSpeed.x += x;
		m_moveSpeed.y += y;
		m_moveSpeed.z += z;
	}

	// 最高速度を超えないようにする
	if (m_moveSpeed.z > maxSpeed)
	{
		m_moveSpeed.z = maxSpeed;
	}
}

const Collision::Box& Player::GetCollisionBox()
{
	return m_collision;
}
