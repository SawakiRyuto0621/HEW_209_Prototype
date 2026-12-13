#pragma once
#include <float.h>

constexpr int WindParticlesNum = 15; // パーティクルの数

class WindParticles;

class WindWave
{
private:
	float m_pos[3];
	float m_scale[3];
	//float m_speed[3];
	bool m_bDirectionRight; // 右向きか
	int m_nStrength;
	bool m_bReborn; // Reborn状態
	WindParticles* m_pWindParticles[WindParticlesNum]; // ***** パーティクルを作成した *****

public:
	WindWave(float posZ, bool directionRight, float width, int strength);  // 生成時Z座標、右向きか、Z座標の幅、強度
	~WindWave();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	void SetScale(float x, float y, float z);
	bool bIsReborn(); // Reborn状態の取得
	void SetWindReborn(bool b); // Reborn状態の設定
	void SetDirectionRight(bool b);
	void SetStrength(int strength);
	void SetPosZ(float posZ);
};