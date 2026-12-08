//–Ø
#pragma once
#include "Model.h"
#include "Collision.h"

//‘O•ûéŒ¾
class TreeWind;

class Tree
{
private:
	float m_pos[3];
	float m_scale[3];

	Model* m_pModel;
	Collision::Box m_collision;
	TreeWind* m_pTreeWind;


public:
	Tree();
	~Tree();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	void SetScale(float x, float y, float z);
	DirectX::XMFLOAT3 GetPos();
	// –Ø‚ğƒyƒA‚Å¶¬‚·‚é
	static void CreateTreePair(std::vector<Tree*>& tree,float z, float strating,float distance);
	
	//“–‚½‚è”»’è‚Ìæ“¾
	const Collision::Box& GetCollisionBox();
    float GetScale();
};