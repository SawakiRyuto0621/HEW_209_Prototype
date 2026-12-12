#include "CameraPlayer.h"
#include "Player.h"
#include "Input.h"
#include "Defines.h"


CameraPlayer::CameraPlayer()
    : m_radXZ(0.0f), m_radY(0.0f), m_radius(8.0f)
    , m_bEscapeFlag(false), m_bCatchFlag(false)
	, m_pPlayer(nullptr), m_pPrey(nullptr)
{
}

CameraPlayer::~CameraPlayer()
{
}

void CameraPlayer::Update()
{
    if (m_bEscapeFlag)
        return;

    if (m_bCatchFlag)
        return;
    // プレイヤーの位置を注視点として設定 
    m_look = m_pPlayer->GetPos();

    //キー入力に応じたカメラの回転処理
    // 回り込みの処理
    constexpr float rotate = DirectX::XMConvertToRadians(90.0f / FPS);
    //if (IsKeyPress('W')) { m_radY += rotate; } // radY+
    //if (IsKeyPress('S')) { m_radY -= rotate; } // radY-
    //if (IsKeyPress('A')) { m_radXZ -= rotate; } // radXZ-
    //if (IsKeyPress('D')) { m_radXZ += rotate; } // radXZ+

    //メンバー変数の値に基づいて回り込むカメラの計算
        //  カメラ位置の計算
    const int CameraHeight = 3.0f;
    m_pos.x = cos(m_radY) * -sin(m_radXZ) * m_radius + m_look.x;
    m_pos.y = sin(m_radY) * m_radius + m_look.y + CameraHeight;
    m_pos.z = cos(m_radY) * -cos(m_radXZ) * m_radius + m_look.z;
}

void CameraPlayer::SetPlayer(Player* player)
{
    m_pPlayer = player;
}

void CameraPlayer::SetEscapeCamera(float bushZ)
{
    m_bEscapeFlag = true;

    // 茂み近くを見る
    m_look.x = 0.0f;
    m_look.y = 2.0f;
    m_look.z = bushZ - 35.0f;

    // 茂み近くでカメラ固定
    m_pos.x = 10.0f;
    m_pos.y = 10.0f;
    m_pos.z = bushZ + 6.0f;
}

void CameraPlayer::SetCatchCamera(float playerZ)
{
   // m_bEscapeFlag = true;
    m_bCatchFlag = true;
    // プレイヤーと獲物の位置を見る
    m_look.x = 0.0f;
    m_look.y = 2.0f;
    m_look.z = playerZ;

    // 横から見るカメラ位置
    m_pos.x = 15.0f;
    m_pos.y = 5.0f;
    m_pos.z = playerZ;
}