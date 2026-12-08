#include "TreeDefinition.h"
#include <array>
#include <stdexcept>

namespace
{
    const std::array<TreeDefinition, 3> g_treeDefinitions =
    {
        // スギ
        TreeDefinition {
            "Assets/Model/tree_forest.fbx",
            { 2.8f, 2.8f, 2.8f },
            { 1.4f, 14.0f, 1.4f },
            { 0.0f, 7.0f, 0.0f },
            true
        },

        // セコイア
         TreeDefinition{
            "Assets/Model/tree_forest.fbx",
            { 4.0f, 4.0f, 4.0f },
            { 3.0f, 20.0f, 3.0f },
            { 0.0f, 10.0f, 0.0f },
            true
        },

        // トウヒ
        TreeDefinition {
            "Assets/Model/tree_forest.fbx",
            { 3.5f, 2.0f, 3.5f },
            { 6.0f, 6.0f, 5.0f },
            { 0.0f, 3.0f, 0.0f },
            false
        }
    };
}

const TreeDefinition& GetTreeDefinition(
    TreeType type)
{
    const int index =
        static_cast<int>(type) - 1;

    if (index < 0 ||
        index >= static_cast<int>(
            g_treeDefinitions.size()))
    {
        throw std::out_of_range(
            "Invalid TreeType"
        );
    }

    return g_treeDefinitions[index];
}