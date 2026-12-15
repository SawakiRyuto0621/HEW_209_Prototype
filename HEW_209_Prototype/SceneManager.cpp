//#include "SceneManager.h"
//#include "SceneTitle.h"
//#include "SceneGame.h"
//#include "SceneResult.h"
//#include <Windows.h>
//#include "Fade.h"
//#include "Sound.h"
//#include "defines.h"
//
//// ********************  開発履歴  ********************
//// 2026/12/7  *****  陳  *****  作成
//
////--- グローバル変数 
//SceneState g_sceneState; // 現在のシーン 
//SceneState g_next;
//Fade* g_pFade;
//SceneTitle* g_pSceneTitle;
//SceneGame* g_pSceneGame;
//SceneResult* g_pSceneResult;
//
//Scene* g_pScene;
//
//int g_soundVolumeFrame;
//
//
//// BGM
////IXAudio2SourceVoice* pSpeaker;
////XAUDIO2_BUFFER* g_TitleBGM;
////XAUDIO2_BUFFER* g_GameBGM;
//
//// プロトタイプ宣言 
//void ChangeScene(SceneState scene);
//
//bool InitSceneManager() {
//	g_pFade = new Fade();
//	g_pFade->SetFade(1.0f, true);
//
//	// シーン
//	g_pScene = new SceneTitle();
//	g_pScene->SetFade(g_pFade); // シーンに使用するフェードを設定 
//
//	ChangeScene(SCENE_TITLE);
//	ChangeScene(SCENE_GAME);
//
//	//g_soundVolumeFrame = 0;
//	return true;
//}
//void UninitSceneManager() {
//	// どのタイミングでゲームが終了するか分からないため、ステートに応じた終了処理を実行 
//	switch (g_sceneState) {
//	case SCENE_TITLE: 
//		if (g_pSceneTitle) { delete g_pSceneGame; g_pSceneGame = nullptr; }
//		break;
//	case SCENE_GAME:  
//		if (g_pSceneGame) { delete g_pSceneGame; g_pSceneGame = nullptr; }
//
//		break;
//	}
//
//	//if (pSpeaker != nullptr)
//	//{
//	//	pSpeaker->Stop();
//	//	pSpeaker->FlushSourceBuffers();
//	//	pSpeaker->DestroyVoice();
//	//	pSpeaker = nullptr;
//	//}
//
//
//	if (g_pFade) {
//		delete g_pFade;
//		g_pFade = nullptr;
//	}
//}
//void UpdateSceneManager() {
//	// シーン切り替えが発生していなければ以降の処理は行わない 
//	if (!g_pScene->ChangeScene()) return;
//
//	// 次のシーンの情報を取得 
//	int scene = g_pScene->NextScene();
//	// 現在のシーンを削除 
//	delete g_pScene;
//	// シーンの切り替え 
//	switch (scene)
//	{
//	case 0: g_pScene = new SceneTitle(); break; // TITLE 
//	case 1: g_pScene = new SceneGame(); break; // GAME 
//	}
//	// 次シーンに向けて初期設定 
//	g_pFade->Start(true);
//	// フェード開始 
//	g_pScene->SetFade(g_pFade); // フェードクラスをシーンに設定
//}
//
//void DrawSceneManager() {
//	switch (g_sceneState) {
//	case SCENE_TITLE: g_pSceneTitle->Draw(); break;
//	case SCENE_GAME:  g_pSceneGame->Draw(); break;
//	}
//	g_pFade->Draw();
//}
//SceneState GetCurrentScene()
//{
//	return g_sceneState;
//}
//
//void ChangeScene(SceneState scene)
//{
//	 //切り替える前に終了処理を呼び出す 
//	switch (g_sceneState) {
//	// ステートに応じてシーンごとの終了処理を呼び出す
//	case SCENE_TITLE: { delete g_pSceneTitle; g_pSceneTitle = nullptr; }
//	/*	if (pSpeaker != nullptr)
//		{
//			pSpeaker->Stop();
//			pSpeaker->FlushSourceBuffers();
//			pSpeaker->DestroyVoice();
//			pSpeaker = nullptr;
//		}*/
//		break;
//	case SCENE_GAME: 
//		if (g_pSceneGame) { delete g_pSceneGame; g_pSceneGame = nullptr; }
//		//if (pSpeaker != nullptr)
//		//{
//		//	pSpeaker->Stop();
//		//	pSpeaker->FlushSourceBuffers();
//		//	pSpeaker->DestroyVoice();
//		//	pSpeaker = nullptr;
//		//}
//		break;
//	}
//
//	// このタイミングでシーンを切り替える 
//	g_sceneState = scene;
//	// 切り替えたシーンで初期化処理を呼び出す 
//	bool result = false;
//	switch (g_sceneState) {
//		// ステートに応じてシーンごとの初期化処理を呼び出す
//	case SCENE_TITLE: 
//		result = new SceneTitle();
//
//		//g_TitleBGM = LoadSound("maou_bgm_piano39.mp3", true);
//		//pSpeaker = PlaySound(g_TitleBGM);
//		break;
//	case SCENE_GAME:
//		result = new SceneGame();
//	
//		//g_GameBGM = LoadSound("Assets/Sound/maou_bgm_orchestra_sinfonia01.mp3", true);
//		//pSpeaker = PlaySound(g_GameBGM);
//		break;
//	}
//	if (!result) {
//		// 初期化に失敗したメッセージを表示
//		MessageBox(NULL, "ChangeSceneでのシーンの初期化失敗", "エラー", MB_OK);
//	}
//
//	g_pFade->SetFade(1.0f, true);
//};