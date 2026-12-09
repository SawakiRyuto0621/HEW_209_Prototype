#include "TreeWind.h"
#include "Geometory.h"
#include "Defines.h"
#include <cmath>


// コンストラクタ
TreeWind::TreeWind( float x, float y, float z,float width, float length)
{
    Initialize(x, y, z, width, length);
}

// 初期化処理

void TreeWind::Initialize( float x, float y, float z, float width, float length)
{
    // チップ内の発生座標を設定
    m_pos = { x, y, z };

    // 風の範囲を設定
    m_width = width;
    m_length = length;

    // パーティクルを初期化
    CreateParticles();
}

// パーティクルの生成
void TreeWind::CreateParticles()
{
    for (int i = 0; i < ParticleCount; ++i)
    {
        Particle& particle = m_particles[i];

        // 木と木の中心
        particle.pos.x = m_pos.x;

        // 高さにばらつきを持たせる
        particle.pos.y =
            m_pos.y + (i % 3) * 0.2f;

        // Z方向に等間隔で配置
        particle.pos.z =
            m_pos.z +
            (m_length / ParticleCount) * i;

        // 移動速度
        particle.speed = METER(0.1f);
    }
}

// 更新処理
void TreeWind::Update()
{
    // 未初期化・無効な範囲の場合は処理しない
    if (m_length <= 0.0f)
    {
        return;
    }

    for (Particle& particle : m_particles)
    {
        // Z方向に移動
        particle.pos.z += particle.speed;

        // 範囲を超えたら開始位置に戻す
        if (particle.pos.z >= m_pos.z + m_length)
        {
            particle.pos.z =
                m_pos.z + std::fmod(
                    particle.pos.z - m_pos.z,
                    m_length
                );
        }
    }
}

// 描画処理
void TreeWind::Draw(float chipZ) const
{
    // 未初期化の場合は描画しない
    if (m_length <= 0.0f)
    {
        return;
    }

    // パーティクルの大きさ
    const DirectX::XMMATRIX S =
        DirectX::XMMatrixScaling(
            0.2f, 0.2f, 0.2f
        );

    for (const Particle& particle : m_particles)
    {
        // チップ内座標からワールド座標に変換
        const DirectX::XMMATRIX T =
            DirectX::XMMatrixTranslation(
                particle.pos.x,
                particle.pos.y,
                particle.pos.z + chipZ
            );

        // ワールド行列を生成
        const DirectX::XMMATRIX mat =
            DirectX::XMMatrixTranspose(S * T);

        DirectX::XMFLOAT4X4 fMat;

        DirectX::XMStoreFloat4x4(&fMat, mat);

        Geometory::SetWorld(fMat);
        Geometory::DrawBox();
    }
}

// リセット処理
void TreeWind::Reset()
{
    // 未初期化の場合は処理しない
    if (m_length <= 0.0f)
    {
        return;
    }

    // 粒子を初期位置に戻す
    CreateParticles();
}