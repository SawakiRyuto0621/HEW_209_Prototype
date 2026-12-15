#pragma once

enum SceneState { SCENE_TITLE, SCENE_GAME, SCENE_RESULT };

// ゲーム終了時の情報
struct ResultData
{
    bool isSuccess = false;  // 捕獲成功
    float clearTime = 0.0f; // 捕獲までの経過時間
    float remainTime = 0.0f;// 残り時間
    char rank = '-';        // 評価ランク
};

// リザルト情報の保存
void SetResultData(
    bool success,
    float clearTime,
    float remainTime);

// リザルト情報の取得
const ResultData& GetResultData();

bool InitSceneManager();
void UninitSceneManager();
void UpdateSceneManager();
void DrawSceneManager();
SceneState GetCurrentScene();

// 更新中にシーンを破棄しないよう、ここでは遷移先だけを予約する。
void RequestScene(SceneState next);

