#pragma once

#include <iostream>
#include <string>
#include <vector>
#include "Tree.h"
#include "TreePair.h"
#include "StageObject.h"

using namespace std;

class StageChip
{
private:

    // マップデータの型
    using MapData = vector<vector<int>>;

    MapData m_map;
    float m_posZ = 0.0f;

    //==================================
    //==オブジェクト追加の際追加忘れず==
    // 処理を持つオブジェクト
    std::vector<Tree> m_trees;
    std::vector<TreePair> m_pairs;


    //===================================
    // 装飾オブジェクトの管理
    std::vector<StageObject> m_objects;
   
    float m_minZ = 0, m_maxZ = 0;
    bool LoadCSV(const std::string& filename, MapData& result);

public:
    enum { Rows = 10, Columns = 12 };
    static constexpr float Length() { return 60.0f; }
    static constexpr float PitchX() { return 40.0f / (Columns - 1); }

    // 失敗した場合は元のチップを保持する
    bool LoadMap(const std::string& filename, float playerWidth);
    const MapData& GetMap() const;
    bool MayHitTree(const Collision::Box& player) const
    {
        const float z = player.center.z - m_posZ;
        const float half = player.size.z * 0.5f;
        return !m_trees.empty() && z + half >= m_minZ && z - half <= m_maxZ;
    }

    // チップの初期座標を設定する
    void SetPosZ(float z);

    // チップのワールドZ座標を取得する
    float GetPosZ() const;

    // チップを前方へ再配置する
    void MoveChip(float posZ);

    //==============================================
    //===処理を持つオブジェクト取得用関数はここへ===
    // 木のデータを取得する
    const std::vector<Tree>& GetTrees() const;

    // 加速ペアを取得する（変更可能）
    std::vector<TreePair>& GetPairs();

    // 加速ペアのデータを取得する(読み取り専用）
    const std::vector<TreePair>& GetPairs() const;


    //===============================================
    // チップ内の装飾オブジェクトを取得
    const std::vector<StageObject>& GetObjects() const;

};