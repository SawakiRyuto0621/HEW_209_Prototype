#include "StoneManager.h"
#include "StoneDefinition.h"
#include "StageChip.h"
#include "ShaderList.h"

#include <utility>

bool StoneManager::Initialize()
{
    bool loaded = true;

    for (const auto& model : m_models)
    {
        if (!model)
        {
            loaded = false;
            break;
        }
    }

    if (loaded)
    {
        return true;
    }

    decltype(m_models) models{};

    for (int i = 0; i < TypeCount; ++i)
    {
        const StoneType type =
            static_cast<StoneType>(i + 1);

        const auto& def =
            GetStoneDefinition(type);

        models[i] = std::make_unique<Model>();

        if (!models[i]->Load(
            def.modelPath,
            1.0f,
            Model::None))
        {
            MessageBoxA(
                nullptr,
                def.modelPath,
                "Stone Model Load Error",
                MB_OK
            );
            return false;
        }

        models[i]->SetVertexShader(
            ShaderList::GetVS(ShaderList::VS_WORLD)
        );

        models[i]->SetPixelShader(
            ShaderList::GetPS(ShaderList::PS_LAMBERT)
        );
    }

    m_models = std::move(models);

    return true;
}

void StoneManager::Release()
{
    for (auto& model : m_models)
    {
        model.reset();
    }
}

void StoneManager::Draw(
    const std::vector<StageChip*>& chips)
{
    for (const auto* chip : chips)
    {
        if (!chip)
        {
            continue;
        }

        const float chipZ = chip->GetPosZ();

        for (const auto& stone : chip->GetStones())
        {
            DrawStone(stone, chipZ);
        }
    }
}

void StoneManager::DrawStone(
    const Stone& stone,
    float chipZ)
{
    const int index =
        static_cast<int>(stone.GetType()) - 1;

    if (index < 0 || index >= TypeCount)
    {
        return;
    }

    Model* model = m_models[index].get();

    if (!model)
    {
        return;
    }

    const auto& def =
        GetStoneDefinition(stone.GetType());

    const auto pos = stone.GetWorldPos(chipZ);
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