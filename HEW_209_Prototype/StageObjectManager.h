#pragma once
#include <memory>
#include <vector>
#include "Model.h"
#include "StageObject.h"

class StageChip;

class StageObjectManager
{
    // 設定表と同じ順番。サイズ違いの装飾も同じFBXを共有できる。
    std::vector<std::shared_ptr<Model>> m_models;
    void DrawObject(const StageObject& object, float chipZ);
public:
    bool Initialize();
    void Release() { m_models.clear(); }
    void Draw(const std::vector<StageChip*>& chips);
};
