#pragma once
#include <DirectXMath.h>

// マップデータに対応する石の種類
enum class StoneType : int
{
    None = 0,
    RockA = 1
};

// 種類ごとの共通パラメータ
struct StoneDefinition
{
    const char* modelPath;
    DirectX::XMFLOAT3 scale;
};

// 種類に対応するパラメータを取得
const StoneDefinition& GetStoneDefinition(
    StoneType type
);