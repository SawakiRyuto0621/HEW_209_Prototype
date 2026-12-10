#pragma once
#include "Texture.h"
#include <DirectXMath.h>

class WindArea
{
private:
	float m_pos[3];
	float m_scale[3];
	//float m_fSpeed[3];
	//float m_fAccelerateWithPlayer;
	bool m_bWindReborn; // Reborn状態
	bool m_bDirectionRight;
	int m_nStrength; // 強度
	Texture* m_pWindTex;				//風の２Dエフェクト
	DirectX::XMFLOAT3 m_WindEffectPos;		//風の２Dエフェクト位置


public:
	WindArea(float posZ,bool directionRight, float width, int strength);
	~WindArea();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	float GetPosX(); // X座標の取得
	float GetPosZ(); // Z座標の取得
	void SetScale(float x, float y, float z);
	void SetWindReborn(bool b); // Reborn状態の設定

};