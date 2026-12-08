#pragma once

#include <DirectXMath.h>
#include <array>

class TreeWind
{
public:

    // パーティクルの最大数
    static constexpr int ParticleCount = 5;

    // デフォルトコンストラクタ
    TreeWind() = default;

    // 座標を指定して生成するコンストラクタ
    TreeWind(
        float x,
        float y,
        float z,
        float width,
        float length
    );

    // デストラクタ
    ~TreeWind() = default;

    // パーティクルの初期化
    void Initialize(float x, float y,float z, float width, float length );

    // 更新処理
    void Update();

    // 描画処理
    void Draw(float chipZ) const;

    // パーティクルの位置をリセット
    void Reset();

private:

    // パーティクル情報
    struct Particle
    {
        DirectX::XMFLOAT3 pos{};
        float speed = 0.0f;
    };

    // パーティクルの生成
    void CreateParticles();

    // チップ内の相対座標
    DirectX::XMFLOAT3 m_pos{};

    // 風の横幅
    float m_width = 0.0f;

    // 風の奥行き
    float m_length = 0.0f;

    // パーティクルの固定長配列
    std::array<Particle, ParticleCount> m_particles{};
};