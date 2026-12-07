#pragma once

#include <iostream>
#include <string>
#include <vector>
#include "Tree.h"
using namespace std;

class StageChip
{
private:
	// CSVマップデータ
	vector<vector<int>> map;
	float m_posZ; // チップの開始Z座標
	vector<Tree*> m_tree; // 配置されてる木
public:
	StageChip();
	~StageChip();
	// CSVを読み込む
	bool LoadMap(const string& filename);
	// マップデータを取得
	const vector<vector<int>>& GetMap() const;

	// チップの開始Z座標
	void SetPosZ(float z);
	float GetPosZ();
	// 木をチップに登録
	void AddTree(Tree* tree);
	// チップを移動
	void MoveChip(float posZ);
};