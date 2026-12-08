#ifndef __SCENE_GAME_H__
#define __SCENE_GAME_H__

#include "Scene.h"
#include "Player.h"
#include "Camera.h"
#include "Ground.h"
#include "Model.h"
#include "Prey.h"
#include "Stone.h"
#include "Bush.h"
#include "DirectXMath.h"
#include "StageChip.h" 
#include "TreeManager.h"


class Stage;
class UI;
class Background;
class StartCount;
class WindAura;
class Fade;
class ScreenBlur;

class SceneGame : public Scene
{
public:
	enum State {
		GAME,
		CLEAR,
		GAMEOVER
	};

private:
	
	Player* m_pPlayer; //プレイヤー
	Camera* m_pCamera;
	Ground* m_pGround[3]; //地面オブジェクト
	Model* m_pModel;
	Stage* m_pStage; // ステージ
	//std::vector<Tree*> m_pTree; //木オブジェクトを管理するコンテナ
	Prey* m_pPrey; //獲物
	//Stone* m_pStone;	// 石
	std::vector<Stone*> m_pStones; //石オブジェクトを管理するコンテナ
	UI* m_pUI; // UI
	Background* m_pBg; // Background
	Bush* m_pBush; // 茂み
	StartCount* m_pStartCount;
	WindAura* m_pWindAura;
	Fade* m_pFade;
	//StageChip* m_pStageChip;
	vector<StageChip*> m_stageChips;
	State m_state;
	ScreenBlur* m_ScreenBlur;	// 画面ブラー
	TreeManager m_treeManager;			// 木の共有モデル・処理管理
	DirectX::XMFLOAT3 m_prevPlayerPos{};// 移動前のプレイヤー衝突判定中心
	bool m_hitTreeThisFrame = false;	// 木への衝突状態

	

public:
	SceneGame();
	~SceneGame();
	bool Init();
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
	bool ChangeSceneGame();
	void UpdateGround(); // 画面外になった地面を消して前に生成
	void UpdateStageChips(); // 画面外のマップチップを消して前に生成
	State GetState();


private:
	float m_blurPower;
	bool m_isBoostBlur;

};

#endif // __SCENE_GAME_H__