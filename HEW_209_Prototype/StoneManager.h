#pragma once
#include <array>
#include <memory>
#include <vector>

#include "Model.h"
#include "Stone.h"

class StageChip;

class StoneManager
{
private:
    static constexpr int TypeCount = 1;

    std::array<
        std::unique_ptr<Model>,
        TypeCount
    > m_models;

    void DrawStone(
        const Stone& stone,
        float chipZ
    );

public:
    StoneManager() = default;
    ~StoneManager() = default;

    bool Initialize();
    void Release();

    void Draw(
        const std::vector<StageChip*>& chips
    );
};