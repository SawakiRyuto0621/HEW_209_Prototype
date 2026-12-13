//木の種類別のパラメータ取得
#pragma once

#include <DirectXMath.h>

// マップデータに対応する木の種類
enum class TreeType : int
{
    None = 0,
    Cedar = 1, // スギ
    Sequoia = 2, // セコイア
    Spruce = 3  // トウヒ
};

// 種類ごとの共通パラメータ
struct TreeDefinition
{
    const char* modelPath;  // モデル名

    DirectX::XMFLOAT3 scale;            // 自動計算後のモデルの補正倍率（横幅・高さ・奥行き）
    DirectX::XMFLOAT3 collisionSize;    // 当たり判定のサイズ
    DirectX::XMFLOAT3 collisionOffset;  // 当たり判定の中心位置の補正

    bool canPair;   //ペアか判定
};

// 種類に対応するパラメータを取得
const TreeDefinition& GetTreeDefinition(TreeType type);