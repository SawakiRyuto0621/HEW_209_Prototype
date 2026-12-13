#pragma once
#include <DirectXMath.h>

class Model;

class WindParticles
{
private:
	float m_pos[3];
	float m_scale[3];
	Model* m_pModel;
	DirectX::XMFLOAT3 m_MaterialAmbient; // 環境光
	//float m_fSpeed[3];
	float m_fStartPos[3]; // ベジェ曲線初期位置
	float m_fPaPos[3]; // ベジェ曲線制御点Pa
	float m_fPbPos[3]; // ベジェ曲線制御点Pb
	float m_fEndPos[3]; // ベジェ曲線終点
	float m_fStartZ_Pos; // 生成時Z座標
	float m_fWaveCnt; // ベジェ曲線用カウント
	float m_fWindWidth; // Z座標の幅
	//float m_fAccelerateWithPlayer;
	//float m_fPosChangeBySpeedX; //
	int m_nFrontBackPattern; // 違うパーティクルで違う位置パターン
	int m_nStrength; // 強度
	bool m_bDirectionRight; // 右に向くか
	bool m_bReborn; // Reborn状態

public:
	WindParticles(float posZ, bool directionRight,float width,
		int pattern, int strength); // 生成時Z座標, 右向きか、Z座標の幅、違うパーティクルのパターン、強度
	~WindParticles();
	void Update();
	void Draw();

	void SetPos(float x, float y, float z);
	void SetScale(float x, float y, float z);
	//void PosChangeBySpeed(float x, float y, float z); // Playerが加速すると横切る速度に反映(今は機能しない)
	bool bReborn(); // Reborn状態の取得
	void ConstructorWindNormal(float posZ); // 曲線制御点、終点（強度：普通）
	void ConstructorWindStrong(float posZ); // 曲線制御点、終点（強度：強）
	void ConstructorWindWeak(float posZ); // 曲線制御点、終点（強度：弱）
	void ParticlesLocation(); // 左右向きでの初期位置
	void SetWindReborn(bool b); // Reborn状態の設定
	void SetDirectionRight(bool b) { m_bDirectionRight = b; }
	void SetStrength(int strength);
	void SetPosZ(float posZ);
};