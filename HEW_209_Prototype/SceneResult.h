#pragma once

#include "Scene.h"
#include "Texture.h"

class SceneResult : public Scene
{
private:

    // 成功・失敗の背景画像
    Texture background;

    // S・A・B・Cのランク画像
    Texture ranks;

    // CAPTURED・TIME UP
    Texture heading;

    // 捕獲までの経過時間
    Texture timeLabel;

    // 残り時間
    Texture remainingLabel;

    // タイトルへ戻る案内
    Texture prompt;

    // ランク画像の切り出し番号
    // -1 = 失敗時（非表示）
    //  0 = S
    //  1 = A
    //  2 = B
    //  3 = C
    int cell = -1;

    // リザルト開始からの経過時間
    float age = 0.0f;

public:

    SceneResult();

    void Update() override;
    void Draw() override;
};