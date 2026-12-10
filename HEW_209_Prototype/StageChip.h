#pragma once

#include <iostream>
#include <string>
#include <vector>
#include "Tree.h"
#include "TreePair.h"
#include "Stone.h"
using namespace std;

class StageChip
{
private:

    // マップデータの型
    using MapData = vector<vector<int>>;

    // 木の種類を指定するマップ
    // 0 : なし
    // 1 : スギ
    // 2 : セコイア
    // 3 : トウヒ
    MapData m_map;

    // ペアIDを指定するマップ
    // 0 : 単体配置
    // 1以上 : ペアID
    MapData m_pairMap;

    // 石の配置を指定するマップ
    // 0 : なし
    // 1 : 石（RockA）
    MapData m_stoneMap;

    // チップのワールドZ座標
    float m_posZ = 0.0f;

    // チップ内の木のデータ
    std::vector<Tree> m_trees;

    // 有効な加速エリア
    std::vector<TreePair> m_pairs;

    // チップ内の石のデータ
    std::vector<Stone> m_stones;

    // マップの各マスに対応する木の配列番号
    // -1 : 木が存在しない
    MapData m_treeIndices;

    // CSV読み込みの共通処理
    bool LoadCSV(const std::string& filename, MapData& result);

    // ペア間の距離を補正する
    bool AdjustPairPosition(Tree& treeA, Tree& treeB, float playerWidth);

    // 他の木が加速エリアを
    // 塞いでいないか確認する
    bool IsPairBlocked(const TreePair& pair, int indexA, int indexB) const;

public:
    // コンストラクタ
    StageChip();

    // デストラクタ
    ~StageChip();

    // 木の種類CSVを読み込む
    bool LoadMap(const string& filename);

    // ペアIDのCSVを読み込む
    bool LoadPairMap(const string& filename);

    // 石の配置CSVを読み込む
    bool LoadStoneMap(const string& filename);

    // マップデータを取得する
    const MapData& GetMap() const;

    // マップから木を生成する
    void BuildTrees();

    // 有効な加速ペアを生成する
    void BuildPairs(float playerWidth);

    // マップから石を生成する
    void BuildStones();

    // チップの初期座標を設定する
    void SetPosZ(float z);

    // チップのワールドZ座標を取得する
    float GetPosZ() const;

    // チップを前方へ再配置する
    void MoveChip(float posZ);

    // 木のデータを取得する
    const std::vector<Tree>& GetTrees() const;

    // 加速ペアを取得する（変更可能）
    std::vector<TreePair>& GetPairs();

    // 加速ペアのデータを取得する(読み取り専用）
    const std::vector<TreePair>& GetPairs() const;

    // 石のデータを取得する
    const std::vector<Stone>& GetStones() const;

};