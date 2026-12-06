#pragma once
#include <DirectXMath.h>

class SpeedMeter;
class Timer;

class UI
{
private:
	SpeedMeter* m_pSpeedMeter;
	Timer* m_pTimer;

public:
	UI();
	~UI();
	void Update();
	void Draw();
	void SetSpeed(int speed); // SpeedMeter‚Ì‘¬“x‹L˜^‚ğİ’è
	void SetTimer(float time);
	Timer* GetTimer(); // Timer‚Ìæ“¾
};