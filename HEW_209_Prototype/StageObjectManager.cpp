#include "StageObjectManager.h"
#include "StageChip.h"
#include "ShaderList.h"
#include <string>
#include <unordered_map>
#include <unordered_set>

bool StageObjectManager::Initialize()
{
    if (!m_models.empty()) return true;
    std::size_t count;
    const auto* defs = StageDecor::Definitions(count);
    std::vector<std::shared_ptr<Model>> models;
    models.reserve(count);
    std::unordered_set<int> ids;
    std::unordered_map<std::string, std::shared_ptr<Model>> cache;

    for (std::size_t i = 0; i < count; ++i)
    {
        const auto& def = defs[i];
        // 予約番号やIDの重複を検出する
        if (def.csvID < 4 || def.csvID == 9 || !ids.insert(def.csvID).second ||
            !def.modelPath || !*def.modelPath)
            return false;

        auto& model = cache[def.modelPath];
        if (!model)
        {
            model = std::make_shared<Model>();
            if (!model->Load(def.modelPath, 1.0f, Model::None))
            {
                MessageBoxA(nullptr, def.modelPath, "Decoration load error", MB_OK);
                return false;
            }
            model->SetVertexShader(ShaderList::GetVS(ShaderList::VS_WORLD));
            model->SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT));
        }
        models.push_back(model);
    }
    m_models.swap(models);
    return true;
}

void StageObjectManager::Draw(const std::vector<StageChip*>& chips)
{
    for (const auto* chip : chips)
    {
        if (!chip) continue;
        const float chipZ = chip->GetPosZ();
        for (const auto& object : chip->GetObjects())
            DrawObject(object, chipZ);
    }
}

void StageObjectManager::DrawObject(const StageObject& object, float chipZ)
{
    const auto index = object.definitionIndex;
    if (index >= m_models.size()) return;
    Model* model = m_models[index].get();
    std::size_t count;
    const auto& def = StageDecor::Definitions(count)[index];
    const auto pos = object.GetWorldPos(chipZ);
    const auto& scale = def.scale;

    DirectX::XMMATRIX S =
        DirectX::XMMatrixScaling(
            scale.x,
            scale.y,
            scale.z
        );

    DirectX::XMMATRIX T =
        DirectX::XMMatrixTranslation(
            pos.x,
            pos.y,
            pos.z
        );

    DirectX::XMMATRIX mat = S * T;

    mat = DirectX::XMMatrixTranspose(mat);

    DirectX::XMFLOAT4X4 fMat;
    DirectX::XMStoreFloat4x4(&fMat, mat);
    ShaderList::SetWorld(fMat);

    const auto meshCount = model->GetMeshNum();

    for (unsigned int i = 0; i < meshCount; ++i)
    {
        const Model::Mesh* mesh = model->GetMesh(i);
        if (!mesh)
        {
            continue;
        }

        const Model::Material* material =
            model->GetMaterial(mesh->materialID);
        if (!material)
        {
            continue;
        }

        ShaderList::SetMaterial(*material);
        model->Draw(i);
    }
}