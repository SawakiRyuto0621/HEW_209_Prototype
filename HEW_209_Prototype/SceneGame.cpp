#include <iostream>
using namespace std;
#include "SceneGame.h"
#include "CameraDebug.h"
#include "Geometory.h"
#include "ShaderList.h"
#include "Stage.h"
#include "DirectXMath.h"
#include "CameraPlayer.h"
#include "Defines.h"
#include "UI.h"
#include "Background.h"
#include "StartCount.h"
#include "WindAura.h"
#include "FadeOld.h"
#include "ScreenBlur.h"
#include "Sound.h"

// ********************  開発履歴  ********************
// 2026/11/16  *****  陳  *****  風の情報取得、Playerの Z座標が範囲内かチェックする関数を作成
// 2026/11/19  *****  陳  *****  風で Z軸スクロール加速(テスト待ち)
// 2026/11/20  *****  林  *****  木に近づいた時の加速処理(テスト待ち）
// 2026/11/22  *****  林  *****  木の処理をコンテナでの管理に変更
// 2026/11/22  *****  陳  *****  UIで Speed Meterが表示される、速度も反映(最大150km/h表示)
// 2026/11/30  ***** 黒木 *****  石のオブジェクトの追加
// 2026/12/01  *****  林  *****  木の減速処理をUpdateに追加
// 2026/12/04  *****  陳  *****  Background2D絵で仮実装
// 2026/12/06  *****  陳  *****  WindAuraで横に吹く風範囲内で画面に透明な青に表示

constexpr float AddSpeedWind = METER(10.0f) * 1000 / (FPS * 60 * 60);
constexpr float DevideSpeedWind = -1.0f * METER(3.0f) * 1000 / (FPS * 60 * 60);
constexpr float TreeBoostSpeed = 10.0f * 1000.0f / (FPS * 60 * 60);
constexpr float TreeDevideSpeed = -1.0f * (METER(10.0f) * 100 / FPS); //（変更する時教えて）
bool m_bTreeBoost = false;
float chipLength;

// テスト用
static bool fadingOut = false;
static bool fadingIn = false;
static bool fadedIn = false;

SceneGame::SceneGame()
	: m_pPlayer(nullptr), m_pCamera(nullptr), m_pGround{nullptr, nullptr, nullptr}, m_pModel(nullptr)
	, m_pStage(nullptr), m_pPrey(nullptr),/* m_pStone(nullptr), */ m_pUI(nullptr)
	, m_pBg(nullptr), m_pBush(nullptr), m_pStartCount(nullptr), m_pFadeOld(nullptr), m_ScreenBlur(nullptr)
	, m_blurPower(0.0f), m_isBoostBlur(false), m_pSpeaker(nullptr), m_GameBGM(nullptr), m_WindSE(nullptr)
{
	for (int i = 0; i < 3; i++)
	{
		m_pGround[i] = new Ground;
		m_pGround[i]->SetPos(0.0f, -0.4f, i * METER(200.0f));
		m_pGround[i]->SetScale(60.0f, 0.5f, 200.0f);
	}

	m_pCamera = new CameraDebug();
	CameraPlayer* pCamera = new CameraPlayer();

	m_pPlayer = new Player();
	m_pPlayer->SetPos({ 0.0f, 1.5f, 0.0f });
	m_pPlayer->SetScale(1.5f, 0.25f, 0.5f);

	// カメラにプレイヤーを設定（プレイヤーの作成後に呼び出し） 
	pCamera->SetPlayer(m_pPlayer);
	// カメラの情報をメンバー変数に記録 
	m_pCamera = pCamera; // Camera クラスに格納するためCameraPlayerクラスではなくなる 

	m_pStage = new Stage();

	//m_pStageChip = new StageChip();
	/*const float chipLength = METER(60.0f);*/
	chipLength = METER(60.0f);
	// 1マスの間隔
	const float cellSize = METER(10.0f);

	// 読み込むCSVファイル
	const char* mapFiles[] =
	{
		"Maps/map.csv",
		"Maps/map2.csv",
		"Maps/map3.csv",
	};

	// チップを３枚生成
	for (int i = 0; i < 3; i++)
	{
		StageChip* chip = new StageChip();

		// CSVを読み込む
		if (!chip->LoadMap(mapFiles[i]))
		{
			delete chip;
			continue;
		}

		// チップの開始Z座標
		//chip->SetPosZ(i * chipLength);
		chip->SetPosZ(i * chipLength);

		// チップを管理配列に追加
		m_stageChips.push_back(chip);

		// CSVのマップデータを取得
		const auto& map = chip->GetMap();

		// CSVを順番に確認
		for (int x = 0; x < static_cast<int>(map.size()); x++)
		{
			for (int y = 0; y < static_cast<int>(map[x].size()); y++)
			{
				// 1なら木を生成
				if (map[x][y] == 1)
				{
					Tree* tree = new Tree();

					tree->SetScale(2.8f, 2.8f, 2.8f);

					// X座標：マップの中央を0にする
					float posX =
						(y - (map[x].size() - 1) / 2.0f)
						* cellSize;

					// Z座標：Excelの上側が奥
					float posZ =
						chip->GetPosZ()
						+ (map.size() - 1 - x) * cellSize
						+ METER(10.0f);

					tree->SetPos(posX, 0.0f, posZ);

					// 木の管理配列に追加
					m_pTree.push_back(tree);

					// チップにも木を登録
					chip->AddTree(tree);
				}
			}
		}
	}

	// 木のオブジェクト
	/*for (int i = 0; i < TreeNum; ++i) {
		Tree* tree = new Tree();
		tree->SetScale(0.8f, 0.8f, 0.8f);
		m_pTree.push_back(tree);
	}*/
	// 木のポジション決め（CreateTreePair(m_pTree,位置,始点,間隔))
	//１
	//Tree::CreateTreePair(m_pTree, 6.8f, -3.0f, 5.8f);
	////２
	//Tree::CreateTreePair(m_pTree, 17.8f, 5.0f, 5.8f);
	//// 3
	//Tree::CreateTreePair(m_pTree, 17.8f, -10.0f, 5.8f);
	//// 4
	//Tree::CreateTreePair(m_pTree, 30.8f, -3.0f, 5.8f);
	//// 5
	//Tree::CreateTreePair(m_pTree, 38.8f, -13.5f, 5.8f);
	//// 6
	//Tree::CreateTreePair(m_pTree, 42.8f, 8.5f, 5.8f);
	//// 7
	//Tree::CreateTreePair(m_pTree, 50.8f, -3.5f, 5.8f);
	//// 8
	//Tree::CreateTreePair(m_pTree, 68.8f, -13.5f, 5.8f);
	//// 9
	//Tree::CreateTreePair(m_pTree, 68.8f, 7.5f, 5.8f);
	//// 10
	//Tree::CreateTreePair(m_pTree, 79.8f, -3.0f, 5.8f);
	//// 11
	//Tree::CreateTreePair(m_pTree, 99.8f, 3.5f, 5.8f);
	//// 12
	//Tree::CreateTreePair(m_pTree, 99.8f, -8.5f, 5.8f);
	//// 13
	//Tree::CreateTreePair(m_pTree, 109.8f, -18.5f, 5.8f);
	//// 14
	//Tree::CreateTreePair(m_pTree, 109.8f, 13.5f, 5.8f);
	//// 15
	//Tree::CreateTreePair(m_pTree, 125.8f, -5.5f, 10.8f);

	// 獲物オブジェクト
	m_pPrey = new Prey();
	m_pPrey->SetPos(m_pPlayer);
	m_pPrey->SetScale(1.5f, 1.5f, 1.5f);

	//// 石のオブジェクト
	//m_pStone = new Stone;
	//m_pStone->SetPos(3.0f, 0.3f, 3.0f);
	//m_pStone->SetScale(0.5f, 0.5f, 0.5f);
	const std::vector<DirectX::XMFLOAT3> stonePosList = {
		{  3.0f, 0.3f,  3.0f },
		{ -4.0f, 0.3f, 15.0f },
		{  5.5f, 0.3f, 32.0f },
		{ -2.5f, 0.3f, 55.0f },
	};
	Stone::CreateStones(m_pStones, stonePosList);

	// UI
	m_pUI = new UI();

	// Backgroung
	m_pBg = new Background();

	// 茂み
	m_pBush = new Bush();
	m_pBush->SetPos(0.0f, 0.0f, 0.0f);
	m_pBush->SetScale(35.0f, 2.0f, 20.0f);
	m_pBush->SetTimer(m_pUI->GetTimer());

	// StartCount
	m_pStartCount = new StartCount();

	// WindAura
	m_pWindAura = new WindAura();

	// Fade
	m_pFadeOld = new FadeOld();
	m_pFadeOld->Start(2.0f, true);

	fadingOut = true;

	// 画面ブラー
	m_ScreenBlur = new ScreenBlur();

	if (!m_ScreenBlur->Init())
	{
		delete m_ScreenBlur;
		m_ScreenBlur = nullptr;
	}

	//深度テストの有効性
	SetDepthTest(DEPTH_ENABLE);

	// Sound
	// BGM
	m_GameBGM = LoadSound("Assets/Sound/maou_bgm_orchestra_sinfonia01.mp3", true);
	// SE
	m_WindSE = LoadSound("Assets/Sound/windSE.mp3", false);
}

SceneGame::~SceneGame()
{

	if (m_pFadeOld) { delete m_pFadeOld; m_pFadeOld = nullptr; }

	if (m_pFadeOld) { delete m_pFadeOld; m_pFadeOld = nullptr; }

	if (m_pWindAura) { delete m_pWindAura; m_pWindAura = nullptr; }

	if (m_pStartCount) { delete m_pStartCount; m_pStartCount = nullptr; }

	if (m_ScreenBlur) { delete m_ScreenBlur; m_ScreenBlur = nullptr; }

	if (m_pBush)
	{
		delete m_pBush;
		m_pBush = nullptr;
	}

	if (m_pBg) { delete m_pBg; m_pBg = nullptr; }

	/*if (m_pStone) {
		delete m_pStone;
		m_pStone = nullptr;
	}*/
	for (Stone* stone : m_pStones)
	{
		delete stone;
	}
	m_pStones.clear();

	if (m_pPrey) {
		delete m_pPrey;
		m_pPrey = nullptr;
	}

	if (m_pUI) { delete m_pUI; m_pUI = nullptr; }

	//木のオブジェクトを削除
	for (Tree* tree : m_pTree)
	{
		delete tree;
	}
		m_pTree.clear();
	
	for (StageChip* chip : m_stageChips)
	{
		delete chip;
	}

	m_stageChips.clear();

	if (m_pStage) {
		delete m_pStage;
		m_pStage = nullptr;
	}

	if (m_pCamera) {
		delete m_pCamera;
		m_pCamera = nullptr;
	}

	if (m_pPlayer) {
		delete m_pPlayer;
		m_pPlayer = nullptr;
	}

	for (int i = 0; i < 3; i++)
	{
		if (m_pGround) {
			delete m_pGround[i];
			m_pGround[i] = nullptr;
		}
	}
	
}

bool SceneGame::Init()
{
	m_pPlayer = nullptr; m_pCamera = nullptr; m_pModel = nullptr;
	m_pStage = nullptr; m_pPrey = nullptr; /*m_pStone = nullptr; */ m_pUI = nullptr;
	m_pBg = nullptr; m_pBush = nullptr; m_pStartCount = nullptr; m_pFadeOld = nullptr;

	/*	m_pGround = new Ground;
		m_pGround->SetPos(0.0f, -0.4f, 280.0f);
		m_pGround->SetScale(60.0f, 0.5f, 600.0f);*/

		m_pCamera = new CameraDebug();
		CameraPlayer* pCamera = new CameraPlayer();

		m_pPlayer = new Player();
		m_pPlayer->SetPos({ 0.0f, 1.5f, 0.0f });
		m_pPlayer->SetScale(1.5f, 0.25f, 0.5f);

		// カメラにプレイヤーを設定（プレイヤーの作成後に呼び出し） 
		pCamera->SetPlayer(m_pPlayer);
		// カメラの情報をメンバー変数に記録 
		m_pCamera = pCamera; // Camera クラスに格納するためCameraPlayerクラスではなくなる 

		m_pStage = new Stage();

		// 木のオブジェクト
		/*for (int i = 0; i < TreeNum; ++i) {
			Tree* tree = new Tree();
			tree->SetScale(0.8f, 0.8f, 0.8f);
			m_pTree.push_back(tree);
		}*/
		// 木のポジション決め（CreateTreePair(m_pTree,位置,始点,間隔))
		//１
		Tree::CreateTreePair(m_pTree, 6.8f, -3.0f, 5.8f);
		//２
		Tree::CreateTreePair(m_pTree, 17.8f, 5.0f, 5.8f);
		// 3
		Tree::CreateTreePair(m_pTree, 17.8f, -10.0f, 5.8f);
		// 4
		Tree::CreateTreePair(m_pTree, 30.8f, -3.0f, 5.8f);
		// 5
		Tree::CreateTreePair(m_pTree, 38.8f, -13.5f, 5.8f);
		// 6
		Tree::CreateTreePair(m_pTree, 42.8f, 8.5f, 5.8f);
		// 7
		Tree::CreateTreePair(m_pTree, 50.8f, -3.5f, 5.8f);
		// 8
		Tree::CreateTreePair(m_pTree, 68.8f, -13.5f, 5.8f);
		// 9
		Tree::CreateTreePair(m_pTree, 68.8f, 7.5f, 5.8f);
		// 10
		Tree::CreateTreePair(m_pTree, 79.8f, -3.0f, 5.8f);
		// 11
		Tree::CreateTreePair(m_pTree, 99.8f, 3.5f, 5.8f);
		// 12
		Tree::CreateTreePair(m_pTree, 99.8f, -8.5f, 5.8f);
		// 13
		Tree::CreateTreePair(m_pTree, 109.8f, -18.5f, 5.8f);
		// 14
		Tree::CreateTreePair(m_pTree, 109.8f, 13.5f, 5.8f);
		// 15
		Tree::CreateTreePair(m_pTree, 125.8f, -12.0f, 10.8f);
		Tree::CreateTreePair(m_pTree, 125.8f, -3.0f, 10.8f);
		Tree::CreateTreePair(m_pTree, 150.8f, -3.5f, 10.8f);
		Tree::CreateTreePair(m_pTree, 175.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 175.8f, 1.0f, 8.8f);
		// 200m
		Tree::CreateTreePair(m_pTree, 200.8f, -3.5f, 10.8f);
		Tree::CreateTreePair(m_pTree, 225.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 225.8f, 1.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 250.8f, -3.5f, 10.8f);
		Tree::CreateTreePair(m_pTree, 275.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 275.8f, 1.0f, 8.8f);
		// 300m
		Tree::CreateTreePair(m_pTree, 300.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 300.8f, 1.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 325.8f, -3.5f, 10.8f);
		Tree::CreateTreePair(m_pTree, 350.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 350.8f, 1.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 375.8f, -3.5f, 10.8f);
		// 400m
		Tree::CreateTreePair(m_pTree, 400.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 400.8f, 1.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 425.8f, 8.5f, 8.8f);
		Tree::CreateTreePair(m_pTree, 425.8f, -3.5f, 8.8f);
		Tree::CreateTreePair(m_pTree, 425.8f, -14.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 450.8f, -10.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 450.8f, 1.0f, 8.8f);
		Tree::CreateTreePair(m_pTree, 475.8f, -3.5f, 10.8f);
		// 500m
		Tree::CreateTreePair(m_pTree, 500.8f, -3.5f, 10.8f);
		Tree::CreateTreePair(m_pTree, 525.8f, 2.5f, 8.8f);
		Tree::CreateTreePair(m_pTree, 525.8f, -12.5f, 8.8f);
		Tree::CreateTreePair(m_pTree, 550.8f, -5.5f, 12.8f);

		// 獲物オブジェクト
		m_pPrey = new Prey();
		m_pPrey->SetPos(m_pPlayer);
		m_pPrey->SetScale(1.5f, 1.5f, 1.5f);

		//// 石のオブジェクト
		//m_pStone = new Stone;
		//m_pStone->SetPos(3.0f, 0.3f, 3.0f);
		//m_pStone->SetScale(0.5f, 0.5f, 0.5f);
		const std::vector<DirectX::XMFLOAT3> stonePosList = {
			{  3.0f, 0.3f,  3.0f },
			{ -4.0f, 0.3f, 15.0f },
			{  5.5f, 0.3f, 32.0f },
			{ -2.5f, 0.3f, 55.0f },
		};
		Stone::CreateStones(m_pStones, stonePosList);

		// UI
		m_pUI = new UI();

		// Background
		m_pBg = new Background();

		// 茂み
		m_pBush = new Bush();
		m_pBush->SetPos(0.0f, 0.0f, 0.0f);
		m_pBush->SetScale(35.0f, 2.0f, 20.0f);
		m_pBush->SetTimer(m_pUI->GetTimer());

		// StartCount
		m_pStartCount = new StartCount();

		// WindAura
		m_pWindAura = new WindAura();

		// Fade
		m_pFadeOld = new FadeOld();

		//深度テストの有効性
		SetDepthTest(DEPTH_ENABLE);

		return true;
}

void SceneGame::Update()
{
	// テスト用
	m_pFadeOld->Update();
	if (m_pFadeOld->IsFinish() && fadingOut)
	{
		fadingOut = false;

		m_pFadeOld->Start(2.0f, false);

		fadingIn = true;
	}
	if (m_pFadeOld->IsFinish() && fadingIn)
	{
		fadingIn = false;
		fadedIn = true;
	}
	if (!fadedIn) return;

	if (m_pStartCount->GetStartCount() >= 0.0f && fadedIn) // StartCountが 0以上なら
	{
		m_pStartCount->Update();
		return; // 以降 updateしない
	}
	// BGM
	static bool GameBGM = false;
	if(!GameBGM)
	{
		m_pSpeaker = PlaySound(m_GameBGM);
		m_pSpeaker->SetVolume(1.0f);
		GameBGM = true;
	}
	//m_pGround->Update();
	UpdateGround();
	m_pPlayer->Update();
	UpdateStageChips();
	WindtoPlayer(); // 風で加速の判定
	m_pCamera->Update();
	GetPlayerPosZToStage();
	m_pStage->Update();
	for (Tree* tree : m_pTree)
	{
		tree->Update();
	}
	TreeCrach(); // 木との衝突処理
	if(!m_pPlayer->IsBlink())
	{
		TreeAcc(); // 木の間で加速
	}
	AccBlur(); // 画面ブラー

	m_pPrey->Update();
	//m_pStone->Update();
	for (Stone* stone : m_pStones)
	{
		stone->Update();
	}
	float speedPlayer = abs(m_pPlayer->GetPlayerSpeed().z * FPS/* / (1000 * 60 * 60)*/); // m / FPS -> km / H (今は実際はm/s)
	m_pUI->SetSpeed(speedPlayer);
	m_pUI->Update();
	m_pBg->Update();
	m_pBush->Update(m_pPlayer->GetPosZ());
	m_pWindAura->Update();

	// 影の位置計算
	DirectX::XMFLOAT3 shadowPos = m_pPlayer->GetPos();

	// プレイヤーのZ座標
	float playerPosZ = m_pPlayer->GetPosZ();

	// プレイヤーの真下にあるGroundを探す
	for (int i = 0; i < 3; i++)
	{
		float groundZ = m_pGround[i]->GetPosZ();

		// Groundの範囲内にいるか
		if (playerPosZ >= groundZ - METER(100.0f) &&
			playerPosZ <= groundZ + METER(100.0f))
		{
			// 地面の当たり判定を取得
			Collision::Box groundCollision =
				m_pGround[i]->GetCollisionBox();

			// 地面の上面の高さを取得
			shadowPos.y =
				groundCollision.center.y +
				groundCollision.size.y + 0.02f;

			break;
		}
	}

	// 地面の当たり判定を取得
	//Collision::Box groundCollision = m_pGround->GetCollisionBox();


	// 地面の上面の高さを取得
	/*shadowPos.y =
		groundCollision.center.y + groundCollision.size.y + 0.02f;*/

	// 影の位置をプレイヤーに設定
	m_pPlayer->SetShadowPos(shadowPos);

}

void SceneGame::Draw()
{

	if (m_ScreenBlur)
	{
		m_ScreenBlur->Begin();
	}
	//仮置きしているボックスにカメラを設定
	Geometory::SetView(m_pCamera->GetViewMatrix());
	Geometory::SetProjection(m_pCamera->GetProjectionMatrix());

	//仮置き以外にカメラを設定
	ShaderList::SetView(m_pCamera->GetViewMatrix());
	ShaderList::SetProjection(m_pCamera->GetProjectionMatrix());

	// ------------------------------------------------------------ 2D
	CameraSetting2D();

	m_pBg->Draw();
	SetDepthTest(DEPTH_ENABLE);
	// ************************************************************ 3D

	//スプライトにカメラを設定
	Sprite::SetView(m_pCamera->GetViewMatrix());
	Sprite::SetProjection(m_pCamera->GetProjectionMatrix());
	for (int i = 0; i < 3; i++) { m_pGround[i]->Draw(); }
	m_pPlayer->Draw();
	m_pStage->Draw();
	for (Tree* tree : m_pTree) 
	{
		tree->Draw();
	}
	m_pPrey->Draw();
	//m_pStone->Draw();
	for (Stone* stone : m_pStones)
	{
		stone->Draw();
	}
	// 追加：ブラー用の描画終了
	if (m_ScreenBlur)
	{
		m_ScreenBlur->End();
		m_ScreenBlur->Draw();
	}
	// UI描画
	SetDepthTest(DEPTH_DISABLE);

	// Spriteの2Dカメラ設定
	DirectX::XMFLOAT4X4 identity;
	DirectX::XMStoreFloat4x4(&identity,DirectX::XMMatrixIdentity());

	Sprite::SetView(identity);
	Sprite::SetProjection(identity);

	// ------------------------------------------------------------ 2D
	CameraSetting2D();
	// WindAura
	m_pWindAura->Draw();

	// StartCount
	if (m_pStartCount->GetStartCount() >= 0.0f && fadedIn)
	{
		m_pStartCount->Draw();
		//SetDepthTest(DEPTH_ENABLE);
		return;
	}
	// UI
	if(fadedIn) m_pUI->Draw();
	m_pFadeOld->Draw();
	
	SetDepthTest(DEPTH_ENABLE);

	m_pBush->Draw();
}

bool SceneGame::bInWind() // Player Z座標が風の範囲内かチェック
{
	float WindPosZ = m_pStage->GetWindPosZ(); // 風の中心 Z座標
	float PlayerPosZ = m_pPlayer->GetPosZ(); // Playerの Z座標
	float WindWidth = m_pStage->GetWindWidth(); // 風の幅
	if (PlayerPosZ <= WindPosZ + WindWidth / 2.0f && PlayerPosZ >= WindPosZ - WindWidth / 2.0f) // 風の範囲内
	{
		m_pWindAura->SetInWind(true);
		return true;
	}
	m_pWindAura->SetInWind(false);
	return false;
}

void SceneGame::WindtoPlayer() // 風と同じ向きで加速
{
	if (!bInWind()) return; // 風の範囲外
	PlaySound(m_WindSE); // 風のSE

	if (!m_pPlayer->GetKeyPress()) return; // キーを押していない
	DirectX::XMFLOAT3 playerSpeed = m_pPlayer->GetPlayerSpeed(); // 速度取得
	if (m_pStage->GetWindDirectionRight()) // 風が右向き
	{
		if (playerSpeed.x > 0) // 右旋回
		{
			int windStrength = m_pStage->GetWindStrength();
			switch (windStrength)
			{
			case 0: // 普通
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			case 1: // 強
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			case 2: // 弱
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			}
			// 風による加速時にブラーを有効にする
			m_isBoostBlur = true;
		}
		else // 左旋回
		{
			int windStrength = m_pStage->GetWindStrength();
			switch (windStrength)
			{
			case 0: // 普通
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			case 1: // 強
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			case 2: // 弱
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			}
		}
	}
	else if(!m_pStage->GetWindDirectionRight())// 風が左向き
	{
		if (playerSpeed.x < 0) // 左旋回
		{
			int windStrength = m_pStage->GetWindStrength();
			switch (windStrength)
			{
			case 0:
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			case 1:
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			case 2:
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			}
			// 風による加速時にブラーを有効にする
			m_isBoostBlur = true;
		}
		if (playerSpeed.x > 0) // 右旋回
		{
			int windStrength = m_pStage->GetWindStrength();
			switch (windStrength)
			{
			case 0:
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			case 1:
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			case 2:
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			}
		}
	}
}

void SceneGame::TreeAcc()
{
	
	// Playerの現在位置を取得
	DirectX::XMFLOAT3 player = m_pPlayer->GetPos();

	// 2組の木を順番に調べる
	for (int i = 0; i < m_pTree.size() / 2; i++)
	{
		// 1組目なら0番と1番
    	// 2組目なら2番と3番
		int index = i * 2;

		// 木の位置を取得
		DirectX::XMFLOAT3 tree1 = m_pTree[index]->GetPos();
		DirectX::XMFLOAT3 tree2 = m_pTree[index + 1]->GetPos();

		// 木の間の範囲
		float minX = min(tree1.x, tree2.x);
		float maxX = max(tree1.x, tree2.x);

		float centerX = (tree1.x + tree2.x) / 2.0f;
		// 木の間にいるか
		bool between =
			abs(player.x - centerX) <= METER(3.0f);

		// 木の間にいるか
		/*bool between =
			player.x > minX &&
			player.x < maxX;*/

		// 木の高さ付近にいるか
		bool nearHeight =
			player.y <= tree1.y + m_pTree[index]->GetScale();

		// 木のZ座標付近にいるか
		bool nearTree =
			player.z >= tree1.z - METER(0.5f) &&
			player.z <= tree1.z + METER(0.5f);

		// 両方の条件を満たしたら加速
		if (between && nearHeight && nearTree)
		{
			if (!m_bTreeBoost)
			{
				m_pPlayer->AddSpeed(0.0f, 0.0f, TreeBoostSpeed);
				m_bTreeBoost = true;
				m_isBoostBlur = true;
			}
		}
	}
}

void SceneGame::GetPlayerPosZToStage() // PlayerのZ座標でStageの風の生成Z座標を指定
{
	float posZ = m_pPlayer->GetPosZ();
	m_pStage->SetWindCreatePosZ(posZ + METER(40.0f)); // *********************** 距離 40m の先に設定
}

void SceneGame::TreeCrach()
{
	// プレイヤーの当たり判定を取得
	Collision::Box playerCollision = m_pPlayer->GetCollisionBox();
	bool isHitTree = false;

	for (Tree* tree : m_pTree)
	{
		Collision::Box treeCollision = tree->GetCollisionBox();
		// 当たり判定
		Collision::Result result =
			Collision::Hit(playerCollision, treeCollision);
		if (result.isHit)
		{
			isHitTree = true;
			// 木に当たった場合の処理（速度を減速）

			m_pPlayer->AddSpeed(0.0f, 0.0f, TreeDevideSpeed);
			m_pPlayer->StartBlink();
		}
	}
	// 木に当たっていなければフラグをリセット
	if (!isHitTree)
	{
		m_bTreeBoost = false;
	}
}

void SceneGame::BushAppear()
{
}

void SceneGame::AccBlur()
{
	// 加速している場合
	if (m_isBoostBlur)
	{
		m_blurPower += 0.25f;
	}
	else
	{
		// 加速していない場合は徐々に解除
		m_blurPower -= 0.0125f;
	}

	// ブラーの強さを制限
	if (m_blurPower < 0.0f)
	{
		m_blurPower = 0.0f;
	}

	if (m_blurPower > 1.0f)
	{
		m_blurPower = 1.0f;
	}

	// ブラーの強度を反映
	if (m_ScreenBlur)
	{
		m_ScreenBlur->SetPower(m_blurPower);
	}

	// 毎フレームの判定を終えたらリセット
	m_isBoostBlur = false;
}

void SceneGame::CameraSetting2D()
{
	// *********************************************************: 2D用のカメラ行列を計算
	DirectX::XMFLOAT4X4 view, proj;
	DirectX::XMMATRIX mView = DirectX::XMMatrixLookAtLH
	(DirectX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
	// 真正面(-Z)の位置にカメラが配置されるビュー行列を設定
	DirectX::XMMATRIX mProj = DirectX::XMMatrixOrthographicOffCenterLH(
		0.0f, 1600.0f, 900.0f, 0.0f, 0.0f, 1.0f);
	// 左上が0, 0右下が画面の大きさとなるプロジェクション行列を設定
	DirectX::XMStoreFloat4x4(&view, DirectX::XMMatrixTranspose(mView));
	DirectX::XMStoreFloat4x4(&proj, DirectX::XMMatrixTranspose(mProj));
	// mView と mProj行列をそれぞれ転置して読み取り用のview, projに格納

//  スプライトにカメラ行列を設定
	Sprite::SetView(view);
	Sprite::SetProjection(proj);
	SetDepthTest(DEPTH_DISABLE);
}

void SceneGame::UpdateGround()
{
	float playerPosZ = m_pPlayer->GetPosZ(); // プレイヤーのZ座標取得

	float frontZ = m_pGround[0]->GetPosZ();  // 一番前にある地面のZ座標

	for (int i = 1; i < 3; i++)
	{
		if (m_pGround[i]->GetPosZ() > frontZ)
		{
			frontZ = m_pGround[i]->GetPosZ();
		}
	}

	for (int i = 0; i < 3; i++)
	{
		float groundZ = m_pGround[i]->GetPosZ();

		// プレイヤーがGroundを通過したら
		if (playerPosZ > groundZ + METER(110.0f))
		{
			// 一番前の地面を前に移動
			m_pGround[i]->SetPos(
				0.0f,
				-0.4f,
				frontZ + METER(200.0f)
			);

			frontZ += METER(200.0f);
		}

		m_pGround[i]->Update();
	}

}

void SceneGame::UpdateStageChips()
{
	// チップがなければ終了
	if (m_stageChips.empty())
		return;

	// プレイヤーのZ座標取得
	float playerPosZ = m_pPlayer->GetPosZ();

	// チップが消える距離
	float recycleLength = METER(20.0f);

	// 一番奥にあるチップを取得
	float frontZ = m_stageChips[0]->GetPosZ();

	for (StageChip* chip : m_stageChips)
	{
		if (chip->GetPosZ() > frontZ)
		{
			frontZ = chip->GetPosZ();
		}
	}

	// チップを順番に確認
	for (StageChip* chip : m_stageChips)
	{
		// チップの終了Z座標
		float endZ =
			chip->GetPosZ() + chipLength;

		// プレイヤーがチップを通過したか
		if (playerPosZ > endZ + recycleLength)
		{
			// 一番奥のチップのさらに前へ
			float newZ = frontZ + chipLength;

			// チップと木をまとめて移動
			chip->MoveChip(newZ);

			// 一番奥の位置を更新
			frontZ = newZ;
		}
	}

}
