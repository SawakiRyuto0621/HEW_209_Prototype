#include "CameraPlayer.h"
#include "Player.h"
#include "Input.h"
#include "Defines.h"
#include "Prey.h"


CameraPlayer::CameraPlayer()
    : m_radXZ(0.0f), m_radY(0.0f), m_radius(8.0f)
    , m_bEscapeFlag(false), m_bCatchFlag(false)
	, m_pPlayer(nullptr), m_pPrey(nullptr)
    , m_bEscapeCameraMove(false), m_escapeTargetZ(0.0f), m_escapeStartZ(0.0f)
    , m_fCatchStartZ(0.0f), m_catchCameraPhase(0), m_catchCenter(0.0f, 0.0f, 0.0f)
    , m_catchStartAngle(0.0f), m_catchTargetAngle(0.0f), m_catchTimer(0.0f)
    , m_catchStartY(0.0f), m_catchTargetY(0.0f), m_catchFixedLook(0.0f, 0.0f, 0.0f)
    , m_catchStartPos(0.0f, 0.0f, 0.0f), m_catchStartLook(0.0f, 0.0f, 0.0f), m_catchMoveTimer(0.0f)
    , m_bPreyFocus(false), m_fPreyFocusTimer(0.0f), m_fPreyFocusAmount(0.0f)
{
}

CameraPlayer::~CameraPlayer()
{
}


void CameraPlayer::Update()
{
    // --------------------------------
    // 逃走カメラ
    // --------------------------------
    if (m_bEscapeFlag)
    {
        if (m_bEscapeCameraMove)
        {
            float speed = METER(10.0f) / FPS;

            if (m_pos.z < m_escapeTargetZ)
            {
                m_pos.z += speed;

                if (m_pos.z >= m_escapeTargetZ)
                {
                    m_pos.z = m_escapeTargetZ;
                    m_bEscapeCameraMove = false;
                }
            }
            else
            {
                m_bEscapeCameraMove = false;
            }
        }

        m_look.x = 0.0f;
        m_look.y = 2.0f;
        m_look.z = m_escapeTargetZ + 22.0f;

        return;
    }

    // 捕獲カメラ
    if (m_bCatchFlag)
    {
        DirectX::XMFLOAT3 playerPos = m_pPlayer->GetPos();
      
        if (m_catchCameraPhase == 1)  //徐々に斜め後ろへ移動
        {
            // 移動にかける時間
            const float moveTime = 1.0f;

            m_catchMoveTimer += 1.0f / FPS;

            float t = m_catchMoveTimer / moveTime;

            if (t > 1.0f)
                t = 1.0f;

            // なめらかに移動する補間
            float ease = t * t * (3.0f - 2.0f * t);

            // 目標カメラ位置
            DirectX::XMFLOAT3 targetPos;
            targetPos.x = playerPos.x + METER(7.0f);
            targetPos.y = playerPos.y + METER(4.0f);
            targetPos.z = playerPos.z - METER(9.0f);

            // 目標注視点
            DirectX::XMFLOAT3 targetLook;
            targetLook.x = playerPos.x;
            targetLook.y = playerPos.y + METER(1.0f);
            targetLook.z = playerPos.z;

            // カメラ位置を補間
            m_pos.x = m_catchStartPos.x +
                (targetPos.x - m_catchStartPos.x) * ease;

            m_pos.y = m_catchStartPos.y +
                (targetPos.y - m_catchStartPos.y) * ease;

            m_pos.z = m_catchStartPos.z +
                (targetPos.z - m_catchStartPos.z) * ease;

            // 注視点も補間
            m_look.x = m_catchStartLook.x +
                (targetLook.x - m_catchStartLook.x) * ease;

            m_look.y = m_catchStartLook.y +
                (targetLook.y - m_catchStartLook.y) * ease;

            m_look.z = m_catchStartLook.z +
                (targetLook.z - m_catchStartLook.z) * ease;

            // カメラ移動完了
            if (t >= 1.0f)
            {
                m_catchCameraPhase = 2;
            }
        }

       
        else if (m_catchCameraPhase == 2) // プレイヤーをを斜め後ろにから追従
        {
            m_pos.x = playerPos.x + METER(7.0f);
            m_pos.y = playerPos.y + METER(4.0f);
            m_pos.z = playerPos.z - METER(9.0f);

            m_look.x = playerPos.x;
            m_look.y = playerPos.y + METER(1.0f);
            m_look.z = playerPos.z;

            // 木の高さまで到達したらカメラを固定
            if (playerPos.y >= m_catchTargetY)
            {
                m_catchFixedLook = m_look;
                m_catchCameraPhase = 3;
            }
        }
        else if (m_catchCameraPhase == 3)
        {
            // カメラ固定
        }

        return;
    }

    if (!m_pPlayer)
        return;

    DirectX::XMFLOAT3 playerPos = m_pPlayer->GetPos();

    m_look = playerPos;

    float targetRadius = 8.0f;

    // 獲物に注目する演出
    if (m_bPreyFocus && m_pPrey)
    {
        m_fPreyFocusTimer += 1.0f / FPS;

        // 0.7秒経過したら演出終了
        if (m_fPreyFocusTimer >= 1.5f)
        {
            m_bPreyFocus = false;
            m_fPreyFocusTimer = 0.0f;
        }
    }

    // 注目する割合を滑らかに変更
    float targetFocus = m_bPreyFocus ? 1.0f : 0.0f;

    m_fPreyFocusAmount +=
        (targetFocus - m_fPreyFocusAmount) * 0.04f;

    if (m_pPrey)
    {
        DirectX::XMFLOAT3 preyPos = m_pPrey->GetPos();

        // プレイヤーから獲物側へ注目位置を移動
        m_look.x += (preyPos.x - playerPos.x)
            * m_fPreyFocusAmount * 0.5f;

        m_look.y += (preyPos.y - playerPos.y)
            * m_fPreyFocusAmount * 0.5f;

        m_look.z += (preyPos.z - playerPos.z)
            * m_fPreyFocusAmount * 0.5f;

        // 獲物との距離に応じてカメラを後ろへ下げる
        float distanceZ = abs(preyPos.z - playerPos.z);

        targetRadius = 8.0f + distanceZ * 0.5f
            * m_fPreyFocusAmount;
    }

  /*  float cameraSpeed = m_bPreyFocus ? 0.04f : 0.12f;

    m_radius += (targetRadius - m_radius) * cameraSpeed;*/
    m_radius += (targetRadius - m_radius) * 0.08f;

    const float CameraHeight = 3.0f;

    m_pos.x = cos(m_radY) * -sin(m_radXZ) * m_radius + m_look.x;
    m_pos.y = sin(m_radY) * m_radius + m_look.y + CameraHeight;
    m_pos.z = cos(m_radY) * -cos(m_radXZ) * m_radius + m_look.z;
   
   // // 通常カメラ
   // if (!m_pPlayer)
   //     return;

   // DirectX::XMFLOAT3 playerPos = m_pPlayer->GetPos();

   // // 通常の注視点
   // m_look = playerPos;

   // // 獲物注目演出
   // float targetRadius = 8.0f;

   // if (m_bPreyFocus)
   // {
   //     m_fPreyFocusTimer += 1.0f / FPS;

   //     // 0.7秒で注目演出を終了
   //     if (m_fPreyFocusTimer >= 2.7f)
   //     {
   //         m_bPreyFocus = false;
   //         m_fPreyFocusTimer = 0.0f;
   //     }
   //     else
   //     {
   //         // 注視点を少し前方へ
   //         m_look.z += METER(4.0f);

   //         // カメラを少しズーム
   //         targetRadius = 8.0f;
   //     }
   // }

   // // カメラ距離を滑らかに変化させる
   // m_radius += (targetRadius - m_radius) * 0.08f;

   //// m_look = m_pPlayer->GetPos();

   // const float CameraHeight = 3.0f;

   // m_pos.x = cos(m_radY) * -sin(m_radXZ) * m_radius + m_look.x;
   // m_pos.y = sin(m_radY) * m_radius + m_look.y + CameraHeight;
   // m_pos.z = cos(m_radY) * -cos(m_radXZ) * m_radius + m_look.z;
}


void CameraPlayer::SetPlayer(Player* player)
{
    m_pPlayer = player;
}

void CameraPlayer::SetPrey(Prey* prey)
{
    m_pPrey = prey;
}

void CameraPlayer::SetEscapeCamera(float bushZ)
{
    m_bEscapeFlag = true;
    m_bEscapeCameraMove = true;

    // 現在のカメラ位置を保存
    m_escapeStartZ = m_pos.z;

    // カメラの停止位置
    m_escapeTargetZ = bushZ - 28.0f;

    // 茂み方向を見る
    m_look.x = 0.0f;
    m_look.y = 2.0f;
    m_look.z = bushZ + 10.0f;
}

void CameraPlayer::SetCatchCamera(float playerZ)
{
    if (!m_pPlayer)
        return;

    m_bCatchFlag = true;

    // カメラ移動演出開始
    m_catchCameraPhase = 1;
    m_catchMoveTimer = 0.0f;

    // 現在のカメラ位置を保存
    m_catchStartPos = m_pos;
    m_catchStartLook = m_look;

    DirectX::XMFLOAT3 playerPos = m_pPlayer->GetPos();

    // カメラを固定する高さ
    m_catchTargetY = playerPos.y + METER(16.0f);
}

void CameraPlayer::StartPreyFocus()
{
    m_bPreyFocus = true;
    m_fPreyFocusTimer = 0.0f;

}