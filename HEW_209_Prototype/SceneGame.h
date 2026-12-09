#ifndef __SCENE_GAME_H__
#define __SCENE_GAME_H__

#include "Scene.h"
#include "Player.h"
#include "Camera.h"
#include "Ground.h"
#include "Model.h"
#include "Tree.h"
#include "Prey.h"
#include "Stone.h"
#include "Bush.h"
#include "DirectXMath.h"
#include "StageChip.h" 
#include "CameraPlayer.h"

class Stage;
class UI;
class Background;
class StartCount;
class WindAura;
class Fade;

class SceneGame : public Scene
{
public:
	enum State {
		GAME,
		CLEAR,
		GAMEOVER
	};

private:
	
	Player* m_pPlayer;               //プレイヤー
	Camera* m_pCamera;
	CameraPlayer* m_pCameraPlayer;
	Ground* m_pGround[3];            //地面オブジェクト
	Model* m_pModel;
	Stage* m_pStage;                 // ステージ
	std::vector<Tree*> m_pTree;      //木オブジェクトを管理するコンテナ
	Prey* m_pPrey;                   //獲物
	//Stone* m_pStone;   	         // 石
	std::vector<Stone*> m_pStones;   //石オブジェクトを管理するコンテナ
	UI* m_pUI;                       // UI
	Background* m_pBg;               // Background
	Bush* m_pBush;                   // 茂み
	StartCount* m_pStartCount;
	WindAura* m_pWindAura;
	Fade* m_pFade;
	vector<StageChip*> m_stageChips; // ステージデータ
	State m_state;

public:
	SceneGame();
	~SceneGame();
	bool Init();
	void Update() final;
	void Draw() final;

    bool bInWind();              // Player Z座標が風の範囲内かチェック
    void WindtoPlayer();         // 風と同じ向きで加速
    void TreeAcc();	             //木の加速処理
    void GetPlayerPosZToStage(); // PlayerのZ座標でStageの風の生成Z座標を指定
    void TreeCrach();            // 木との衝突処理
    void BushAppear();           // 茂みの出現処理

	void CameraSetting2D();
	bool ChangeSceneGame();
	void UpdateGround();         // 画面外になった地面を消して前に生成
	void UpdateStageChips();     // 画面外のマップチップを消して前に生成
	State GetState();
};

#endif // __SCENE_GAME_H__