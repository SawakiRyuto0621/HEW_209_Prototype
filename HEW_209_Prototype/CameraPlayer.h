#pragma once
#include "Camera.h"

class Player;
class Prey;

class CameraPlayer : public Camera {
private:
	// デバッグカメラで追加していた各種パラメータ
	float m_radXZ; //  カメラの横回転
	float m_radY;   // カメラの縦回転
	float m_radius; //  カメラと注視点の距離

	bool m_bEscapeFlag; // 逃走時のカメラ切り替え
	bool m_bCatchFlag;

	bool m_bEscapeCameraMove;
	float m_escapeTargetZ;
	float m_escapeStartZ;

	Player* m_pPlayer; // 追いかけるプレイヤー 
	Prey* m_pPrey; // 追いかける獲物

public:
	// 基本の処理 
	CameraPlayer();
	~CameraPlayer();

	// 更新処理 
	void Update() final;

	// カメラが追いかけるプレイヤーを設定 
	void SetPlayer(Player* player);

	void SetEscapeCamera(float bushZ);
	void SetCatchCamera(float playerZ);
};