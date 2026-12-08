#include "TreePair.h"
#include "Tree.h"
#include "TreeDefinition.h"
#include "TreeBoostConfig.h"

#include <algorithm>
#include <cmath>

bool TryCreateTreePair(
    const Tree& treeA,
    const Tree& treeB,
    float playerWidth,
    TreePair& result)
{
    // ペア対象外の木を除外
    if (!GetTreeDefinition(treeA.GetType()).canPair ||
        !GetTreeDefinition(treeB.GetType()).canPair)
    {
        return false;
    }

    if (playerWidth <= 0.0f)
    {
        return false;
    }

    auto leftBox = treeA.GetCollisionBox(0.0f);
    auto rightBox = treeB.GetCollisionBox(0.0f);

    // 左右を整える
    if (leftBox.center.x > rightBox.center.x)
    {
        std::swap(leftBox, rightBox);
    }

    // 前後に離れた木は対象外
    if (std::abs(leftBox.center.z -
        rightBox.center.z)
        > TreeBoostConfig::MaxZDifference)
    {
        return false;
    }

    // 左右の木の内側
    const float minX =
        leftBox.center.x +
        leftBox.size.x * 0.5f;

    const float maxX =
        rightBox.center.x -
        rightBox.size.x * 0.5f;

    const float gap = maxX - minX;

    const float minGap =
        playerWidth * TreeBoostConfig::MinGapRatio;

    const float maxGap =
        playerWidth * TreeBoostConfig::MaxGapRatio;

    // 隙間の制限
    if (gap < minGap || gap > maxGap)
    {
        return false;
    }

    // 両方の木が存在する高さの範囲
    const float minY = (std::max)(
        leftBox.center.y - leftBox.size.y * 0.5f,
        rightBox.center.y - rightBox.size.y * 0.5f
        );

    const float maxY = (std::min)(
        leftBox.center.y + leftBox.size.y * 0.5f,
        rightBox.center.y + rightBox.size.y * 0.5f
        );

    const float height = (std::min)(
        maxY - minY,
        TreeBoostConfig::AreaHeight
        );

    if (height <= 0.0f)
    {
        return false;
    }

    // 加速エリア生成
    result = {};

    result.boostArea.center = {
        (minX + maxX) * 0.5f,
        minY + height * 0.5f,
        (leftBox.center.z + rightBox.center.z)
            * 0.5f
    };

    result.boostArea.size = {
        gap,
        height,
        TreeBoostConfig::AreaDepth
    };

    result.boostArea.rotationZ = 0.0f;
    result.used = false;

    return true;
}