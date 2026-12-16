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

	bool m_bEscapeFlag; // 逃走時のカメラ切り替えフラグ
	bool m_bCatchFlag; // 捕獲時のカメラ切り替えフラグ

	bool m_bEscapeCameraMove; // 逃走時のカメラが動いたかフラグ
	float m_escapeTargetZ; // 逃走のターゲットまでのZ座標距離 
	float m_escapeStartZ; // 逃走が始まるZ座標距離
	float m_fCatchStartZ;

private:

	// 捕獲カメラの演出段階
	int m_catchCameraPhase;

	// 捕獲時のプレイヤー位置
	DirectX::XMFLOAT3 m_catchCenter;

	// カメラ回転角度
	float m_catchStartAngle;
	float m_catchTargetAngle;

	// 演出経過時間
	float m_catchTimer;

	// カメラ上昇開始位置
	float m_catchStartY;

	// カメラ停止位置
	float m_catchTargetY;

	DirectX::XMFLOAT3 m_catchStartPos;
	DirectX::XMFLOAT3 m_catchStartLook;

	float m_catchMoveTimer;
	// 獲物出現時のカメラ
	bool m_bPreyFocus;
	float m_fPreyFocusTimer;
	float m_fPreyFocusAmount;
	// 演出完了時の注視点
	DirectX::XMFLOAT3 m_catchFixedLook;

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
	void SetPrey(Prey* prey);
	void SetEscapeCamera(float bushZ);
	void SetCatchCamera(float playerZ);
	void StartPreyFocus();
};