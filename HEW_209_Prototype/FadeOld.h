#pragma once
#include <DirectXMath.h>
#include "Sprite.h"

class Model;

class FadeOld
{
private:
	Texture* m_pTexture; // 数字のTexture
	DirectX::XMFLOAT2 m_pos; // 数字の2D座標
	//  アニメーション用のデータ
	int  m_animeFrame; //  現在の経過時間
	int  m_maxFrame;  //  最大アニメーション時間
	bool  m_isFadeOut;  //  フェードアウトフラグ
	int m_nFadeTime;
	//int m_nSpeed; // 速度記録

public:
	FadeOld();
	~FadeOld();
	void Update();
	void Draw();

	//  フェード処理のスタート
	void Start(float time, bool isOut);

	//  フェードが終了したか
	bool IsFinish();

	//  フェードアウトかどうか(Fade out / Fade in)
	bool IsFadeOut();
	int GetFadeTime();
	//void SetSpeed(int speed); // 速度記録の設定

private:
};

