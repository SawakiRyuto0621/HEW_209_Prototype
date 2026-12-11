#include "StartCount.h"
#include "Model.h"
#include "DirectXTex/TextureLoad.h"
#include "Defines.h"

// ********************  開発履歴  ********************
// 2026/12/6  *****  陳  *****  作成

constexpr int g_DigitTime = 1; // 数字の数（配列の要素数）
constexpr int g_AnimScoreSplitX = 5; // 画像の分割数(横)
constexpr int g_AnimScoreSplitY = 2; // 画像の分割数(縦)
constexpr float g_posX = 800.0f;
constexpr float g_posY = -300.0f;
constexpr int g_indexWord = g_DigitTime;

struct TSTARTCOUNT {
	DirectX::XMFLOAT2 m_Numberpos;
	DirectX::XMFLOAT2 m_posTexCoord;
	DirectX::XMFLOAT2 m_sizeTexCoord;
	bool m_use;
	int m_currentAnimNo;
};

//**********グローバル変数**********
TSTARTCOUNT			g_aTimeDigits[g_DigitTime]; // Time構造体配列

StartCount::StartCount()
	: m_pTexture(nullptr)
	//, m_pTextureWord(nullptr)
	, m_pNumberBuf(nullptr)
	, m_pNumberTex(nullptr)
	, m_pos{ g_posX, g_posY }
	//, m_posWord{ g_posX, g_posY }
	, m_fTime(4.0f) // 4.0f
	//, m_bTimeAdded(false)
{
	m_pTexture = new Texture();
	if (FAILED(m_pTexture->Create("Assets/Model/Numbers.png")))
	{
		MessageBox(NULL, "StartCount.cpp, Texture Load, Numbers.png", "Error", MB_OK);
	}
	//m_pTextureWord = new Texture();
	//if (FAILED(m_pTextureWord->Create("Assets/Model/kmPerH.png")))
	//{
	//	MessageBox(NULL, "StartCount.cpp, Texture Load, kmPerH.png", "Error", MB_OK);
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


StartCount::~StartCount()
{
	//if (m_pTextureWord) { delete m_pTextureWord; m_pTextureWord = nullptr; }
	if (m_pTexture) { delete m_pTexture; m_pTexture = nullptr; }
}

void StartCount::Update()
{
	if (m_fTime <= 0) return; // 0以下なら Updateしない

	if (m_fTime < 0.0f) m_fTime = 0.0f; // 0以下が 0に
	else m_fTime -= 1.0f / FPS; // 秒数Count
	UpdateTimeTexcoord();
}

void StartCount::Draw()
{
	if (m_fTime <= 0) return; // 0以下なら Drawしない
	// Numbers
	for (int i = 0; i < g_DigitTime; i++)
	{
		// 未使用のものは処理をしない
		if (!g_aTimeDigits[i].m_use)
		{
			continue;
		}
		Sprite::SetSize(DirectX::XMFLOAT2(200.0f, 200.0f)); // Size
		Sprite::SetUVScale(DirectX::XMFLOAT2(1.0f / g_AnimScoreSplitX, 1.0f / g_AnimScoreSplitY));
		Sprite::SetUVPos(DirectX::XMFLOAT2(g_aTimeDigits[i].m_posTexCoord.x, g_aTimeDigits[i].m_posTexCoord.y));
		//  変換行列の計算
		DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(g_aTimeDigits[i].m_Numberpos.x, g_aTimeDigits[i].m_Numberpos.y, 0.0f);
		DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
		// 変換行列をGPUに渡すための前処理 
		DirectX::XMFLOAT4X4 fMat;
		DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(T * S));
		Sprite::SetWorld(fMat);

		Sprite::SetTexture(m_pTexture);
		Sprite::Draw();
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

void StartCount::SetStartCount(float time)  // Time Countの設定
{
	m_fTime = time;

	if (m_fTime > 150.0f) m_fTime = 150.0f; // 最大 150
	UpdateTimeTexcoord();
	//m_bTimeAdded = true;
}

float StartCount::GetStartCount()
{
	return m_fTime;
}

void StartCount::UpdateTimeTexcoord() // Timeの数字のTexcoord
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
