#pragma once
#include <DirectXMath.h>
#include <cstddef>

// 当たり判定を持たない装飾の共通設定。
// 装飾用のオブジェクトは個別のcpp/hの作成不要
// 
// 0～3 は空白・木、9 は加速通路のため予約済み。
struct StageObjectDefinition
{
    int csvID;
    const char* modelPath;
    DirectX::XMFLOAT3 scale;
    float offsetY;
};

namespace StageDecor
{
    // IDは連番でなくてもよい。同じパスのモデルは共有する。
    inline const StageObjectDefinition* Definitions(std::size_t& count)
    {
        //=================================================
        // 新しい装飾はここに1行追加する
        static const StageObjectDefinition table[] = {
            // CSV番号、FBX、拡大率、地面からの高さ補正
            { 4, "Assets/Model/rocksA_forest.fbx", {0.5f, 0.5f, 0.5f}, 0.25f },
        //例{ 5, "Assets/Model/rocksA_forest.fbx", {0.25f, 0.25f, 0.25f}, 0.125f },
        

        //=================================================
        };
        count = sizeof(table) / sizeof(table[0]);
        return table;
    }

    // CSVの読み込み時だけ検索する。未登録のIDは拒否する。
    inline bool FindIndex(int id, std::size_t& index)
    {
        std::size_t count;
        const auto* defs = Definitions(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            if (defs[i].csvID == id)
            {
                index = i;
                return true;
            }
        }
        return false;
    }
}

// 各配置は設定表の添字とチップ内の位置だけを持つ。
struct StageObject
{
    std::size_t definitionIndex;
    DirectX::XMFLOAT3 localPos;

    DirectX::XMFLOAT3 GetWorldPos(float chipZ) const
    {
        auto pos = localPos;
        pos.z += chipZ;
        return pos;
    }
};
