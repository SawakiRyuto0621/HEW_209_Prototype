#include "SceneManager.h"
#include "SceneTitle.h"
#include "SceneGame.h"
#include "SceneResult.h"
#include "FadeBlack.h"
#include "DirectX.h"
#include "Sprite.h"
#include <memory>
#include <cmath>

namespace
{
    std::unique_ptr<Scene> active;
    std::unique_ptr<PixelShader> solid;
    FadeBlack fade;
    SceneState current = SCENE_TITLE;
    SceneState pending = SCENE_TITLE;

    // Gameを破棄した後もリザルト情報を保持する
    ResultData resultData;

    // 旧シーンのデストラクタを実行してから次を生成する。
    void EnterScene(SceneState state)
    {
        active.reset();
        current = pending = state;
        switch (state)
        {
        case SCENE_TITLE:  active = std::make_unique<SceneTitle>(); break;
        case SCENE_GAME:   active = std::make_unique<SceneGame>(); break;
        case SCENE_RESULT: active = std::make_unique<SceneResult>(); break;
        }
        fade.SetFade(0.4f, true);
    }
}

bool InitSceneManager()
{
    // テクスチャの有無に関係なく文字と暗転を描けるようにする。
    solid = std::make_unique<PixelShader>();
    if (FAILED(solid->Compile("float4 main(float4 c : COLOR0) : SV_TARGET { return c; }")))
        return false;
    EnterScene(SCENE_TITLE);
    return true;
}

void UninitSceneManager()
{
    active.reset();
    solid.reset();
}

SceneState GetCurrentScene() { return current; }

void RequestScene(SceneState next)
{
    if (!active || pending != current) return;
    if ((current == SCENE_TITLE && next == SCENE_GAME) ||
        (current == SCENE_GAME && next == SCENE_RESULT) ||
        (current == SCENE_RESULT && next == SCENE_TITLE))
        pending = next;
}

void UpdateSceneManager()
{
    if (!active) return;
    fade.Update();
    if (fade.IsFadeOut())
    {
        // フェード完了後にシーンを切り替える
        if (fade.IsFinish())
        {
            EnterScene(pending);
        }
        // タイトルの暗転中も森の移動を継続
        else if (current == SCENE_TITLE)
        {
            active->Update();
        }

        return;
    }
    // Game 内の開始カウントと演出は従来どおり SceneGame が担当する。
    active->Update();
    if (pending != current && fade.IsFinish()) fade.Start(false);
}

void DrawSceneManager()
{
    if (!active)
        return;

    // 現在のシーンを描画
    active->Draw();

    // フェード中のみ描画
    if (!fade.IsFinish())
    {
        // 半透明描画の設定
        SetBlendMode(BLEND_ALPHA);
        SetCullingMode(D3D11_CULL_NONE);

        // フェード用シェーダー
        Sprite::SetVertexShader(nullptr);
        Sprite::SetPixelShader(solid.get());
        Sprite::SetOffset({ 0, 0 });

        // フェード描画
        fade.Draw();

        // 描画設定を戻す
        SetCullingMode(D3D11_CULL_BACK);
        Sprite::SetPixelShader(nullptr);
    }
}


void SetResultData(
    bool success,
    float clearTime,
    float remainTime)
{
    // 捕獲結果
    resultData.isSuccess = success;

    // 経過時間がマイナスにならないようにする
    resultData.clearTime =
        std::fmax(0.0f, clearTime);

    // 残り時間を小数点以下2桁に丸める
    float left = success
        ? std::round(
            std::fmax(0.0f, remainTime) * 100.0f
        ) / 100.0f
        : 0.0f;

    resultData.remainTime = left;

    // ランク判定
    if (!success)
        resultData.rank = '-';
    else if (left >= 90.0f)
        resultData.rank = 'S';
    else if (left >= 60.0f)
        resultData.rank = 'A';
    else if (left >= 30.0f)
        resultData.rank = 'B';
    else
        resultData.rank = 'C';
}
const ResultData& GetResultData()
{
    return resultData;
}

