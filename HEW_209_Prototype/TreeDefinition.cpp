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
            { 2.8f, 2.8f, 2.8f },
            { StageChip::PitchX(), 14.0f, 1.4f },
            { 0.0f, 7.0f, 0.0f },
            true
        },

        // セコイア
         TreeDefinition{
            "Assets/Model/tree/sequoia.fbx",
            { 4.0f, 4.0f, 4.0f },
            { StageChip::PitchX(), 20.0f, 3.0f },
            { 0.0f, 10.0f, 0.0f },
            true
        },

        // トウヒ
        TreeDefinition {
            "Assets/Model/tree/another.fbx",
            { 3.5f, 2.0f, 3.5f },
            { 6.0f, 6.0f, 5.0f },
            { 0.0f, 3.0f, 0.0f },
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