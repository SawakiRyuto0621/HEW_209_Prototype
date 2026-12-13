#pragma once
#include "DirectX.h"

class WindWave;
class WindArea;

class Wind
{
private:
	float m_pos[3];
	float m_scale[3];
	float m_fWindWidth; // Z座標の幅
	bool m_bDirectionRight; // 右向きか
	int m_nStrength;
	bool m_bReborn; // Reborn状態
	WindWave* m_pWindWave;
	WindArea* m_pWindArea;

public:
	Wind(bool directionRight, int strength, float posZ); // 右向きか、強度, 生成時Z座標
	~Wind();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	float GetPosX(); // X座標の取得
	float GetPosZ(); // Z座標の取得
	float GetWidth(); // Z座標の幅の取得
	void SetScale(float x, float y, float z);
	bool GetWindDirectIonRight(); // 右向きか取得
	bool bIsReborn(); // Reborn状態の取得
	void SetWindReborn(bool b); // Reborn状態の設定
	void SetDirectionRight(bool b);
	void SetStrength(int strength);
	void SetPosZ(float posZ);
};