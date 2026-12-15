#include "SceneManager.h"
#include "SceneTitle.h"
#include "LoadingScreen.h"
#include "Input.h"
#include "SceneGame.h"
#include "SceneResult.h"
#include "Fade.h"
#include "FlightUI.h"
#include <cstdint>
#include "DirectX.h"
#include "Sprite.h"
#include <memory>
#include <cmath>

namespace
{
    std::unique_ptr<Scene> active;
    // Fade は進行時間のみを管理し、描画は FlightUI に統一する。
    Fade fade;
    std::unique_ptr<Texture> black;
    std::unique_ptr<Texture> bird;
    constexpr float ScreenWidthUI = 1600.0f;
    constexpr float ScreenHeightUI = 900.0f;
    constexpr float Half = 0.5f;
    constexpr char BirdPath[] = "Assets/Model/Fade.tga";
    ResultData resultData;
    SceneState current = SCENE_TITLE;
    SceneState pending = SCENE_TITLE;

    // ロード画面の素材は使い回し、本編のインスタンスはプレイごとに1つだけ準備する。
    std::unique_ptr<LoadingScreen> loading;
    std::unique_ptr<SceneGame> preparedGame;
    // 通常のシーン切り替え時間
    constexpr float FadeSeconds = 0.4f;
    // ロード完了後のゲーム開始フェードイン時間
    constexpr float GameFadeInSeconds = 2.0f;

    // 本編の描画が終わった後に呼ぶ。暗転時は全シーンで同じ黒画像を使う。
    void DrawTransition()
    {
        if (fade.IsFinish()) return;
        constexpr float centerY = ScreenHeightUI * Half;

        // FadeOld と同じ鳥の画像を右から左へ動かす。
        // 左半分が黒、右半分が鳥形に抜けているので、開始時は左側だけを映す。
        if (IsGameOpening() && bird)
        {
            // 元の縦横比を保ち、画像の高さを仮想画面に合わせる。
            const float width = ScreenHeightUI * static_cast<float>(bird->GetWidth())
                                / static_cast<float>(bird->GetHeight());
            const float progress = 1.0f - fade.GetRate();
            // 左端の境界を少し画面外に出し、繰り返しサンプリングによる線を防ぐ。
            constexpr float margin = 1.0f;
            const float x = width * Half - margin - width * progress;
            FlightUI::Image(*bird, x, centerY, width, ScreenHeightUI);
            return;
        }

        // 通常の暗転・明転と、鳥画像を読み込めなかった場合の代替表示。
        FlightUI::Image(*black, ScreenWidthUI * Half, centerY,
                        ScreenWidthUI, ScreenHeightUI, {1, 1, 1, fade.GetAlpha()});
    }

    // 暗転完了時に呼ぶ。ロード中だけ active は空で、専用の更新・描画を使う。
    void EnterScene(SceneState state)
    {
        active.reset();
        current = pending = state;
        switch (state)
        {
        case SCENE_LOADING:
            // タイトルを解放し、まず説明を描画する。まだモデルは読み込まない。
            loading->Reset();
            preparedGame = std::make_unique<SceneGame>(SceneGame::LoadMode::Staged);
            break;
        case SCENE_GAME:
            // 読み込み済みの本編を引き渡す。ここで再生成すると二重ロードになる。
            active = std::move(preparedGame);
            break;
        case SCENE_RESULT:
            active = std::make_unique<SceneResult>();
            break;
        case SCENE_TITLE:
            // 読み込み失敗から戻る場合も、途中まで生成したリソースを解放する。
            preparedGame.reset();
            active = std::make_unique<SceneTitle>();
            break;
        }
        // ゲーム開始時はゆっくり画面を明るくする
        if (current == SCENE_GAME)
        {
            fade.SetFade(GameFadeInSeconds, true);
        }
        else
        {
            // その他のシーンは通常のフェード時間を使用
            fade.SetFade(FadeSeconds, true);
        }
    }

    // 完全に表示されたロード画面を少なくとも1回描いた後、毎回1件だけ進める。
    void UpdateLoading()
    {
        if (!loading->WasShown()) return;
        if (preparedGame->LoadFailed())
        {
            if (IsKeyTrigger(VK_RETURN)) pending = SCENE_TITLE;
        }
        else if (!preparedGame->IsReady())
        {
            preparedGame->LoadNext();
            return; // 完了したフレームは満タンのバーを描く
        }
        else if (loading->CanLeave())
        {
            pending = SCENE_GAME;
        }
        if (pending != current) fade.Start(false);
    }
}

bool InitSceneManager()
{
    // 黒いフェードとロード用の画像を先に準備する。
    // 黒の不透明な1画素を拡大し、頂点カラーのアルファで濃さを制御する。
    constexpr std::uint32_t opaqueBlack = 0xff000000u;
    constexpr unsigned pixelSize = 1;
    black = std::make_unique<Texture>();
    if (FAILED(black->Create(DXGI_FORMAT_R8G8B8A8_UNORM, pixelSize, pixelSize, &opaqueBlack))
        || !black->GetResource())
    {
        black.reset();
        return false;
    }

    // DirectX 初期化後に一度だけ読み込む。失敗してもゲームは続行可能。
    bird = std::make_unique<Texture>();
    if (!FlightUI::Load(*bird, BirdPath) || !bird->GetWidth() || !bird->GetHeight())
        bird.reset();

    loading = std::make_unique<LoadingScreen>();
    EnterScene(SCENE_TITLE);
    return true;
}

void UninitSceneManager()
{
    active.reset();
    // ロード中に閉じても DirectX の終了前にすべて破棄する。
    preparedGame.reset();
    loading.reset();
    // DirectX の終了前に演出用のテクスチャも解放する。
    bird.reset();
    black.reset();
}

SceneState GetCurrentScene() { return current; }

void RequestScene(SceneState next)
{
    if (!active || pending != current) return;
    // SceneTitle 側の RequestScene(SCENE_GAME) をそのまま使えるようにする。
    if (current == SCENE_TITLE && next == SCENE_GAME)
        pending = SCENE_LOADING;
    else if ((current == SCENE_GAME && next == SCENE_RESULT) ||
             (current == SCENE_RESULT && next == SCENE_TITLE))
        pending = next;
}

// 開始カウントの更新と表示で同じ判定を使用する。リザルトへの暗転は含めない。
bool IsGameOpening()
{
    return current == SCENE_GAME && fade.IsFadeIn() && !fade.IsFinish();
}

void UpdateSceneManager()
{
    if (!loading) return;
    fade.Update();

    // 暗転中はタイトルの森だけを動かし、完了した時点で次の画面に渡す。
    if (fade.IsFadeOut())
    {
        if (fade.IsFinish()) EnterScene(pending);
        else if (current == SCENE_TITLE) active->Update();
        return;
    }

    // ロード中はプレイヤー、制限時間、開始カウントを更新しない。
    if (current == SCENE_LOADING)
    {
        UpdateLoading();
        return;
    }

    // 本編が完全に見えてから開始カウントを進める。
    if (IsGameOpening()) return;

    active->Update();

    // 次のシーンへの遷移要求があれば暗転を開始する
    if (pending != current && fade.IsFinish())
    {
        // ゲーム開始用のフェード時間を引き継がないようにする
        fade.SetFade(FadeSeconds, false);
    }
}

void DrawSceneManager()
{
    // 初期化されていなければ描画しない
    if (!loading) return;

    // ロード画面の描画
    if (current == SCENE_LOADING)
    {
        loading->Draw(
            preparedGame->LoadProgress(),
            preparedGame->LoadFailed(),
            fade.IsFadeIn() && fade.IsFinish()
        );
    }
    // フェード中も現在のシーンを描画する
    else if (active)
    {
        active->Draw();
    }

    // ゲーム画面を描画した後にフェードを重ねる
    DrawTransition();
}


void SetResultData(bool success,float clearTime,float remainTime)
{
    resultData.isSuccess=success;
    resultData.clearTime=std::fmax(0.f,clearTime);
    // 表示とランク判定の精度をそろえる。
    float left=success?std::round(std::fmax(0.f,remainTime)*100.f)/100.f:0.f;
    resultData.remainTime=left;
    resultData.rank=!success?'-':left>=90.f?'S':left>=60.f?'A':left>=30.f?'B':'C';
}

const ResultData& GetResultData() { return resultData; }
