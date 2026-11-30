#pragma once

class WindArea
{
private:
	float m_pos[3];
	float m_scale[3];
	float m_fSpeed[3];
	float m_fAccelerateWithPlayer;
	bool m_bWindReborn;

public:
	WindArea(float posZ, float width);
	~WindArea();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	float GetPosX();
	float GetPosZ();
	void SetScale(float x, float y, float z);
	void SetWindReborn(bool b);

};