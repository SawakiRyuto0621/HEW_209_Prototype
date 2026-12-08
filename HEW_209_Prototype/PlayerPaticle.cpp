#include "PlayerPaticle.h"
#include "Geometory.h"
#include "Defines.h"

PlayerParticle::PlayerParticle()
    : m_particleCount(3)
    , m_particleLength(3.0f)
    , m_particleSpeed(METER(0.1f))
    , m_sideOffset(1.5f)
    , m_particleSize(0.2f)
    , m_isActive(false)
{
    // パーティクル生成
    for (int i = 0; i < m_particleCount; ++i)
    {
        // Z方向に均等に配置
        float z = -m_particleLength
            + (m_particleLength / m_particleCount) * i;

        // 左側
        Particle left;
        left.pos = { 0.0f, 0.0f, 0.0f };
        left.side = -m_sideOffset;
        left.offsetZ = z;
        left.speed = m_particleSpeed;

        // 右側
        Particle right;
        right.pos = { 0.0f, 0.0f, 0.0f };
        right.side = m_sideOffset;
        right.offsetZ = z;
        right.speed = m_particleSpeed;

        m_particles.push_back(left);
        m_particles.push_back(right);
    }
}

PlayerParticle::~PlayerParticle()
{
    m_particles.clear();
}

void PlayerParticle::Update(
    DirectX::XMFLOAT3 playerPos,
    float turnAngle,
    float upAngle)
{
    // プレイヤーの回転に合わせる
    DirectX::XMMATRIX R =
        DirectX::XMMatrixRotationX(upAngle) *
        DirectX::XMMatrixRotationZ(turnAngle);

    for (Particle& particle : m_particles)
    {
        // Z方向に移動
        particle.offsetZ += particle.speed;

        // プレイヤーの前方まで進んだら後ろに戻す
        if (particle.offsetZ > 0.0f)
        {
            particle.offsetZ = -m_particleLength;
        }

        // プレイヤーを基準とした左右・前後の位置
        DirectX::XMVECTOR localPos =
            DirectX::XMVectorSet(
                particle.side,
                0.0f,
                particle.offsetZ,
                0.0f);

        // 回転を適用
        localPos = DirectX::XMVector3TransformNormal(
            localPos, R);

        DirectX::XMFLOAT3 offset;
        DirectX::XMStoreFloat3(&offset, localPos);

        // プレイヤーの位置に追従
        particle.pos.x = playerPos.x + offset.x;
        particle.pos.y = playerPos.y + offset.y;
        particle.pos.z = playerPos.z + offset.z;
    }
}

void PlayerParticle::Draw()
{

    // エフェクトが無効なら描画しない
    if (!m_isActive)
        return;

    for (const Particle& particle : m_particles)
    {
        DirectX::XMMATRIX S =
            DirectX::XMMatrixScaling(
                m_particleSize,
                m_particleSize,
                m_particleSize);

        DirectX::XMMATRIX T =
            DirectX::XMMatrixTranslation(
                particle.pos.x,
                particle.pos.y,
                particle.pos.z);

        DirectX::XMMATRIX mat = S * T;

        DirectX::XMFLOAT4X4 fMat;

        DirectX::XMStoreFloat4x4(
            &fMat,
            DirectX::XMMatrixTranspose(mat));

        Geometory::SetWorld(fMat);
        Geometory::DrawBox();
    }
}

void PlayerParticle::SetActive(bool active)
{
    m_isActive = active;
}