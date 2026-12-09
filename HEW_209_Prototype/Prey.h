//獲物
#pragma once
#include "Model.h"
#include "Camera.h"
#include "Player.h"

class Prey
{
private:
	float m_pos[3];
	float m_scale[3];

	Model* m_pModel;
	//Camera* m_pCamera;
	Player* m_pPlayer;
private:
	bool m_bAppear; // 獲物の出現フラグ
	bool m_bEscapeEnd;

public:
	Prey();
	~Prey();
	void Update();
	void Draw();

	void SetPos(Player* player);
	void SetScale(float x, float y, float z);
public:
	void PreyAppearFlag(); // 獲物の出現フラグ
	void PreyAppear(); // 獲物の出現処理
	void Escape(float targetZ); // 獲物が逃げる演出
};