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
    const char* modelPath;

    DirectX::XMFLOAT3 scale;
    DirectX::XMFLOAT3 collisionSize;
    DirectX::XMFLOAT3 collisionOffset;

    bool canPair;
};

// 種類に対応するパラメータを取得
const TreeDefinition& GetTreeDefinition(
    TreeType type
);