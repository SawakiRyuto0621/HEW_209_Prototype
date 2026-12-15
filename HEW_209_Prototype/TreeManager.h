// 木の管理クラス
// モデルの共有・描画・衝突判定・隙間加速を管理

#pragma once

#include <array>
#include <memory>
#include <vector>

#include "Model.h"
#include "Tree.h"
#include "TreePair.h"
#include "TreeWind.h"

// 前方宣言
class StageChip;
class TreeManager

{
private:

    // 木の種類数
    static constexpr int TypeCount = 3;

    // 各モデルのローカル座標系で測った根元、全高、表示倍率
    struct TreeGeometry
    {
        float x, y, z;
        float height;
        float scale;
    };
    std::array<TreeGeometry, TypeCount> m_geometry{};

    static bool CalculateGeometry(Model& model, float targetHeight, TreeGeometry& result);

    std::unique_ptr<PixelShader> m_treePS;
    // スギとトウヒは同じ2枚を共有。セコイア用に残り2枚を保持
    std::array<std::unique_ptr<Texture>, 4> m_treeColors{};

    // 種類ごとの共有モデル
    // 0 : スギ
    // 1 : セコイア
    // 2 : トウヒ
    std::array<
        std::unique_ptr<Model>,
        TypeCount
    > m_models;

    // 木1本分の描画処理
    void DrawTree(
        const Tree& tree,
        float chipZ
    );

public:

    // コンストラクタ
    TreeManager() = default;

    // デストラクタ
    // unique_ptrによってモデルは自動的に解放される
    ~TreeManager() = default;

    // 木の共有モデルを読み込む
    bool Initialize();

    // 木の共有モデルを解放する
    void Release();

    void UpdateWind( const std::vector<StageChip*>& chips,float playerZ);

    void DrawWind(const std::vector<StageChip*>& chips, float playerZ);

    // StageChipに配置されている木を描画する
    void Draw(const std::vector<StageChip*>& chips, float playerZ);

    // プレイヤーと木の衝突判定
    bool CheckCollision(
        const std::vector<StageChip*>& chips,
        const Collision::Box& playerBox
    );

    // 木の隙間を通過したか判定する
    bool CheckBoost(
        const std::vector<StageChip*>& chips,
        const DirectX::XMFLOAT3& prevPos,
        const DirectX::XMFLOAT3& currentPos,
        const DirectX::XMFLOAT3& playerHalfSize
    );
};