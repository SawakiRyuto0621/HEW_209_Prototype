#pragma once

#include "Collision.h"
#include "TreeWind.h"

// 前方宣言
class Tree;

// 木の隙間加速エリア
struct TreePair
{
    // 加速判定エリア
    Collision::Box boostArea{};

    // 加速済みフラグ
    bool used = false;

    // 風のパーティクル
    TreeWind wind;

    // チップ再利用時の初期化
    void Reset()
    {
        // 再び加速できるようにする
        used = false;

        // パーティクルの位置を戻す
        wind.Reset();
    }
};

// 有効な加速エリアを生成する
bool TryCreateTreePair(
    const Tree& treeA,
    const Tree& treeB,
    float playerWidth,
    TreePair& result
);

