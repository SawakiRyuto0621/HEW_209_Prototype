#include "StoneDefinition.h"
#include <array>
#include <stdexcept>

namespace
{
    const std::array<StoneDefinition, 1> g_stoneDefinitions =
    {
        // RockA
        StoneDefinition {
            "Assets/Model/rocksA_forest.fbx",
            { 0.5f, 0.5f, 0.5f }
        }
    };
}

const StoneDefinition& GetStoneDefinition(
    StoneType type)
{
    const int index =
        static_cast<int>(type) - 1;

    if (index < 0 ||
        index >= static_cast<int>(
            g_stoneDefinitions.size()))
    {
        throw std::out_of_range(
            "Invalid StoneType"
        );
    }

    return g_stoneDefinitions[index];
}