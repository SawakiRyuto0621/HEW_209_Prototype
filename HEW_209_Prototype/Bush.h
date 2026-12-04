#pragma once

class Bush
{
private:
	float m_pos[3];
	float m_scale[3];

public:
	Bush();
	~Bush();

	void Draw();

	void SetPos(float x, float y, float z);
	void SetScale(float x, float y, float z);
};