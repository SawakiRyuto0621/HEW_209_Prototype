#include "TreeWind.h"
#include "Geometory.h"
#include "Defines.h"

TreeWind::TreeWind(
    float x, float y, float z,
    float width, float length)
    : m_pos{ x, y, z }
    , m_width(width)
    , m_length(length)
{
    CreateParticles();
}

TreeWind::~TreeWind()
{
    m_particles.clear();
}

void TreeWind::CreateParticles()
{
    // 風の粒子を生成
    for (int i = 0; i < 5; ++i)
    {
        Particle particle;

        // X方向は木と木の中心
        particle.pos.x = m_pos.x;

        // Y方向は少しずつ高さを変える
        particle.pos.y = m_pos.y
            + (i % 3) * 0.2f;

        // Z方向に並べる
        particle.pos.z = m_pos.z
            + (m_length / 5.0f) * i;
        // 移動速度
        particle.speed = METER(0.1f);

        m_particles.push_back(particle);
    }
}

void TreeWind::Update()
{
    for (Particle& particle : m_particles)
    {
        // Z方向に移動
        particle.pos.z += particle.speed;

        // 一定距離進んだら最初に戻す
        if (particle.pos.z > m_pos.z + m_length)
        {
            particle.pos.z = m_pos.z;
        }
    }
}

void TreeWind::Draw()
{
    for (const Particle& particle : m_particles)
    {
        // 拡大・縮小
        DirectX::XMMATRIX S =
            DirectX::XMMatrixScaling(
                0.2f, 0.2f, 0.2f);

        // 座標移動
        DirectX::XMMATRIX T =
            DirectX::XMMatrixTranslation(
                particle.pos.x,
                particle.pos.y,
                particle.pos.z);

        DirectX::XMMATRIX mat = S * T;

        mat = DirectX::XMMatrixTranspose(mat);

        DirectX::XMFLOAT4X4 fMat;
        DirectX::XMStoreFloat4x4(&fMat, mat);

        Geometory::SetWorld(fMat);
        Geometory::DrawBox();
    }
}