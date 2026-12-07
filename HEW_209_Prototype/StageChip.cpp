#include "StageChip.h"  
#include <fstream> // ファイル読み込み
#include <sstream> // 文字列を分解・解析
#include <windows.h>

StageChip::StageChip()
	:m_posZ(0.0f)
{
}

StageChip::~StageChip()
{
	m_tree.clear();
}

bool StageChip::LoadMap(const string& filename)
{
	ifstream file(filename); // ファイルを読み込むための処理

	if (!file.is_open()) // ファイルが開けなかった時の処理
	{
		MessageBox(NULL, "CSVファイルが開けませんでした", "エラー", MB_OK);
		return false;
	}

	map.clear();  // 読み込んだマップデータを消す処理
	string line;  // CSV(Excel)の一行分を保存

	while (getline(file, line)) // 一行ずつ読み込む
	{
		stringstream ss(line); // カンマ区切りで数字を取り出せれる（例 line = "0,0,1,0,0")
		string value; // 分割した数字を一時的に保存する
		vector<int> row; // 一行分の数字を保存する配列

		while (getline(ss, value, ',')) // カンマで数字を分割する（例 １回目"0" ２回目"1" ３回目"2"...
		{                               // 数字ではなく文字列
			// UTF-8 BOMを除去
			if (value.size() >= 3 &&
				static_cast<unsigned char>(value[0]) == 0xEF &&
				static_cast<unsigned char>(value[1]) == 0xBB &&
				static_cast<unsigned char>(value[2]) == 0xBF)
			{
				value.erase(0, 3);
    	    }

			row.push_back(stoi(value)); // 配列の最後に数字を追加する
			                            // stoi(value)…文字列を整数に変換
	    }

	    if (!row.empty())
	    {
			map.push_back(row); // 一行分のデータをマップに追加
		}
   }

	return !map.empty();
}

const vector<vector<int>>& StageChip::GetMap() const
{
	return map;
}

void StageChip::SetPosZ(float z)
{
	m_posZ = z;
}

float StageChip::GetPosZ()
{
	return m_posZ;
}

void StageChip::AddTree(Tree* tree)
{
	if (tree != nullptr)
	{
		m_tree.push_back(tree); // 配列の最後に追加
	}
}

void StageChip::MoveChip(float posZ)
{
	float moveZ = posZ - m_posZ;

	m_posZ = posZ;

	for (Tree* tree : m_tree)
	{
		if (tree == nullptr)
		{
			continue;
		}

		// 木の現在位置取得
		DirectX::XMFLOAT3 pos = tree->GetPos();

		// Z座標だけ変更
		tree->SetPos(pos.x, pos.y, pos.z + moveZ);
	}
}
