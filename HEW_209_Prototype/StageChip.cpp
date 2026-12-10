#include "StageChip.h" 
#include "TreeDefinition.h"
#include "TreeBoostConfig.h"
#include "Defines.h"
#include <fstream> // ファイル読み込み
#include <sstream> // 文字列を分解・解析
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
	// マップ1マス分のサイズ
	const float CellSize = METER(10.0f);

	// マップ手前側の配置補正
	const float StartOffsetZ = METER(10.0f);

	// 木が存在しないマスの配列番号
	constexpr int InvalidTreeIndex = -1;

	// ペア候補の情報
	struct PairCandidate
	{
		int treeIndex;
		int row;
		int col;
	};
}

StageChip::StageChip()
	:m_posZ(0.0f)
{
}

StageChip::~StageChip()
{
	m_trees.clear();
	m_pairs.clear();
	m_treeIndices.clear();
    m_stones.clear();
}


// CSVファイルの共通読み込み処理
bool StageChip::LoadCSV(const std::string& filename,MapData& result)
{
    // CSVファイルを開く
    std::ifstream file(filename);

    // ファイルが存在しない場合
    if (!file.is_open())
    {
        return false;
    }

    // 読み込み途中で失敗した場合に備え、
    // 一時的な配列に保存する
    MapData data;

    std::string line;

    // CSVを1行ずつ読み込む
    while (std::getline(file, line))
    {
        // UTF-8のBOMを除去する
        if (line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF)
        {
            line.erase(0, 3);
        }

        // 空行は読み込み失敗として扱う
        if (line.empty())
        {
            return false;
        }

        // 末尾に空のセルがある場合は失敗
        if (line.back() == ',')
        {
            return false;
        }

        std::stringstream ss(line);
        std::string cell;

        std::vector<int> row;

        // カンマ区切りでセルを読み込む
        while (std::getline(ss, cell, ','))
        {
            try
            {
                // 文字列を整数に変換する
                size_t readCount = 0;

                const int value =
                    std::stoi(cell, &readCount);

                // 数字以外の文字が含まれていないか
                // 確認する（末尾の空白は許可）
                if (cell.find_first_not_of(
                    " \t\r",
                    readCount) != std::string::npos)
                {
                    return false;
                }

                // 負の番号は使用しない
                if (value < 0)
                {
                    return false;
                }

                // 行データに追加
                row.push_back(value);
            }
            catch (...)
            {
                // 数値への変換に失敗
                return false;
            }
        }

        // 空の行は許可しない
        if (row.empty())
        {
            return false;
        }

        // 全行の列数が一致しているか確認
        if (!data.empty() &&
            row.size() != data.front().size())
        {
            return false;
        }

        // マップデータに行を追加
        data.push_back(std::move(row));
    }

    // 読み込みエラーまたは空のCSV
    if (file.bad() || data.empty())
    {
        return false;
    }

    // 読み込みに成功したデータを保存
    result = std::move(data);

    return true;
}

// 木の種類を指定するCSVの読み込み
bool StageChip::LoadMap(const std::string& filename)
{
    MapData data;

    // CSV読み込み
    if (!LoadCSV(filename, data))
    {
        return false;
    }

    // マップ番号が正しいか確認
    for (const auto& row : data)
    {
        for (const int value : row)
        {
            // 現在使用する番号は0～3
            if (value < 0 || value > 3)
            {
                return false;
            }
        }
    }

    // マップデータを保存
    m_map = std::move(data);

    // 古い配置データを破棄する
    m_pairMap.clear();
    m_trees.clear();
    m_pairs.clear();
    m_treeIndices.clear();

    return true;
}

// ペアIDを指定するCSVの読み込み
bool StageChip::LoadPairMap(const std::string& filename)
{
    MapData data;

    // 木の種類CSVが未読み込みの場合
    if (m_map.empty())
    {
        return false;
    }

    // ペアCSVを読み込む
    if (!LoadCSV(filename, data))
    {
        return false;
    }

    // マップの行数が一致しているか
    if (data.size() != m_map.size())
    {
        return false;
    }

    // マップの列数が一致しているか
    for (size_t row = 0;
        row < m_map.size();
        ++row)
    {
        if (data[row].size() != m_map[row].size())
        {
            return false;
        }
    }

    // ペアマップを保存
    m_pairMap = std::move(data);

    // 古い加速エリアを破棄する
    m_pairs.clear();

    return true;
}

bool StageChip::LoadStoneMap(const string& filename)
{
    MapData data;

    // CSV読み込み
    if (!LoadCSV(filename, data))
    {
        return false;
    }

    // マップ番号が正しいか確認（0:なし, 1:石）
    for (const auto& row : data)
    {
        for (const int value : row)
        {
            if (value < 0 || value > 1)
            {
                return false;
            }
        }
    }

    // 石マップデータを保存
    m_stoneMap = std::move(data);

    // 古い配置データを破棄する
    m_stones.clear();

    return true;
}

// マップデータから木を生成する
void StageChip::BuildTrees()
{
    // 古い配置データを破棄する
    m_trees.clear();
    m_pairs.clear();
    m_treeIndices.clear();

    // マップの行数
    const int rowCount = static_cast<int>(m_map.size());

    // 配列の確保
    // 生成する木の本数
    size_t treeCount = 0;

    // 木の本数を事前に数える
    for (const auto& row : m_map)
    {
        for (const int mapID : row)
        {
            if (mapID >= 1 && mapID <= 3)
            {
                ++treeCount;
            }
        }
    }

    // 必要な容量を事前に確保する
    // 木の追加時のメモリ再確保を防ぐ
    m_trees.reserve(treeCount);

    // マップと木の配列番号の対応表
    m_treeIndices.resize(rowCount);

    // 木の生成
    for (int row = 0; row < rowCount; ++row)
    {
        // 現在の行の列数
        const int colCount = static_cast<int>(m_map[row].size());

        // 初期状態は木が存在しない
        m_treeIndices[row].assign(colCount,InvalidTreeIndex);

        for (int col = 0; col < colCount; ++col)
        {
            // マップ番号を取得
            const int mapID = m_map[row][col];

            // 木以外の番号は処理しない
            if (mapID < 1 || mapID > 3)
            {
                continue;
            }

            // マップ番号を木の種類に変換
            const TreeType type =static_cast<TreeType>(mapID);

            // X座標：マップの中央を0とする
            const float posX =(col - (colCount - 1) / 2.0f) * CellSize;

            // Y座標：地面を基準とする
            const float posY = 0.0f;

            // Z座標：Excelの上側が奥
            // チップ座標は加算しない
            const float posZ =(rowCount - 1 - row) * CellSize+ StartOffsetZ;

            // チップ内の相対座標
            const DirectX::XMFLOAT3 localPos = {posX,posY, posZ };

            // 生成する木の配列番号
            const int treeIndex = static_cast<int>(m_trees.size());

            // 木を配列に直接生成する
            m_trees.emplace_back(type,localPos);

            // マップのマスと木の配列番号を対応させる
            m_treeIndices[row][col] = treeIndex;
        }
    }
}

// ペア間の距離を補正する
bool StageChip::AdjustPairPosition(Tree& treeA, Tree& treeB,float playerWidth)
{
    // 不正なプレイヤー幅
    if (playerWidth <= 0.0f)
    {
        return false;
    }

    // 左右の木を取得
    Tree* leftTree = &treeA;
    Tree* rightTree = &treeB;

    // X座標が小さい木を左側にする
    if (leftTree->GetCollisionBox(0.0f).center.x >
        rightTree->GetCollisionBox(0.0f).center.x)
    {
        std::swap(leftTree, rightTree);
    }

    // 左右の木の当たり判定
    const auto leftBox = leftTree->GetCollisionBox(0.0f);
    const auto rightBox = rightTree->GetCollisionBox(0.0f);

    // 前後に離れている木は補正しない
    if (std::abs(leftBox.center.z - rightBox.center.z)> 
        TreeBoostConfig::MaxZDifference)
    {
        return false;
    }

    // 左右の木の判定幅の半分
    const float leftHalf =leftBox.size.x * 0.5f;
    const float rightHalf = rightBox.size.x * 0.5f;

    // 現在の隙間
    const float currentGap =(rightBox.center.x - rightHalf) - (leftBox.center.x + leftHalf);

    // 許可する隙間の範囲
    const float minGap = playerWidth * TreeBoostConfig::MinGapRatio;
    const float maxGap =playerWidth * TreeBoostConfig::MaxGapRatio;

    // 既に適切な隙間なら補正しない
    if (currentGap >= minGap && currentGap <= maxGap)
    {
        return true;
    }

    // 目標となる隙間
    const float targetGap = playerWidth * TreeBoostConfig::TargetGapRatio;

    // 目標値が許可範囲外なら失敗
    if (targetGap < minGap || targetGap > maxGap)
    {
        return false;
    }

    // 現在の隙間の中央座標
    const float centerX = ((leftBox.center.x + leftHalf) + 
                           (rightBox.center.x - rightHalf)) * 0.5f;

    // 補正後の左側の判定中心
    const float targetLeftX =  centerX - targetGap * 0.5f - leftHalf;

    // 補正後の右側の判定中心
    const float targetRightX = centerX + targetGap * 0.5f + rightHalf;

    // 現在の木の相対座標を取得
    auto leftPos = leftTree->GetLocalPos();
    auto rightPos = rightTree->GetLocalPos();

    // 判定中心の移動量を木の座標に反映
    leftPos.x += targetLeftX - leftBox.center.x;
    rightPos.x += targetRightX - rightBox.center.x;

    // 木の座標と当たり判定を更新
    leftTree->SetLocalPos(leftPos);
    rightTree->SetLocalPos(rightPos);

    return true;
}

// 他の木がペアの隙間を塞いでいないか
bool StageChip::IsPairBlocked(const TreePair& pair,int indexA,int indexB) const
{
    // 加速エリアを取得
    const auto& area = pair.boostArea;

    // ペアを構成する木の当たり判定
    const auto boxA =m_trees[indexA].GetCollisionBox(0.0f);
    const auto boxB =m_trees[indexB].GetCollisionBox(0.0f);

    // AABB同士の重なり判定
    const auto overlaps =[](const Collision::Box& a, const Collision::Box& b)
        {
            const bool overlapX =std::abs(a.center.x - b.center.x) < (a.size.x + b.size.x) * 0.5f;
            const bool overlapY =std::abs(a.center.y - b.center.y) < (a.size.y + b.size.y) * 0.5f;
            const bool overlapZ = std::abs(a.center.z - b.center.z) < (a.size.z + b.size.z) * 0.5f;

            return overlapX && overlapY && overlapZ;
        };

    // チップ内の木を確認
    for (int i = 0; i < static_cast<int>(m_trees.size());++i)
    {
        // ペアを構成する木自身は除外
        if (i == indexA || i == indexB)
        {
            continue;
        }

        // 他の木の当たり判定を取得
        const auto box = m_trees[i].GetCollisionBox(0.0f);

        // 加速エリアが塞がれている場合
        if (overlaps(area, box))
        {
            return true;
        }

        // 位置補正した木が他の木と
        // 重なっている場合
        if (overlaps(boxA, box) || overlaps(boxB, box))
        {
            return true;
        }
    }

    // 隙間を塞いでいる木は存在しない
    return false;
}

// 加速ペアを生成する
void StageChip::BuildPairs(float playerWidth)
{
    // 木の配置を元のマップ座標に戻す
    // 再実行時に前回の位置補正が残るのを防ぐ
    BuildTrees();

    // ペアCSVが存在しない場合
    if (m_pairMap.empty())
    {
        return;
    }

    // プレイヤー幅が不正な場合
    if (playerWidth <= 0.0f)
    {
        return;
    }

    // ペア候補の登録
    // ペアIDごとに木の候補を管理する
    std::unordered_map<int, std::vector<PairCandidate> > candidates;

    // 無効なペアIDを記録する
    std::unordered_map<int, bool> invalidPairs;

    // ペアCSVを順番に確認
    for (int row = 0;row < static_cast<int>(m_pairMap.size());++row)
    {
        for (int col = 0;col < static_cast<int>(m_pairMap[row].size());++col)
        {
            // ペアIDを取得
            const int pairID =m_pairMap[row][col];

            // 0は単体配置
            if (pairID <= 0)
            {
                continue;
            }

            // 木の配列番号を取得
            const int treeIndex = m_treeIndices[row][col];

            // 木が存在しないマス
            if (treeIndex == InvalidTreeIndex)
            {
                invalidPairs[pairID] = true;
                continue;
            }

            // 木の種類を取得
            const auto type =m_trees[treeIndex].GetType();

            // 種類ごとの設定を取得
            const auto& def =GetTreeDefinition(type);

            // トウヒなどのペア対象外の木
            if (!def.canPair)
            {
                invalidPairs[pairID] = true;
                continue;
            }

            // ペア候補として登録する
            candidates[pairID].push_back({treeIndex,row, col});
        }
    }

    // ペアIDを処理順に並べる
    // unordered_mapの処理順は保証されないため、
    // ペアIDの小さい順に生成する
    std::vector<int> pairIDs;

    pairIDs.reserve(candidates.size());

    for (const auto& entry : candidates)
    {
        pairIDs.push_back(entry.first);
    }

    std::sort(pairIDs.begin(), pairIDs.end() );

    // ペア配列の容量を事前確保
    m_pairs.reserve(pairIDs.size());

    // ペアの生成
    for (const int pairID : pairIDs)
    {
        // 無効なペアIDは処理しない
        if (invalidPairs.find(pairID)
            != invalidPairs.end())
        {
            continue;
        }

        // 同じIDの木を取得
        const auto& group = candidates.at(pairID);

        // ペアは必ず2本で構成する
        if (group.size() != 2)
        {
            continue;
        }

        const auto& candidateA = group[0];
        const auto& candidateB = group[1];

        // 同じ行に配置されているか
        if (candidateA.row != candidateB.row)
        {
            continue;
        }

        // 隣接するマスに配置されているか
        if (std::abs(
            candidateA.col - candidateB.col) != 1)
        {
            continue;
        }

        // 木の配列番号を取得
        const int indexA = candidateA.treeIndex;

        const int indexB = candidateB.treeIndex;

        // ペアを構成する木を取得
        Tree& treeA = m_trees[indexA];
        Tree& treeB = m_trees[indexB];

        // 補正に失敗した場合に備えて
        // 元の座標を保存する
        const auto oldPosA = treeA.GetLocalPos();

        const auto oldPosB = treeB.GetLocalPos();

        // ペア間の距離を補正
        if (!AdjustPairPosition(treeA, treeB, playerWidth))
        {
            continue;
        }

        // 加速エリアを生成
        TreePair pair{};

        if (!TryCreateTreePair(treeA, treeB, playerWidth, pair))
        {
            // 生成失敗時は座標を元に戻す
            treeA.SetLocalPos(oldPosA);
            treeB.SetLocalPos(oldPosB);

            continue;
        }

        // 他の木との重なりを確認
        if (IsPairBlocked( pair, indexA, indexB))
        {
            // 隙間が塞がれている場合は
            // 座標を元に戻す
            treeA.SetLocalPos(oldPosA);
            treeB.SetLocalPos(oldPosB);

            continue;
        }

        // 生成済みの加速エリアを確認
        bool blocksExistingPair = false;

        // 補正後の木の当たり判定
        const auto boxA = treeA.GetCollisionBox(0.0f);

        const auto boxB = treeB.GetCollisionBox(0.0f);

        // 既存の加速エリアを塞がないか確認
        for (const auto& existing : m_pairs)
        {
            if (Collision::Hit( existing.boostArea, boxA).isHit ||
                Collision::Hit(existing.boostArea, boxB).isHit)
            {
                blocksExistingPair = true;
                break;
            }
        }

        if (blocksExistingPair)
        {
            treeA.SetLocalPos(oldPosA);
            treeB.SetLocalPos(oldPosB);

            continue;
        }

        // 有効な加速ペアを登録
        m_pairs.push_back(pair);
    }

    // ペア候補の配列は関数終了時に
    // 自動的に破棄される
}

void StageChip::BuildStones()
{
    // 古い配置データを破棄する
    m_stones.clear();

    // マップの行数
    const int rowCount =
        static_cast<int>(m_stoneMap.size());

    // 生成する石の数を事前に数える
    size_t stoneCount = 0;

    for (const auto& row : m_stoneMap)
    {
        for (const int mapID : row)
        {
            if (mapID == 1)
            {
                ++stoneCount;
            }
        }
    }

    // 必要な容量を事前に確保する
    m_stones.reserve(stoneCount);

    // 石の生成
    for (int row = 0; row < rowCount; ++row)
    {
        // 現在の行の列数
        const int colCount =
            static_cast<int>(m_stoneMap[row].size());

        for (int col = 0; col < colCount; ++col)
        {
            // マップ番号を取得
            const int mapID = m_stoneMap[row][col];

            // 石以外の番号は処理しない
            if (mapID != 1)
            {
                continue;
            }

            // マップ番号を石の種類に変換
            const StoneType type =
                static_cast<StoneType>(mapID);

            // X座標：マップの中央を0とする
            const float posX =
                (col - (colCount - 1) / 2.0f) * CellSize;

            // Y座標：地面を基準とする
            const float posY = 0.25f;

            // Z座標：Excelの上側が奥
            // チップ座標は加算しない
            const float posZ =
                (rowCount - 1 - row) * CellSize + StartOffsetZ;

            // チップ内の相対座標
            const DirectX::XMFLOAT3 localPos =
            { posX, posY, posZ };

            // 石を配列に直接生成する
            m_stones.emplace_back(type, localPos);
        }
    }
}

// チップの初期座標を設定する
void StageChip::SetPosZ(float z)
{
    m_posZ = z;
}

// チップのワールドZ座標を取得する
float StageChip::GetPosZ() const
{
    return m_posZ;
}

// マップチップを前方に再配置する
void StageChip::MoveChip(float posZ)
{
    // 同じ座標の場合は処理しない
    if (m_posZ == posZ)
    {
        return;
    }

    // チップのワールド座標を変更する
    m_posZ = posZ;

    // チップを再利用するため、
    // 加速済み状態をリセットする
    for (auto& pair : m_pairs)
    {
        pair.Reset();
    }
}

// マップデータを取得する
const StageChip::MapData& StageChip::GetMap() const
{
    return m_map;
}
// チップ内の木を取得する
const std::vector<Tree>& StageChip::GetTrees() const
{
    return m_trees;
}

// 加速ペアを取得する
// 加速済みフラグなどを更新するときに使用する
std::vector<TreePair>& StageChip::GetPairs()
{
    return m_pairs;
}
// 描画やデバッグ表示などで使用
const std::vector<TreePair>&StageChip::GetPairs() const
{
    return m_pairs;
}

const std::vector<Stone>& StageChip::GetStones() const
{
    return m_stones;
}

