#pragma once

#include <vector>
#include <DirectXMath.h>

class TreeWind
{
private:
    // 風パーティクルの情報
    struct Particle
    {
        DirectX::XMFLOAT3 pos;
        float speed;
    };

    // パーティクル管理
    std::vector<Particle> m_particles;

    // 風の中心位置
    DirectX::XMFLOAT3 m_pos;

    // 風の幅
    float m_width;

    // 風の移動距離
    float m_length;

public:
    TreeWind(float x, float y, float z,
        float width, float length);

    ~TreeWind();

    void Update();
    void Draw();

    void CreateParticles();
};