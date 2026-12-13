#include "StageChip.h" 
#include "TreeDefinition.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <utility>

namespace
{
    // CSVのオブジェクトID一覧
    // オブジェクト追加の際は数字を追加して
    // 装飾用のオブジェクトはStageObject.hにモデルを記載
    enum Cell 
    {   Empty = 0,       // 何もなし
        Cedar = 1,       // スギ
        Sequoia = 2,     // セコイア
        Spruce = 3,      // トウヒ
   
        Gate = 9         // 加速用隙間
        //8まできたら10～追加していって
    };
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


// マップの読み込み・オブジェクトの生成
bool StageChip::LoadMap(
    const std::string& filename,
    float playerWidth)
{
    // CSVの一時保存
    MapData data;

    // プレイヤー幅・CSV・マップサイズの確認
    if (!(playerWidth > 0) ||
        !LoadCSV(filename, data) ||
        data.size() != Rows ||
        data.front().size() != Columns)
    {
        return false;
    }

    // 木の一時保存
    std::vector<Tree> trees;

    // 装飾オブジェクトの一時保存
    std::vector<StageObject> objects;

    // 加速ペアの一時保存
    std::vector<TreePair> pairs;

    // 木の配列容量を事前に確保
    trees.reserve(Rows * Columns);

    // 木の当たり判定の最小・最大Z座標
    float minZ = Length();
    float maxZ = 0.0f;

    //==================================================
    // マップの行方向の処理
    //==================================================
    for (int r = 0; r < Rows; ++r)
    {
        // CSVの上側がステージの奥になるように計算
        const float z =
            (Rows - r) * Length() / Rows;

        // 1行分の木の配列番号
        int index[Columns];

        //==============================================
        // オブジェクトの生成
        //==============================================
        for (int c = 0; c < Columns; ++c)
        {
            // 初期状態では木が存在しない
            index[c] = -1;

            // マップの中央をX座標の0とする
            const float x =
                (c - (Columns - 1) * 0.5f) * PitchX();

            // CSVのオブジェクトIDを取得
            const int id = data[r][c];

            switch (id)
            {
                // 空白・加速通路
                case Empty:
                case Gate:
                break;

                //==========================================
                // 木の生成
                //==========================================
                case Cedar:
                case Sequoia:
                case Spruce:
                {
                // CSVのIDから木の種類を取得
                const TreeType type =
                    id == Cedar ? TreeType::Cedar :
                    id == Sequoia ? TreeType::Sequoia :
                    TreeType::Spruce;

                // 木の配列番号を保存
                index[c] =
                    static_cast<int>(trees.size());

                // 木を生成
                trees.emplace_back(
                    type,
                    DirectX::XMFLOAT3{ x, 0.0f, z }
                );

                // 横方向にスギが隣り合っている場合
                if (id == Cedar && c > 0 && data[r][c - 1] == Cedar)
                {
                    // 間に追加するスギの本数
                    constexpr int extraTrees = 2;

                    // 木同士の間隔を均等に分割
                    const float step = PitchX() / (extraTrees + 1);

                    // 隣り合うスギの間に木を生成
                    for (int k = 1; k <= extraTrees; ++k)
                    {
                        trees.emplace_back ( 
                            TreeType::Cedar, DirectX::XMFLOAT3{
                                x - PitchX() + step * k,
                                0.0f,
                                z
                            }
                        );
                    }
                }

                // 生成した木の当たり判定を取得
                const auto box =
                    trees.back().GetCollisionBox(0.0f);

                // 当たり判定の最小Z座標を更新
                minZ = (std::min)(
                    minZ,
                    box.center.z - box.size.z * 0.5f
                    );

                // 当たり判定の最大Z座標を更新
                maxZ = (std::max)(
                    maxZ,
                    box.center.z + box.size.z * 0.5f
                    );

                break;

                }

                //==========================================
                // 装飾オブジェクトの生成
                //==========================================
                default:
                {
                    // 装飾オブジェクトの設定番号
                    std::size_t indexInTable;

                    // CSVのIDに対応する設定を検索
                    if (!StageDecor::FindIndex(id, indexInTable))
                    {
                         // 未登録のIDの場合は読み込み失敗
                         return false;
                     }

                    // 装飾オブジェクトの設定を取得
                    std::size_t count;

                    const auto& def =
                        StageDecor::Definitions(count)
                        [indexInTable];

                     // 高さ補正を反映して生成
                     objects.push_back(  StageObject{indexInTable, { x, def.offsetY, z } } );
                     break;
                }

            } 
        }

        //==============================================
        // 加速ペアの生成
        // 1行分のオブジェクト生成完了後に実行
        //==============================================
        for (int c = 0; c < Columns; ++c)
        {
            // 加速通路以外は処理しない
            if (data[r][c] != Gate)
            {
                continue;
            }

            // 左右に木が存在するか確認
            if (c == 0 ||
                c == Columns - 1 ||
                index[c - 1] < 0 ||
                index[c + 1] < 0)
            {
                return false;
            }

            // 加速ペアの情報
            TreePair pair{};

            // 加速通路の左右の木を取得
            auto& left = trees[index[c - 1]];
            auto& right = trees[index[c + 1]];

            // 左右の木がスギか判定
            const bool leftCedar =
                left.GetType() == TreeType::Cedar;

            const bool rightCedar =
                right.GetType() == TreeType::Cedar;

            // 片方でもスギの場合は間隔を調整
            if (leftCedar || rightCedar)
            {
                // 左右の木の座標を取得
                auto leftPos = left.GetLocalPos();
                auto rightPos = right.GetLocalPos();

                // 加速通路の中心座標
                const float centerX =
                    (leftPos.x + rightPos.x) * 0.5f;

                // 加速通路の幅の半分
                constexpr float halfGap = 1.5f;

                // 左側の木の半径
                const float leftHalf =
                    leftCedar
                    ? 0.5f
                    : left.GetCollisionBox(0.0f).size.x * 0.5f;

                // 右側の木の半径
                const float rightHalf =
                    rightCedar
                    ? 0.5f
                    : right.GetCollisionBox(0.0f).size.x * 0.5f;

                // 木の太さを考慮して配置
                leftPos.x = centerX - halfGap - leftHalf;
                rightPos.x = centerX + halfGap + rightHalf;

                // 座標と当たり判定を更新
                left.SetLocalPos(leftPos);
                right.SetLocalPos(rightPos);
            }

            // 左右の木から加速エリアを生成
            if (!TryCreateTreePair(
                trees[index[c - 1]],
                trees[index[c + 1]],
                playerWidth,
                pair))
            {
                return false;
            }

            // 加速ペアを登録
            pairs.push_back(std::move(pair));

            // 同じ木の二重登録を防止
            index[c + 1] = -1;

        } 
    } 
    //==================================================
    // 全オブジェクトの生成完了後にデータを保存
    //==================================================

    // マップデータを保存
    m_map = std::move(data);

    // 木のデータを保存
    m_trees = std::move(trees);

    // 装飾オブジェクトのデータを保存
    m_objects = std::move(objects);

    // 加速ペアのデータを保存
    m_pairs = std::move(pairs);

    // 当たり判定の範囲を保存
    m_minZ = minZ;
    m_maxZ = maxZ;

    // すべての読み込みと生成に成功
    return true;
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

//================================================
// データ取得はここへ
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

// チップ内の装飾オブジェクトを取得する
const std::vector<StageObject>& StageChip::GetObjects() const
{
    return m_objects;
}


//==========================================================