#pragma once
//#include <DirectXMath.h>
#include "Collision.h"
#include "Texture.h" 
#include "Sprite.h" 
#include "PlayerPaticle.h"
#include "Model.h"

class Player
{
private:
	DirectX::XMFLOAT3 m_pos;
	DirectX::XMFLOAT3 m_scale;
	DirectX::XMFLOAT3 m_moveSpeed;
	float m_turnAngle; // 旋回角度
	float m_upAngle;   // 上下角度
	bool m_bKeyPress;  // キーを押しているか（今は左右だけ）
	bool m_bTurn;      // 左右旋回フラグ
	bool m_bUpDown;    // 上下フラグ
	bool m_bBoost;     // 加速フラグ
	bool m_bBlink;       // 点滅中かどうか
	float m_fBlinkTimer; // 点滅時間
	float m_fBlinkCount; // 点滅切り替え時間
	bool m_isVisible;    // 表示状態
	float m_fMaxSpeedTimer; // 最高速度維持時間
	bool m_bMaxSpeedReached; // 最高速度到達フラグ
	//DirectX::XMFLOAT3 m_fSpeed;		// Playerの速度を取得(現在は主にX)
	PlayerParticle m_playerParticle; // プレイヤーパーティクル
	Collision::Box m_collision;			//ボックスの当たり判定情報
	Texture* m_pShadowTex;				//影の見た目
	DirectX::XMFLOAT3 m_shadowPos;		//影の位置
	Collision::Box m_shadowCollision;	//影の当たり判定情報
	Model* m_pModel;

public:
	Player();
	~Player();
	void Update();
	void Draw();

	void SetPos(DirectX::XMFLOAT3 pos);
	DirectX::XMFLOAT3 GetPos();
	float GetPosZ();
	float GetPosY();
	void SetScale(float x, float y, float z);
	bool GetKeyPress(); // キーが押されたかを取得
	DirectX::XMFLOAT3 GetPlayerSpeed(); // Playerの速度を取得(現在は主にX)
	void AddSpeed(float x, float y, float z); //Playerに対する速度の変更
	const Collision::Box& GetCollisionBox();  //Box当たり判定
	void SetShadowPos(DirectX::XMFLOAT3 pos);
	Collision::Box GetShadowCollision();
	void Blink();		// 点滅処理
	void StartBlink();	// 点滅開始
	bool IsBlink();		//点滅中フラグ
	void StartEscape(float targetZ); // 獲物が逃げられたときの移動処理
	void StartCatch(); // 捕獲時の移動処理
	void ControlSpeed(); // 減少処理
	//void SetMoveByWindX(float movementX);
	//float GetMoveByWindX();
};