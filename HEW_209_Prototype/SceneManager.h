#pragma once

// 既存のシーン番号を保つためロード画面は末尾に追加。
enum SceneState { SCENE_TITLE, SCENE_GAME, SCENE_RESULT, SCENE_LOADING };

bool InitSceneManager();
void UninitSceneManager();
void UpdateSceneManager();
void DrawSceneManager();
SceneState GetCurrentScene();

// ゲーム開始時のフェード中だけ true を返す。
bool IsGameOpening();

// 更新中にシーンを破棄しないよう、ここでは遷移先だけを予約する。
void RequestScene(SceneState next);

// Game の破棄後も必要な値だけを保持する。
struct ResultData
{
    bool isSuccess=false;
    float clearTime=0;
    float remainTime=0;
    char rank='-';
};
void SetResultData(bool success,float clearTime,float remainTime);
const ResultData& GetResultData();
