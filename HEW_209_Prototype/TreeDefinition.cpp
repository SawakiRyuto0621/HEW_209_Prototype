//木の種類別のパラメータ定義
#include "TreeDefinition.h"
#include "StageChip.h"
#include <array>    //コンテナ管理
#include <stdexcept> //検出可能なエラー表示

namespace
{
    const std::array<TreeDefinition, 3> g_treeDefinitions =
    {
        // スギ
        TreeDefinition {
            "Assets/Model/tree/sugi.fbx",
            { 2.0f, 1.0f, 2.0f },       // 見た目の補正倍率
            { 0.48f, 14.0f, 0.54f },    // 当たり判定のサイズ
            { 0.0f, 7.0f, 0.0f },       // 当たり判定の中心位置の補正
            true
        },

        // セコイア
         TreeDefinition{
            "Assets/Model/tree/sequoia.fbx",
            { 1.5f, 1.0f, 1.5f },                // 見た目の補正倍率
            { StageChip::PitchX(), 20.0f, 3.0f },// 当たり判定のサイズ
            { 0.0f, 10.0f, 0.0f },               // 当たり判定の中心位置の補正
            true
        },

        // トウヒ
        TreeDefinition {
            "Assets/Model/tree/another.fbx",
            { 3.0f, 2.0f, 3.0f }, // 見た目の補正倍率
            { 6.0f, 3.0f, 5.0f }, // 当たり判定のサイズ
            { 0.0f, 3.0f, 0.0f }, // 当たり判定の中心位置の補正
            false
        }
    };
}

const TreeDefinition& GetTreeDefinition(TreeType type)
{
    const int index = static_cast<int>(type) - 1;

    if (index < 0 ||
        index >= static_cast<int>(
            g_treeDefinitions.size()))
    {
        throw std::out_of_range("Invalid TreeType" ); // 引数が有効範囲外の場合のエラー
    }

    return g_treeDefinitions[index];
}