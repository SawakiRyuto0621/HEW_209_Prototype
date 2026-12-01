#pragma once

class WindArea
{
private:
	float m_pos[3];
	float m_scale[3];
	//float m_fSpeed[3];
	//float m_fAccelerateWithPlayer;
	bool m_bWindReborn; // Rebornó‘Ô

public:
	WindArea(float posZ, float width);
	~WindArea();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	float GetPosX(); // XÀ•W‚Ìæ“¾
	float GetPosZ(); // ZÀ•W‚Ìæ“¾
	void SetScale(float x, float y, float z);
	void SetWindReborn(bool b); // Rebornó‘Ô‚Ìİ’è

};