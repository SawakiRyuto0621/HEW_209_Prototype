//#include "SceneManager.h"
////#include "Title.h"
//#include "SceneGame.h"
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
//SceneGame* g_pSceneGame;
//
//int g_soundVolumeFrame;
//
//// BGM
//IXAudio2SourceVoice* pSpeaker;
////XAUDIO2_BUFFER* g_TitleBGM;
//XAUDIO2_BUFFER* g_GameBGM;
//
//// プロトタイプ宣言 
//void ChangeScene(SceneState scene);
//
//bool InitSceneManager() {
//	g_pFade = new Fade();
//	//ChangeScene(SCENE_TITLE);
//	ChangeScene(SCENE_GAME);
//
//	g_soundVolumeFrame = 0;
//	return true;
//}
//void UninitSceneManager() {
//	// どのタイミングでゲームが終了するか分からないため、ステートに応じた終了処理を実行 
//	switch (g_sceneState) {
//	case SCENE_TITLE: /*UninitTitle();*/ break;
//	case SCENE_GAME:  
//		if (g_pSceneGame) { delete g_pSceneGame; g_pSceneGame = nullptr; }
//
//		break;
//	}
//
//	if (pSpeaker != nullptr)
//	{
//		pSpeaker->Stop();
//		pSpeaker->FlushSourceBuffers();
//		pSpeaker->DestroyVoice();
//		pSpeaker = nullptr;
//	}
//
//
//	if (g_pFade) {
//		delete g_pFade;
//		g_pFade = nullptr;
//	}
//}
//void UpdateSceneManager() {
//	g_pFade->Update();
//	//  フェードが終わったら切り替えを行う
//	if (g_pFade->IsFinish()) {
//		//  フェードアウトが終了していたら次のシーンへ切り替え
//		if (g_pFade->IsFadeOut()) {
//
//			ChangeScene(g_next);
//			g_next = SCENE_NONE;
//		}
//		//  フェードイン
//		else {
//			switch (g_sceneState) {
//			case SCENE_TITLE:
//				//if (ChangeTitle())
//				//	g_next = SCENE_GAME;
//				break;
//			case SCENE_GAME:  // 切り替えの判定は今後実装 
//				if (g_pSceneGame->ChangeSceneGame())
//					g_next = SCENE_TITLE;
//				break;
//			}
//
//			// 切り替え先のシーンが設定されていればシーンの切り替えを実行 
//			if (g_next != SCENE_NONE) {
//				//  切り替え時にフェードアウトの開始
//				g_pFade->Start(2.0f, true);
//				if (g_pFade->IsFinish())
//				{
//					if (g_pFade->IsFadeOut())
//					{
//						g_soundVolumeFrame = 0;
//						ChangeScene(g_next);
//					}
//				}
//			}
//
//			switch (g_sceneState) {
//			case SCENE_TITLE:
//
//				//UpdateTitle();
//				break;
//			case SCENE_GAME:
//				g_pSceneGame->Update();
//				break;
//			}
//		}
//	}
//	else if (g_pFade->IsFadeOut())
//	{
//		if (g_soundVolumeFrame < g_pFade->GetFadeTime() * FPS) // Fade開始で BGM volume調節
//			pSpeaker->SetVolume(1.0f - (0.5f * g_soundVolumeFrame / (g_pFade->GetFadeTime() * FPS))); // 100 -> 50%
//
//		g_soundVolumeFrame++;
//	}
//	else
//	{
//		if (g_soundVolumeFrame < g_pFade->GetFadeTime() * FPS) // Fade開始で BGM volume調節
//			pSpeaker->SetVolume(0.5f + (0.5f * g_soundVolumeFrame / (g_pFade->GetFadeTime() * FPS))); // 50 -> 100%
//
//		g_soundVolumeFrame++;
//	}
//}
//void DrawSceneManager() {
//	switch (g_sceneState) {
//	case SCENE_TITLE:/* DrawTitle(); */ break;
//	case SCENE_GAME:  g_pSceneGame->Draw(); break;
//	}
//	g_pFade->Draw();
//}
//SceneState GetCurrentScene()
//{
//	return g_sceneState;
//}
//void ChangeScene(SceneState scene) {
//	 //切り替える前に終了処理を呼び出す 
//	switch (g_sceneState) {
//		// ステートに応じてシーンごとの終了処理を呼び出す
//	//case SCENE_TITLE: UninitTitle();
//	//	if (pSpeaker != nullptr)
//	//	{
//	//		pSpeaker->Stop();
//	//		pSpeaker->FlushSourceBuffers();
//	//		pSpeaker->DestroyVoice();
//	//		pSpeaker = nullptr;
//	//	}
//	//	break;
//	case SCENE_GAME: 
//		if (g_pSceneGame) { delete g_pSceneGame; g_pSceneGame = nullptr; }
//		if (pSpeaker != nullptr)
//		{
//			pSpeaker->Stop();
//			pSpeaker->FlushSourceBuffers();
//			pSpeaker->DestroyVoice();
//			pSpeaker = nullptr;
//		}
//		break;
//	}
//
//	// このタイミングでシーンを切り替える 
//	g_sceneState = scene;
//	// 切り替えたシーンで初期化処理を呼び出す 
//	//bool result = false;
//	switch (g_sceneState) {
//		// ステートに応じてシーンごとの初期化処理を呼び出す
//	case SCENE_TITLE: 
//		/*result = InitTitle();*/
//		//g_TitleBGM = LoadSound("maou_bgm_piano39.mp3", true);
//		//pSpeaker = PlaySound(g_TitleBGM);
//		break;
//	case SCENE_GAME:
//		//result = g_pSceneGame->Init();
//		g_pSceneGame = new SceneGame();
//		//g_GameBGM = LoadSound("Assets/Sound/maou_bgm_orchestra_sinfonia01.mp3", true);
//		//pSpeaker = PlaySound(g_GameBGM);
//		break;
//	}
//	//if (!result) {
//	//	// 初期化に失敗したメッセージを表示
//	//	MessageBox(NULL, "ChangeSceneでのシーンの初期化失敗", "エラー", MB_OK);
//	//}
//
//	//  フェードインの開始
//	g_pFade->Start(2.0f, false);
//};