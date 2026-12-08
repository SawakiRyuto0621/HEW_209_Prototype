#pragma once
#ifndef __PLAYERPARTICLE_H__
#define __PLAYERPARTICLE_H__

#include <vector>
#include <DirectXMath.h>

class PlayerParticle
{
private:
    struct Particle
    {
        DirectX::XMFLOAT3 pos;
        float side;     // 左右の位置
        float offsetZ;  // プレイヤーからのZ方向の距離
        float speed;    // 移動速度
    };

    std::vector<Particle> m_particles;

    // 調整用の設定
    int m_particleCount;
    float m_particleLength;
    float m_particleSpeed;
    float m_sideOffset;
    float m_particleSize;

    // エフェクト表示状態
    bool m_isActive;

public:
    PlayerParticle();
    ~PlayerParticle();

    void Update(
        DirectX::XMFLOAT3 playerPos,
        float turnAngle,
        float upAngle);

    void Draw();

    // 表示状態の変更
    void SetActive(bool active);
};

#endif