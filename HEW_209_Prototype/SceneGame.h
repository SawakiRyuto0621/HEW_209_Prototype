#ifndef __SCENE_GAME_H__
#define __SCENE_GAME_H__

#include "Scene.h"
#include "Player.h"
#include "Camera.h"
#include "Ground.h"
#include "Model.h"
#include "Prey.h"
#include "Bush.h"
#include "DirectXMath.h"
#include "StageChip.h" 
#include "TreeManager.h"
#include "Sound.h"
#include "CameraPlayer.h"
#include "Cabin.h"
#include "Texture.h"
#include "Shader.h"
#include <memory>
#include <functional> // 読み込み処理の関数管理
#include <vector>     // 読み込み処理の一覧管理
#include <cstddef>    // std::size_t

//#include "Stone.h"
//#include "StoneManager.h"

class Stage;
class UI;
class Background;
class StartCount;
class WindAura;
class ScreenBlur;

class SceneGame : public Scene
{
private:
	
	Player* m_pPlayer;               //プレイヤー
	Camera* m_pCamera;
	CameraPlayer* m_pCameraPlayer;
	Ground* m_pGround[3];            //地面オブジェクト
	Model* m_pModel;
	Stage* m_pStage; // ステージ
	//std::vector<Tree*> m_pTree; //木オブジェクトを管理するコンテナ
	Prey* m_pPrey; //獲物
	//Stone* m_pStone;	// 石
	//std::vector<Stone*> m_pStones; //石オブジェクトを管理するコンテナ
	UI* m_pUI; // UI
	Background* m_pBg; // Background
	Bush* m_pBush; // 茂み
	StartCount* m_pStartCount;
	WindAura* m_pWindAura;
	StageChip* m_pStageChip;
	vector<StageChip*> m_stageChips;
	ScreenBlur* m_ScreenBlur;	// 画面ブラー
	TreeManager m_treeManager;			// 木の共有モデル・処理管理
	DirectX::XMFLOAT3 m_prevPlayerPos{};// 移動前のプレイヤー衝突判定中心
	bool m_hitTreeThisFrame = false;	// 木への衝突状態
	bool m_bPerformanceMap;// 演出用マップに切り替えたか
	//StoneManager m_stoneManager;
	Cabin* m_pCabin;
	int m_nextMapIndex;
	int m_nextEscapeMapIndex = 0;
	StageChip* m_pEscapeChip[3];
	IXAudio2SourceVoice* m_pSpeaker;
	//XAUDIO2_BUFFER* m_TitleBGM;
	XAUDIO2_BUFFER* m_GameBGM;
	XAUDIO2_BUFFER* m_WindSE;

public:
	// 読み込み方法
	enum class LoadMode
	{
		Immediate, // 一括読み込み
		Staged     // 分割読み込み
	};
	
	explicit SceneGame(LoadMode mode = LoadMode::Immediate); // コンストラクタ
	~SceneGame();

	void LoadNext();// 次の初期化処理を1件実行
	float LoadProgress() const; // 読み込み進捗率を取得
	bool IsReady() const; // すべての読み込みが完了したか
	bool LoadFailed() const// 読み込みに失敗したか
	{
		return m_loadFailed;
	}

	//bool Init();
	void Update() final;
	void Draw() final;

bool bInWind(); // Player Z座標が風の範囲内かチェック
void WindtoPlayer(); // 風と同じ向きで加速
void TreeAcc();	//木の加速処理
void GetPlayerPosZToStage(); // PlayerのZ座標でStageの風の生成Z座標を指定
void TreeCrach(); // 木との衝突処理
void BushAppear(); // 茂みの出現処理
void AccBlur(); // 加速時画面ブラー

	void CameraSetting2D();
	void UpdateGround(); // 画面外になった地面を消して前に生成
	void UpdateStageChips(); // 画面外のマップチップを消して前に生成
	void LoadPeformanceMaps();

private:
	float m_blurPower;	// ブラーの強さ
	bool m_isBoostBlur; // ブラーをかけるフラグ
	void LoadTreeBoostAnimation();		// 木での加速アニメーション読み込み
	void UpdateTreeBoostAnimation();	// アニメーション再生
	void DrawTreeBoostAnimation();		// アニメーション描画

	std::unique_ptr<Texture> m_treeBoostTexture;
	int m_treeBoostElapsedFrames = -1; // -1 は再生停止中
	std::unique_ptr<PixelShader> m_treeBoostShader;
	std::vector<DirectX::XMFLOAT3> m_treeBoostPath;// 加速中のプレイヤーの飛行軌跡

	// 分割ロード管理
	std::vector<std::function<void()>> m_loadTasks;// 初期化処理を登録する配列
	std::size_t m_loadedCount = 0;// 読み込みが完了した処理数
	bool m_loadFailed = false;// 読み込み失敗フラグ

};

#endif // __SCENE_GAME_H__