#include "UI.h"
#include "Sprite.h"
#include "SpeedMeter.h"
#include "Timer.h"

// ********************  開発履歴  ********************
// 2026/11/22  *****  陳  *****  UIで Speed Meterが表示される、速度も反映(Stageの仮速度)(最大200km/h)

UI::UI()
	: m_pSpeedMeter(nullptr)
	, m_pTimer(nullptr)
{
	m_pSpeedMeter = new SpeedMeter();
	m_pTimer = new Timer();
}

UI::~UI()
{
	if (m_pTimer)
	{
		delete m_pTimer;
		m_pTimer = nullptr;
	}
	if (m_pSpeedMeter)
	{
		delete m_pSpeedMeter;
		m_pSpeedMeter = nullptr;
	}
}

void UI::Update()
{
	m_pSpeedMeter->Update();
	m_pTimer->Update();
}

void UI::Draw()
{
	m_pSpeedMeter->Draw();
	m_pTimer->Draw();
}

void UI::SetSpeed(int speed) // SpeedMeterの速度記録を設定
{
	m_pSpeedMeter->SetSpeed(speed);
}

void UI::SetTimer(float time)
{
	m_pTimer->SetTimer(time);
}

Timer* UI::GetTimer()
{
	return m_pTimer;
}
