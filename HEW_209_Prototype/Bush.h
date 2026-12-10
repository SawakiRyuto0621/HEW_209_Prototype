#pragma once
#include "Timer.h"

class Bush
{
private:
	float m_pos[3];
	float m_scale[3];
	bool m_bAppear;
	bool m_bBushSet;
	Timer* m_pTimer;

public:
	Bush();
	~Bush();

	void Update(float playerPosZ);
	void Draw();

	void SetPos(float x, float y, float z);
	void SetScale(float x, float y, float z);
	void SetTimer(Timer* timer);
	void BushAppearFlag();
	void BushAppear(float PosZ);

	float GetPosZ();

	void Escape(); // älï®ì¶ëñéûÇÃñŒÇ›ÇÃà íuí≤êÆ

};