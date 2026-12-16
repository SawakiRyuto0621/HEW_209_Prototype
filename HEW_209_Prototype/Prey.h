//獲物
#pragma once
#include "Model.h"
#include "Camera.h"
#include "Player.h"
#include "Collision.h"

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
	bool m_bEscapeEnd; // 逃走が終わったか
	bool m_bCatchStart;
	bool m_bCatch;
	float m_fSpeedRate;
	bool m_bCatchFly;       // 捕獲後に飛び去るか
	float m_catchFlyTimer;  // 飛び去り開始までの時間
	Collision::Box m_collision;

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
	void Catch(float playerY, float playerZ);  // 捕獲時の演出
	bool IsCatch();
	const Collision::Box& GetCollisionBox();  //Box当たり判定
	bool GetPreyAppearFlag(); // 獲物出現フラグを取得
	DirectX::XMFLOAT3 GetPos() const;
};