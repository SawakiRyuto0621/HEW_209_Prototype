#pragma once

#include <iostream>
#include <string>
#include <vector>
using namespace std;

class StageChip
{
private:
	// マップデータ
	vector<vector<int>> map;
	float m_posZ;
public:
	StageChip();
	~StageChip();
	// CSVを読み込む
	bool LoadMap(const string& filename);

	const vector<vector<int>>& GetMap() const;

	// チップの開始Z座標
	void SetPosZ(float z);
	float GetPosZ();
};