#include "Timer.h"
#include "Model.h"
#include "DirectXTex/TextureLoad.h"
#include "Defines.h"
#include "Input.h"

constexpr int g_DigitTime = 3; // 数字の数（配列の要素数）
constexpr int g_AnimScoreSplitX = 5; // 画像の分割数(横)
constexpr int g_AnimScoreSplitY = 2; // 画像の分割数(縦)
constexpr float g_posX = 1400.0f;
constexpr float g_posY = 50.0f;
constexpr int g_indexWord = g_DigitTime;
static int g_nTimePre;
static int g_nTimeNow;

struct TTIMER {
	DirectX::XMFLOAT2 m_Numberpos;
	DirectX::XMFLOAT2 m_posTexCoord;
	DirectX::XMFLOAT2 m_sizeTexCoord;
	bool m_use;
	int m_currentAnimNo;
};

//**********グローバル変数**********
TTIMER			g_aTimeDigits[g_DigitTime]; // Time構造体配列

Timer::Timer()
	: m_pTexture(nullptr)
	//, m_pTextureWord(nullptr)
	, m_pNumberBuf(nullptr)
	, m_pNumberTex(nullptr)
	, m_pos{ g_posX, g_posY }
	//, m_posWord{ g_posX, g_posY }
	, m_fTime(120.0f)
	, m_nAnimeCnt(0)
	//, m_bTimeAdded(false)
{
	m_pTexture = new Texture();
	if (FAILED(m_pTexture->Create("Assets/Model/Numbers.png")))
	{
		MessageBox(NULL, "Timer.cpp, Texture Load, Numbers.png", "Error", MB_OK);
	}
	//m_pTextureWord = new Texture();
	//if (FAILED(m_pTextureWord->Create("Assets/Model/kmPerH.png")))
	//{
	//	MessageBox(NULL, "Timer.cpp, Texture Load, kmPerH.png", "Error", MB_OK);
	//}
	float basePosX = m_pos.x; float basePosY = m_pos.y;
	for (int i = 0; i < g_DigitTime; ++i)
	{
		g_aTimeDigits[i].m_Numberpos.x = basePosX + 80.0f * i /*+ g_TimeSizeX * i*/;
		g_aTimeDigits[i].m_Numberpos.y = basePosY;


		g_aTimeDigits[i].m_posTexCoord.x = 0.0f;
		g_aTimeDigits[i].m_posTexCoord.y = 0.0f;

		g_aTimeDigits[i].m_sizeTexCoord.x = 1.0f / g_AnimScoreSplitX;
		g_aTimeDigits[i].m_sizeTexCoord.y = 1.0f / g_AnimScoreSplitY;

		g_aTimeDigits[i].m_use = true;
		g_aTimeDigits[i].m_currentAnimNo = 0;
	}
	//m_posWord.x = basePosX + 0.1f * g_indexWord + 0.1f;
	//m_posWord.y = basePosY - 0.05f;
}


Timer::~Timer()
{
	//if (m_pTextureWord) { delete m_pTextureWord; m_pTextureWord = nullptr; }
	if (m_pTexture) { delete m_pTexture; m_pTexture = nullptr; }
}

void Timer::Update()
{
	g_nTimeNow = (int)m_fTime;

	if (IsKeyPress('0'))
	{
		m_fTime = 10.0f;
	}
	if (m_fTime < 10.0f)
	{
		m_pos.x = 640.0f;
		m_pos.y = 200.0f;
		for (int i = 0; i < g_DigitTime; ++i)
		{
			g_aTimeDigits[i].m_Numberpos.x = m_pos.x + 80.0f * i /*+ g_TimeSizeX * i*/;
			g_aTimeDigits[i].m_Numberpos.y = m_pos.y;
		}
		if (g_nTimePre != g_nTimeNow)
		{
			m_nAnimeCnt = 0;
			g_nTimePre = g_nTimeNow;
		}
		else
		{
			m_nAnimeCnt++;
		}
	}

	if (m_fTime < 0.0f) m_fTime = 0.0f; // 0以下が 0に
	else m_fTime -= 1.0f / FPS; // 秒数Count
	UpdateTimeTexcoord();
}

void Timer::Draw()
{
	// Numbers
	for (int i = 0; i < g_DigitTime; i++)
	{
		// 未使用のものは処理をしない
		if (!g_aTimeDigits[i].m_use)
		{
			continue;
		}
		if (m_fTime < 100.0f && i == 0) continue;
		if (m_fTime < 10.0f && i == 1) continue;

		if (m_fTime >= 10.0f)
		{
			Sprite::SetSize(DirectX::XMFLOAT2(100.0f, 100.0f)); // Size
		}
		else if (m_fTime < 1.0)
		{
			Sprite::SetSize(DirectX::XMFLOAT2(180.0f, 250.0f)); // Size
		}
		else
		{
			// サイズを変化(大きくして徐々に小さくに)
			Sprite::SetSize(DirectX::XMFLOAT2(100.0f + ((180.0f - 100.0f) * (1 * FPS - m_nAnimeCnt)) / (1 * FPS),
				100.0f + ((250.0f - 100.0f) * (1 * FPS - m_nAnimeCnt)) / (1 * FPS)));// Size
		}
		Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f / g_AnimScoreSplitX, 1.0f / g_AnimScoreSplitY));
		Sprite::SetUVPos(DirectX::XMFLOAT2(g_aTimeDigits[i].m_posTexCoord.x, g_aTimeDigits[i].m_posTexCoord.y));
		//  変換行列の計算
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(g_aTimeDigits[i].m_Numberpos.x, g_aTimeDigits[i].m_Numberpos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
		// 変換行列をGPUに渡すための前処理 
		DirectX::XMFLOAT4X4 fMat;
		DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(S * T));
		Sprite::SetWorld(fMat);

		Sprite::SetTexture(m_pTexture);
		Sprite::Draw();

		Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f, 1.0f));
		Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
	}
	// 文字
	//Sprite::SetSize(DirectX::XMFLOAT2(0.3f, 0.3f)); // Size
	//Sprite::SetUVScale(DirectX::XMFLOAT2{ 1.0f, 1.0f });
	//Sprite::SetUVPos(DirectX::XMFLOAT2{ 1.0f, 1.0f });
	////  変換行列の計算
	//DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(m_posWord.x, m_posWord.y, 0.0f);
	//// 変換行列をGPUに渡すための前処理 
	//T = DirectX::XMMatrixTranspose(T); // 転置
	//DirectX::XMFLOAT4X4 fMat;
	//DirectX::XMStoreFloat4x4(&fMat, T);
	//Sprite::SetWorld(fMat);

	//Sprite::SetTexture(m_pTextureWord);
	//Sprite::Draw();

}

void Timer::SetTimer(float time)  // Time Countの設定
{
	m_fTime = time;

	if (m_fTime > 150.0f) m_fTime = 150.0f; // 最大 150
	UpdateTimeTexcoord();
	//m_bTimeAdded = true;
}

float Timer::GetTimer()
{
	return m_fTime;
}

void Timer::UpdateTimeTexcoord() // Timeの数字のTexcoord
{
	int tmp = (int)m_fTime;

	for (int i = g_DigitTime - 1; 0 <= i; --i) // i = 4, 3...0
	{
		// tmpに入った値の下１桁を取得
		g_aTimeDigits[i].m_currentAnimNo = tmp % 10; // 12345 % 10 = 5

		// テクスチャ座標更新
		g_aTimeDigits[i].m_posTexCoord.x =
			g_aTimeDigits[i].m_sizeTexCoord.x *
			(g_aTimeDigits[i].m_currentAnimNo % g_AnimScoreSplitX); // e.g. 0.2 * 5 % 5 = 0, 0.2 * 1 % 5 = 1
		g_aTimeDigits[i].m_posTexCoord.y =								// 0.2 * 0, 1, 2, 3, 4, 0, 1... 
			g_aTimeDigits[i].m_sizeTexCoord.y *
			(g_aTimeDigits[i].m_currentAnimNo / g_AnimScoreSplitX); // e.g. 0.2 * 5 / 5 = 0.2, 0.2 * 1 / 5 = 0;
		// 0.2 * 0, 0, 0, 0, 0, 1, 1...

		// 桁を１つ落とす
		// 例[12345]ー＞[1234]下１桁を
		// 10で割った余りを求めることで取得するため
		tmp /= 10;
	}
}
