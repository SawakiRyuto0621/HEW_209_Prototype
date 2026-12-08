#pragma once

#include "Collision.h"

// 前方宣言
class Tree;

// 木の隙間加速エリア
struct TreePair
{
    // チップ内の相対座標で管理する
    Collision::Box boostArea{};

    // 加速済みフラグ
    bool used = false;

    // チップ再利用時に初期化する
    void Reset()
    {
        used = false;
    }
};

// 有効な加速エリアを生成する
bool TryCreateTreePair(
    const Tree& treeA,
    const Tree& treeB,
    float playerWidth,
    TreePair& result
);