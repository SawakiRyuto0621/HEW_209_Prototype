#pragma once
#include "Model.h"

class Stone
{
private:
	float m_pos[3];
	float m_scale[3];

	Model* m_pModel;


public:
	Stone();
	~Stone();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	void SetScale(float x, float y, float z);
	DirectX::XMFLOAT3 GetPos();

	// 指定された座標リストから複数個のStoneを生成する
	static void CreateStones(
		std::vector<Stone*>& stones,
		const std::vector<DirectX::XMFLOAT3>& posList);

};