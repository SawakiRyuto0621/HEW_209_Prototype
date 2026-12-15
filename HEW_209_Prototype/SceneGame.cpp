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
#include <cwchar>
#include <utility>
#include <algorithm>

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
// 2026/12/09  *****  林  *****  木をマップチップで管理するように変更、木のペアをCSVで管理するように変更

constexpr float AddSpeedWind = METER(10.0f) * 1000 / (FPS * 60 * 60); // 横風と同じ向きでの加速度
constexpr float DevideSpeedWind = -1.0f * METER(3.0f) * 1000 / (FPS * 60 * 60); // 逆向きの減速度
constexpr float TreeBoostSpeed = 80.0f * 1000.0f / (FPS * 60 * 60);
constexpr float TreeDevideSpeed = -1.0f * (METER(5.0f) * 1.5f / FPS); //（変更する時教えて）
constexpr float chipLength = StageChip::Length();	// マップチップの長さ（Z方向）
constexpr float WindPullPlayerX = METER(20.0f) / FPS;
bool g_bEscapeFlag = false; // 敗北演出フラグ
bool g_bCatchFlag = false;  // 捕獲演出フラグ
bool g_bHitTree = false;
int NormalMapCount = 0; // NormalMapCountを初期化

namespace
{
	// アニメーション画像の分割数
	constexpr int TreeBoostColumns = 6;
	constexpr int TreeBoostRows = 6;

	// アニメーションの総コマ数（36枚）
	constexpr int TreeBoostFrameCount =
		TreeBoostColumns * TreeBoostRows;

	// 1コマあたりの画像サイズ
	constexpr int TreeBoostFrameWidth = 336;
	constexpr int TreeBoostFrameHeight = 252;

	// 画像同士の余白
	constexpr int TreeBoostPadding = 2;

	// 余白を含めた1コマのサイズ
	constexpr int TreeBoostCellWidth =
		TreeBoostFrameWidth + TreeBoostPadding * 2;

	constexpr int TreeBoostCellHeight =
		TreeBoostFrameHeight + TreeBoostPadding * 2;

	// アニメーションの再生速度
	constexpr int TreeBoostAnimationFps = 30;

	// リング1枚の再生フレーム数
	constexpr int RingDuration =
		(TreeBoostFrameCount * FPS + TreeBoostAnimationFps - 1)
		/ TreeBoostAnimationFps;

	// 2枚目のリングの発生間隔（0.15秒）
	constexpr int RingDelay = FPS * 15 / 100;

	// 2D描画用の画面サイズ
	constexpr float Scene2DWidth = 1600.0f;
	constexpr float Scene2DHeight = 900.0f;
}

// テスト用
static bool fadingOut = false;
static bool fadingIn = false;
static bool fadedIn = false;
//========マップチップの生成=======

// 使用するマップチップの一覧
// 木・石・加速ペアを1つのCSVで管理する
// マップを増やす場合はここに追記する

const char* NormalMaps[] =
{
	"Maps/karimap.csv",
	"Maps/karimap2.csv",
	"Maps/karimap3.csv",
};

SceneGame::SceneGame()
	: m_pPlayer(nullptr), m_pCamera(nullptr), m_pCameraPlayer(nullptr), m_pGround{nullptr, nullptr, nullptr}, m_pModel(nullptr)
	, m_pStage(nullptr), m_pPrey(nullptr)/*, m_pStone(nullptr) */, m_pCabin(nullptr),m_pUI(nullptr)
	, m_pBg(nullptr), m_pBush(nullptr), m_pStartCount(nullptr), m_ScreenBlur(nullptr)
	, m_blurPower(0.0f), m_isBoostBlur(false), m_prevPlayerPos{ 0.0f, 0.0f, 0.0f }, m_hitTreeThisFrame(false)
	, m_treeManager(), m_pFadeOld(nullptr), m_pSpeaker(nullptr), m_GameBGM(nullptr), m_WindSE(nullptr), m_bPerformanceMap(false)
	, m_nextMapIndex(0), m_pEscapeChip{ nullptr, nullptr, nullptr}
{
	for (int i = 0; i < 3; i++)
	{
		m_pGround[i] = new Ground;
		m_pGround[i]->SetPos(0.0f, -0.4f, i * METER(200.0f));
		m_pGround[i]->SetScale(60.0f, 0.5f, 200.0f);
	}

	m_pCamera = new CameraDebug();
	//CameraPlayer* pCamera = new CameraPlayer();
	//pCamera = new CameraPlayer();
	m_pPlayer = new Player();
	m_pPlayer->SetPos({ 0.0f, 1.5f, 0.0f });
	m_pPlayer->SetScale(1.5f, 3.0f, 1.0f);
	//m_pPlayer->SetScale(1.0f, 1.0f, 1.0f);

	m_pCameraPlayer = new CameraPlayer();

	// カメラにプレイヤーを設定
	m_pCameraPlayer->SetPlayer(m_pPlayer);

	if (m_pCamera) {
		delete m_pCamera;
		m_pCamera = nullptr;
	}
	// Camera型のポインタにも設定
	m_pCamera = m_pCameraPlayer;

	m_pStage = new Stage();

	// UI
	m_pUI = new UI();

	// プレイヤーの当たり判定幅を取得
	// 加速ペアの生成に使用する
	const float playerWidth = m_pPlayer->GetCollisionBox().size.x;

	// 木の共有モデルを初期化する
	if (!m_treeManager.Initialize())
	{
		MessageBoxA(nullptr,"Tree Manager Initialization Failed","Error",MB_OK);
	}
	// 石の共有モデルを初期化する
	//if(!m_stoneManager.Initialize()) 
	//{
	//	MessageBoxA(nullptr, "Stone Manager Initialization Failed", "Error", MB_OK);
	//}

	NormalMapCount =
		sizeof(NormalMaps) / sizeof(NormalMaps[0]);

	for (int i = 0; i < NormalMapCount; i++)
	{
		StageChip* chip = new StageChip();

		if (!chip->LoadMap(NormalMaps[i], playerWidth))
		{
			delete chip;
			continue;
		}

		chip->SetPosZ(
			static_cast<float>(m_stageChips.size()) * chipLength
		);

		m_stageChips.push_back(chip);
	}

	// 最初に再読み込みするのは map.csv
	m_nextMapIndex = 0;
	/*const char* PerformanceMaps[] =
	{
		"Maps/EscapeMap.csv",
		"Maps/EscapeMap2.csv",
	};*/

	/*for (int i = 0; i < 3; i++)
	{
		StageChip* chip = new StageChip();

		if (!chip->LoadMap(maps[i], playerWidth))
		{
			delete chip;
			continue;
		}

		chip->SetPosZ(
			static_cast<float>(m_stageChips.size()) * chipLength
		);

		m_stageChips.push_back(chip);
	}*/

	// 登録されているマップを順番に生成する
	//for (const char* path : maps)
	//{
	//	// マップチップを生成
	//	StageChip* chip = new StageChip();

	//	// CSVを読み込み、木・石・加速エリアを生成する
	//	if (!chip->LoadMap(path, playerWidth))
	//	{
	//		// 読み込みに失敗したファイル名を表示する
	//		MessageBoxA(nullptr, path, "Invalid 10x12 map or boost gate", MB_OK);

	//		// 生成に失敗したチップを解放する
	//		delete chip;
	//		continue;
	//	}

	//	// 読み込みに成功したチップを60m間隔で配置する
	//	chip->SetPosZ(static_cast<float>(m_stageChips.size()) * chipLength);

	//	// 生成したチップを管理配列に登録する
	//	m_stageChips.push_back(chip);
	//}
	//}

	//===============================

	// 獲物オブジェクト
	m_pPrey = new Prey();
	m_pPrey->SetPos(m_pPlayer);
	m_pPrey->SetScale(1.25f, 1.25f, 1.25f);

	//// 石のオブジェクト
	//m_pStone = new Stone;
	//m_pStone->SetPos(3.0f, 0.3f, 3.0f);
	//m_pStone->SetScale(0.5f, 0.5f, 0.5f);
	//const std::vector<DirectX::XMFLOAT3> stonePosList = {
	//	{  3.0f, 0.3f,  3.0f },
	//	{ -4.0f, 0.3f, 15.0f },
	//	{  5.5f, 0.3f, 32.0f },
	//	{ -2.5f, 0.3f, 55.0f },
	//};
	//Stone::CreateStones(m_pStones, stonePosList);

	// 小屋（仮）
	m_pCabin = new Cabin();
	m_pCabin->SetPos(15.0f, 0.0f, 10.0f);
	m_pCabin->SetScale(1.0f, 1.0f, 1.0f);


	// Backgroung
	m_pBg = new Background();

	// 茂み
	m_pBush = new Bush();
	m_pBush->SetPos(0.0f, 0.0f, 0.0f);
	m_pBush->SetScale(60.0f, 2.0f, 40.0f);
	m_pBush->SetTimer(m_pUI->GetTimer());

	// StartCount
	m_pStartCount = new StartCount();

	// WindAura
	m_pWindAura = new WindAura();

	// Fade(まだ前期の仕様)
	m_pFadeOld = new FadeOld();
	m_pFadeOld->Start(0.0f, true); // FadeOut Skipで2.0 -> 0.0

	fadingOut = true;

	// 画面ブラー
	m_ScreenBlur = new ScreenBlur();

	if (!m_ScreenBlur->Init())
	{
		delete m_ScreenBlur;
		m_ScreenBlur = nullptr;
	}

	// 木の加速アニメーション画像を読み込む
	LoadTreeBoostAnimation();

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

	if (m_pBush) { delete m_pBush; m_pBush = nullptr; }

	if (m_pBg) { delete m_pBg; m_pBg = nullptr; }

	if (m_pCabin)
	{
		delete m_pCabin;
		m_pCabin = nullptr;
	}


	if (m_pPrey) { delete m_pPrey; m_pPrey = nullptr;}

	if (m_pUI) { delete m_pUI; m_pUI = nullptr; }
	

	for (StageChip* chip : m_stageChips)
	{
		delete chip;
	}

	m_stageChips.clear();
	for (int i = 0; i < 3; i++)
	{
		m_pEscapeChip[i] = nullptr;
	}
	//m_stoneManager.Release();

	if (m_pStage) { delete m_pStage; m_pStage = nullptr; }

	if (m_pCameraPlayer) { delete m_pCameraPlayer; m_pCameraPlayer = nullptr;}

	//if (m_pCamera) {
	//	delete m_pCamera;
	//	m_pCamera = nullptr;
	//}

	if (m_pPlayer) { delete m_pPlayer; m_pPlayer = nullptr; }

	for (int i = 0; i < 3; i++)
	{
		if (m_pGround) { delete m_pGround[i]; m_pGround[i] = nullptr; }
	}
	
}

//bool SceneGame::Init()
//{
//	m_pPlayer = nullptr; m_pCamera = nullptr; m_pModel = nullptr;
//	m_pStage = nullptr; m_pPrey = nullptr; /*m_pStone = nullptr; */ m_pUI = nullptr;
//	m_pBg = nullptr; m_pBush = nullptr; m_pStartCount = nullptr; m_pFadeOld = nullptr;
//
//	/*	m_pGround = new Ground;
//		m_pGround->SetPos(0.0f, -0.4f, 280.0f);
//		m_pGround->SetScale(60.0f, 0.5f, 600.0f);*/
//
//		m_pCamera = new CameraDebug();
//		CameraPlayer* pCamera = new CameraPlayer();
//
//		m_pPlayer = new Player();
//		m_pPlayer->SetPos({ 0.0f, 1.5f, 0.0f });
//		m_pPlayer->SetScale(1.5f, 0.25f, 0.5f);
//
//		// カメラにプレイヤーを設定（プレイヤーの作成後に呼び出し） 
//		pCamera->SetPlayer(m_pPlayer);
//		// カメラの情報をメンバー変数に記録 
//		m_pCamera = pCamera; // Camera クラスに格納するためCameraPlayerクラスではなくなる 
//
//		m_pStage = new Stage();
//
//
//		// 獲物オブジェクト
//		m_pPrey = new Prey();
//		//m_pPrey->SetPos(m_pPlayer);
//		m_pPrey->SetScale(1.5f, 1.5f, 1.5f);
//
//		//// 石のオブジェクト
//		//m_pStone = new Stone;
//		//m_pStone->SetPos(3.0f, 0.3f, 3.0f);
//		//m_pStone->SetScale(0.5f, 0.5f, 0.5f);
//		//const std::vector<DirectX::XMFLOAT3> stonePosList = {
//		//	{  3.0f, 0.3f,  3.0f },
//		//	{ -4.0f, 0.3f, 15.0f },
//		//	{  5.5f, 0.3f, 32.0f },
//		//	{ -2.5f, 0.3f, 55.0f },
//		//};
//		//Stone::CreateStones(m_pStones, stonePosList);
//
//		// 小屋（仮）
//		m_pCabin = new Cabin();
//		m_pCabin->SetPos(15.0f, 0.0f, 10.0f);
//		m_pCabin->SetScale(1.0f, 1.0f, 1.0f);
//
//		// UI
//		m_pUI = new UI();
//
//		// Background
//		m_pBg = new Background();
//
//		// 茂み
//		m_pBush = new Bush();
//		m_pBush->SetPos(0.0f, 0.0f, 0.0f);
//		m_pBush->SetScale(35.0f, 2.0f, 20.0f);
//		m_pBush->SetTimer(m_pUI->GetTimer());
//
//		// StartCount
//		m_pStartCount = new StartCount();
//
//		// WindAura
//		m_pWindAura = new WindAura();
//
//		// Fade
//		m_pFadeOld = new FadeOld();
//
//		//深度テストの有効性
//		SetDepthTest(DEPTH_ENABLE);
//
//		return true;
//}

void SceneGame::Update()
{

	// テスト用 開始時Fade Out. Fade In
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
	// StartCount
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
		m_pSpeaker->SetVolume(0.5f);
		GameBGM = true;
	}
	//m_pGround->Update();
	UpdateGround();

	// 前回のプレイヤーの衝突判定中心を記録
	m_prevPlayerPos = m_pPlayer->GetCollisionBox().center;
	m_hitTreeThisFrame = false;

	if (!g_bEscapeFlag)
	{
		m_pPlayer->Update();
	}
	UpdateStageChips();// マップチップの更新
	if (m_pUI->GetTimer()->GetTimer() <= 6.0f && !m_bPerformanceMap)
	{
		LoadPeformanceMaps();
	}
	m_treeManager.UpdateWind(m_stageChips, m_pPlayer->GetCollisionBox().center.z);// 木の風パーティクルの更新
	WindtoPlayer(); // 風で加速の判定
	if (m_pUI->GetTimer()->GetTimer() <= 0.0f) // タイマーが0になったか判定
	{
		g_bEscapeFlag = true;
		m_pCameraPlayer->SetEscapeCamera(m_pBush->GetPosZ());      // カメラ切り替え
		m_pPrey->Escape(m_pBush->GetPosZ());                       // 茂みに向かって逃げてく
		m_pPlayer->StartEscape(m_pBush->GetPosZ() - METER(2.0f)); // 追いかけるのを終える演出
	}

	m_pCamera->Update();
	GetPlayerPosZToStage();
	m_pStage->Update();

	UpdateTreeBoostAnimation();	//木の加速アニメーションの更新

	TreeCrach(); // 木との衝突処理
	if(!m_hitTreeThisFrame)
	{
		TreeAcc(); // 木の間で加速
	}
	AccBlur(); // 画面ブラー

	m_pPrey->Update();
	
	Collision::Box playerCollision = m_pPlayer->GetCollisionBox();
	Collision::Box preyCollision = m_pPrey->GetCollisionBox();

	// 当たり判定を元に衝突判定を実施
	Collision::Result result = Collision::Hit(playerCollision, preyCollision);
	//if (!g_bCatchFlag)
	//{
	if (result.isHit && !g_bCatchFlag)
	{
		g_bCatchFlag = true;
		m_pCameraPlayer->SetCatchCamera(m_pPlayer->GetPosZ());
		m_pPrey->Catch(m_pPlayer->GetPosY(), m_pPlayer->GetPosZ());
		m_pPlayer->StartCatch();
	}
		//}
	
	//m_pStone->Update();
	/*for (Stone* stone : m_pStones)
	{
		stone->Update();
	}*/
	m_pCabin->Update();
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
	m_treeManager.Draw(m_stageChips);//木の描画
	//m_stoneManager.Draw(m_stageChips);//石の描画
	if (!g_bEscapeFlag)
	{
		m_treeManager.DrawWind(m_stageChips, m_pPlayer->GetCollisionBox().center.z);// 木の風パーティクルの描画
	
	}

	m_pPrey->Draw();
	//m_pStone->Draw();
	/*for (Stone* stone : m_pStones)
	{
		stone->Draw();
	}*/
	m_pCabin->Draw();

	// 木の加速アニメーションの描画
	DrawTreeBoostAnimation();

	// ブラー用の描画終了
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
	/*if (m_pPlayer->GetMoveByWindX() != 0.0f) m_pPlayer->SetMoveByWindX(0.0f);*/
	return false;
}

void SceneGame::WindtoPlayer() // 風と同じ向きで加速
{
	if (!bInWind()) return; // 風の範囲外
	int windStrength = m_pStage->GetWindStrength();
	// 風での左右押し出し
	//if (m_pStage->GetWindDirectionRight()) // 風が右向き
	//{
	//	switch (windStrength)
	//	{
	//	case 0: // 普通
	//		m_pPlayer->SetMoveByWindX(WindPullPlayerX);
	//		break;
	//	case 1: // 強
	//		m_pPlayer->SetMoveByWindX(WindPullPlayerX * 1.3f);
	//		break;
	//	case 2: // 弱
	//		m_pPlayer->SetMoveByWindX(WindPullPlayerX * 0.7f);
	//		break;
	//	}
	//	// 風による加速時にブラーを有効にする
	//	m_isBoostBlur = true;
	//	PlaySound(m_WindSE); // 風のSE
	//
	//}
	//else if (!m_pStage->GetWindDirectionRight())// 風が左向き
	//{
	//	switch (windStrength)
	//	{
	//	case 0: // 普通
	//		m_pPlayer->SetMoveByWindX(-WindPullPlayerX);
	//		break;
	//	case 1:// 強
	//		m_pPlayer->SetMoveByWindX(-WindPullPlayerX * 1.3f);
	//		break;
	//	case 2:// 弱
	//		m_pPlayer->SetMoveByWindX(-WindPullPlayerX * 0.7f);
	//		break;
	//	}
	//}

	if (!m_pPlayer->GetKeyPress()) return; // キーを押していない
	// 左右旋回でZ加速
	DirectX::XMFLOAT3 playerSpeed = m_pPlayer->GetPlayerSpeed(); // 速度取得
	if (m_pStage->GetWindDirectionRight()) // 風が右向き
	{
		if (playerSpeed.x > 0) // 右旋回
		{
			switch (windStrength)
			{
			case 0: // 普通
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			case 1: // 強
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind * 1.2f);
				break;
			case 2: // 弱
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind * 0.8f);
				break;
			}
			// 風による加速時にブラーを有効にする
			m_isBoostBlur = true;
			PlaySound(m_WindSE); // 風のSE
		}
		else // 左旋回
		{
			switch (windStrength)
			{
			case 0: // 普通
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			case 1: // 強
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind * 1.2f);
				break;
			case 2: // 弱
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind * 0.8f);
				break;
			}
		}
	}
	else if(!m_pStage->GetWindDirectionRight())// 風が左向き
	{
		if (playerSpeed.x < 0) // 左旋回
		{
			switch (windStrength)
			{
			case 0: // 普通
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind);
				break;
			case 1:// 強
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind * 1.2f);
				break;
			case 2:// 弱
				m_pPlayer->AddSpeed(0.0f, 0.0f, AddSpeedWind * 0.8f);
				break;
			}
			// 風による加速時にブラーを有効にする
			m_isBoostBlur = true;
			PlaySound(m_WindSE); // 風のSE
		}
		if (playerSpeed.x > 0) // 右旋回
		{
			switch (windStrength)
			{
			case 0: // 普通
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind);
				break;
			case 1:// 強
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind * 1.2f);
				break;
			case 2:// 弱
				m_pPlayer->AddSpeed(0.0f, 0.0f, DevideSpeedWind * 0.8f);
				break;
			}
		}
	}
}

void SceneGame::TreeAcc()
{
	// プレイヤーの衝突判定を取得
	const auto& box = m_pPlayer->GetCollisionBox();

	// 木の衝突判定を取得
	const DirectX::XMFLOAT3 halfSize = {
		box.size.x * 0.5f,
		box.size.y * 0.5f,
		box.size.z * 0.5f
	};

	// 移動前と移動後の座標を使用して
	// 木の加速エリアを通過したか判定
	if (m_treeManager.CheckBoost(
		m_stageChips,
		m_prevPlayerPos,
		box.center,
		halfSize))
	{
		m_pPlayer->AddSpeed(0.0f,0.0f,TreeBoostSpeed);

		// 木のペアで加速した瞬間に、コンポ１を最初から再生する
		if (m_treeBoostTexture)
		{
			// 前回の飛行軌跡を削除
			m_treeBoostPath.clear();

			// アニメーションに必要な容量を確保
			m_treeBoostPath.reserve(RingDuration + RingDelay);

			// 加速開始時の座標を記録
			m_treeBoostPath.push_back(m_pPlayer->GetPos());

			// アニメーション開始
			m_treeBoostElapsedFrames = 0;
		}

		// 木の隙間通過時に強いブラーを発生させる
		m_blurPower = 1.0f;

		// 加速ブラーを有効にする
		m_isBoostBlur = true;
	}
}

void SceneGame::LoadTreeBoostAnimation()
{
	// コンポ１の連番から作った画像を英数字のパスで読み込む
	auto texture = std::make_unique<Texture>();
	if (FAILED(texture->Create("Assets/Model/TreeBoost.png")) ||
		texture->GetWidth() != TreeBoostColumns * TreeBoostCellWidth ||
		texture->GetHeight() != TreeBoostRows * TreeBoostCellHeight)
	{
		OutputDebugStringA("Tree boost animation: missing or invalid Assets/Model/TreeBoost.png\n");
		return;
	}
	// 6列×6行の各コマ内で上側を薄くし、進行方向を見やすくする。
	const char* code = R"HLSL(
Texture2D wind : register(t0);
SamplerState samp : register(s0);

float4 main(float4 pos : SV_POSITION, float2 uv : TEXCOORD0,
            float4 color : COLOR0) : SV_TARGET
{
    float2 local = frac(uv * 6.0) - 0.5;
    float side = smoothstep(0.055, 0.26, abs(local.x));
    float rear = smoothstep(-0.09, 0.12, local.y);
    float mask = lerp(0.035, 1.0, max(side * 0.85, rear));
    return float4(wind.Sample(samp, uv).rgb * color.rgb * mask, 1.0);
}
)HLSL";
	auto shader = std::make_unique<PixelShader>();
	if (FAILED(shader->Compile(code)))
	{
		OutputDebugStringA("Tree boost shader compilation failed.\n");
		return;
	}
	m_treeBoostShader = std::move(shader);
	m_treeBoostTexture = std::move(texture);
}

void SceneGame::UpdateTreeBoostAnimation()
{
	if (m_treeBoostElapsedFrames < 0)
	{
		return;
	}

	// 経過フレームを進める
	++m_treeBoostElapsedFrames;

	// 2枚目のリングまで再生されたら終了
	if (g_bEscapeFlag || g_bCatchFlag ||
		m_treeBoostElapsedFrames >= RingDuration + RingDelay)
	{
		m_treeBoostElapsedFrames = -1;
		m_treeBoostPath.clear();
		return;
	}

	// プレイヤーの飛行軌跡を記録
	m_treeBoostPath.push_back(m_pPlayer->GetPos());
}

void SceneGame::DrawTreeBoostAnimation()
{
	// 再生していない場合は終了
	if (m_treeBoostElapsedFrames < 0 ||
		m_treeBoostPath.empty() ||
		!m_treeBoostTexture ||
		!m_treeBoostShader ||
		g_bEscapeFlag || g_bCatchFlag)
	{
		return;
	}

	using namespace DirectX;

	// テクスチャ全体のサイズ
	const float sheetWidth =
		static_cast<float>(m_treeBoostTexture->GetWidth());

	const float sheetHeight =
		static_cast<float>(m_treeBoostTexture->GetHeight());

	// 深度判定のみ有効化
	SetDepthTest(DEPTH_READONLY);

	// 両面描画
	SetCullingMode(D3D11_CULL_NONE);

	// 加算合成
	SetBlendMode(BLEND_ADD);

	// 3Dカメラを設定
	Sprite::SetView(m_pCamera->GetViewMatrix());
	Sprite::SetProjection(m_pCamera->GetProjectionMatrix());

	Sprite::SetVertexShader(nullptr);
	Sprite::SetPixelShader(m_treeBoostShader.get());

	Sprite::SetTexture(m_treeBoostTexture.get());
	Sprite::SetOffset({ 0.0f, 0.0f });

	// 1コマ分のUVサイズ
	Sprite::SetUVScale({
		TreeBoostFrameWidth / sheetWidth,
		TreeBoostFrameHeight / sheetHeight
		});

	// リングを2枚描画
	for (int ring = 0; ring < 2; ++ring)
	{
		// リングごとの発生時間
		const int start = ring * RingDelay;

		// リングが発生してからの経過時間
		const int age =
			m_treeBoostElapsedFrames - start;

		// 発生前・再生終了後は描画しない
		if (age < 0 || age >= RingDuration)
		{
			continue;
		}

		// アニメーションの進行度（0～1）
		const float progress =
			static_cast<float>(age) / RingDuration;

		// プレイヤーの後方へ最大3.6m移動
		const float targetZ =
			m_treeBoostPath.back().z
			- METER(3.6f) * progress;

		// リングの中心座標
		XMFLOAT3 center = m_treeBoostPath[start];

		// プレイヤーの飛行軌跡から座標を取得
		for (int i = m_treeBoostElapsedFrames;
			i > start; --i)
		{
			const auto& a = m_treeBoostPath[i - 1];
			const auto& b = m_treeBoostPath[i];

			if (a.z <= targetZ &&
				targetZ <= b.z &&
				b.z > a.z)
			{
				// 座標を線形補間
				const float t =
					(targetZ - a.z) / (b.z - a.z);

				center = {
					a.x + (b.x - a.x) * t,
					a.y + (b.y - a.y) * t,
					targetZ
				};

				break;
			}
		}

		// リングを徐々に拡大
		// 2枚目は少し小さくする
		const float height =
			(METER(4.2f) + METER(2.0f) * progress)
			* (ring == 0 ? 1.0f : 0.82f);

		// 元画像の縦横比を維持
		const float width =
			height * TreeBoostFrameWidth
			/ TreeBoostFrameHeight;

		// 3D空間に板ポリゴンを配置
		XMFLOAT4X4 world;

		XMStoreFloat4x4(
			&world,
			XMMatrixTranspose(
				XMMatrixTranslation(
					center.x,
					center.y,
					center.z
				)
			)
		);

		Sprite::SetWorld(world);
		Sprite::SetSize({ width, height });

		// 再生するコマを計算
		const int frame =
			age * TreeBoostAnimationFps / FPS;

		const int column = frame % TreeBoostColumns;
		const int row = frame / TreeBoostColumns;

		// テクスチャの切り出し位置
		Sprite::SetUVPos({
			(column * TreeBoostCellWidth
				+ TreeBoostPadding) / sheetWidth,

			(row * TreeBoostCellHeight
				+ TreeBoostPadding) / sheetHeight
			});

		// 終了直前にフェードアウト
		const float fade =
			(std::min)(1.0f, (1.0f - progress) * 4.0f);

		// 2枚目は薄く描画
		const float strength =
			(ring == 0 ? 0.52f : 0.25f) * fade;

		Sprite::SetColor({
			strength,
			strength,
			strength,
			1.0f
			});

		// リングの描画
		Sprite::Draw();
	}

	// 描画設定を元に戻す
	SetDepthTest(DEPTH_ENABLE);
	SetBlendMode(BLEND_ALPHA);
	SetCullingMode(D3D11_CULL_BACK);

	Sprite::SetPixelShader(nullptr);
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	Sprite::SetTexture(nullptr);
	Sprite::SetUVPos({ 0.0f, 0.0f });
	Sprite::SetUVScale({ 1.0f, 1.0f });
}
void SceneGame::GetPlayerPosZToStage() // PlayerのZ座標でStageの風の生成Z座標を指定
{
	float posZ = m_pPlayer->GetPosZ();
	m_pStage->SetWindCreatePosZ(posZ + METER(40.0f)); // *********************** 距離 40m の先に設定
}

void SceneGame::TreeCrach()
{
	// プレイヤーの衝突判定を取得
	const auto& playerBox =
		m_pPlayer->GetCollisionBox();

	// 現在のフレームの衝突判定
	bool hitTree = m_treeManager.CheckCollision(m_stageChips, playerBox);

	// 木の衝突判定を取得
	m_hitTreeThisFrame =
		m_treeManager.CheckCollision(
			m_stageChips,
			playerBox
		);

	// 木に衝突した場合の処理
	/*if (m_hitTreeThisFrame)
	{*/
	if(hitTree && !g_bHitTree)
	{
		m_pPlayer->AddSpeed(
			0.0f,
			0.0f,
			TreeDevideSpeed
		);

		// 木に衝突したことを示す点滅演出を開始する
		m_pPlayer->StartBlink();
	}
	// 現在のフレームの衝突状態を保存
	g_bHitTree = hitTree;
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
		0.0f, Scene2DWidth, Scene2DHeight, 0.0f, 0.0f, 1.0f);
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
	if (m_stageChips.empty())
		return;

	float playerPosZ = m_pPlayer->GetPosZ();

	// プレイヤーの後方に十分離れたら画面外と判断
	float recycleLength = METER(20.0f);

	// 一番前にあるチップのZ座標
	float frontZ = m_stageChips[0]->GetPosZ();

	for (StageChip* chip : m_stageChips)
	{
		if (chip->GetPosZ() > frontZ)
			frontZ = chip->GetPosZ();
	}

	// チップを順番に確認
	for (int i = 0; i < static_cast<int>(m_stageChips.size()); )
	{
		StageChip* chip = m_stageChips[i];

		float endZ = chip->GetPosZ() + chipLength;

		// プレイヤーが通過して画面外に出たか
		if (playerPosZ > endZ + recycleLength)
		{
			// 逃走マップの場合
			if (chip == m_pEscapeChip[0] ||
				chip == m_pEscapeChip[1] ||
				chip == m_pEscapeChip[2])
			{
				// 逃走マップを一番前に移動してループ
				float newZ = frontZ + chipLength;

				chip->MoveChip(newZ);
				frontZ = newZ;

				i++;
			}
			// 通常マップの場合
			else if (!m_bPerformanceMap)
			{
				// 古いチップを削除
				delete chip;

				// 次の通常マップを読み込む
				StageChip* newChip = new StageChip();

				if (newChip->LoadMap(
					NormalMaps[m_nextMapIndex],
					m_pPlayer->GetCollisionBox().size.x))
				{
					float newZ = frontZ + chipLength;

					newChip->SetPosZ(newZ);

					// 古いチップと入れ替える
					m_stageChips[i] = newChip;

					frontZ = newZ;

					// 次のCSVへ
					m_nextMapIndex++;

					if (m_nextMapIndex >= NormalMapCount)
						m_nextMapIndex = 0;

					i++;
				}
				else
				{
					MessageBoxA(nullptr,
						NormalMaps[m_nextMapIndex],
						"Failed to load normal map",
						MB_OK);

					delete newChip;
					m_stageChips.erase(m_stageChips.begin() + i);
				}
			}
			// 逃走マップへの切り替え後、通常マップが画面外に出た場合
			else
			{
				delete chip;
				m_stageChips.erase(m_stageChips.begin() + i);
			}
		}
		else
		{
			i++;
		}
	}
}

void SceneGame::LoadPeformanceMaps()
{
	if (m_bPerformanceMap)
		return;

	const float playerWidth =
		m_pPlayer->GetCollisionBox().size.x;

	// 一番前にあるチップのZ座標
	float frontZ = m_stageChips[0]->GetPosZ();

	for (StageChip* chip : m_stageChips)
	{
		if (chip->GetPosZ() > frontZ)
			frontZ = chip->GetPosZ();
	}

	// EscapeMapを3枚生成
	for (int i = 0; i < 3; i++)
	{
		m_pEscapeChip[i] = new StageChip();

		if (!m_pEscapeChip[i]->LoadMap(
			"Maps/EscapeMap.csv", playerWidth))
		{
			MessageBoxA(nullptr,
				"Maps/EscapeMap.csv",
				"Failed to load EscapeMap",
				MB_OK);

			delete m_pEscapeChip[i];
			m_pEscapeChip[i] = nullptr;

			// 途中まで生成した逃走マップを削除
			for (int j = 0; j < i; j++)
			{
				m_stageChips.pop_back();

				delete m_pEscapeChip[j];
				m_pEscapeChip[j] = nullptr;
			}

			return;
		}

		// 前後に連続して配置
		float newZ = frontZ + chipLength;

		m_pEscapeChip[i]->SetPosZ(newZ);
		m_stageChips.push_back(m_pEscapeChip[i]);

		frontZ = newZ;
	}

	m_bPerformanceMap = true;
}