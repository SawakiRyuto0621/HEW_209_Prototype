// 木の加速用設定
#pragma once

// 木の隙間加速に関する共通設定
namespace TreeBoostConfig
{
    // 最小隙間の倍率
    constexpr float MinGapRatio = 1.2f;

    // 最大隙間の倍率
    constexpr float MaxGapRatio = 2.5f;

    // 位置補正時の目標隙間の倍率
    constexpr float TargetGapRatio = 2.0f;

    // 木の前後方向のずれの最大値
    constexpr float MaxZDifference = 0.1f;

    // 加速エリアの高さ
    constexpr float AreaHeight = 10.0f;

    // 加速エリアの奥行き
    constexpr float AreaDepth = 2.0f;
}