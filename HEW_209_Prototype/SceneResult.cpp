#include "SceneResult.h"
#include "SceneManager.h"
#include "Input.h"
#include "Defines.h"
#include "FlightUI.h"
#include <cmath>
#include <cwchar>

SceneResult::SceneResult()
{
    using namespace FlightUI;

    // SceneManagerからゲーム結果を取得
    const auto& data = GetResultData();

    // =========================
    // 背景画像の読み込み
    // =========================

    Load(
        background,
        data.isSuccess
        ? "Assets/Texture/Success.png"
        : "Assets/Texture/Failure.png"
    );

    // =========================
    // 成功・失敗の見出し生成
    // =========================

    Label(
        heading,
        data.isSuccess
        ? L"CAPTURED"
        : L"TIME UP",
        1200, 220, 158
    );

    // タイトルへ戻る案内
    Label(
        prompt,
        L"ENTER    /    BACK TO TITLE",
        1100, 120, 62
    );

    // =========================
    // 捕獲成功時のみ生成
    // =========================

    if (data.isSuccess)
    {
        // ランク画像を読み込む
        Load(
            ranks,
            "Assets/Texture/Ranks.png"
        );

        // ランク画像の切り出し位置
        switch (data.rank)
        {
        case 'S':
            cell = 0;
            break;

        case 'A':
            cell = 1;
            break;

        case 'B':
            cell = 2;
            break;

        case 'C':
            cell = 3;
            break;
        }

        // 時間表示用の文字列
        wchar_t buf[80];

        // 捕獲までの時間
        std::swprintf(
            buf, 80,
            L"TIME       %.2f s",
            data.clearTime);

        Label(
            timeLabel,
            buf,
            1050, 140, 86);

        // 残り時間
        std::swprintf(
            buf, 80,
            L"LEFT       %.2f s",
            data.remainTime);

        Label(
            remainingLabel,
            buf,
            1050, 140, 86);
    }
}

void SceneResult::Update()
{
    // リザルト開始からの経過時間
    age += 1.0f / FPS;

    // Enterでタイトルへ戻る
    if (IsKeyTrigger(VK_RETURN))
    {
        RequestScene(SCENE_TITLE);
    }
}

void SceneResult::Draw()
{
    using namespace FlightUI;

    // =========================
    // 背景画像
    // =========================

    Image(
        background,
        800, 450,
        1600, 900
    );

    // =========================
    // CAPTURED・TIME UP
    // =========================

    Text(
        heading,
        392,
        cell < 0 ? 405.0f : 155.0f,
        660, 121,

        // 失敗時は水色・成功時は緑色
        cell < 0
        ? DirectX::XMFLOAT4(
            0.63f, 0.85f, 1.0f, 1.0f)
        : DirectX::XMFLOAT4(
            0.47f, 1.0f, 0.88f, 1.0f)
    );

    // =========================
    // 捕獲成功時のみ描画
    // =========================

    if (cell >= 0)
    {
        // ランク表示の進行度
        float p = std::fmin(
            1.0f,
            std::fmax(
                0.0f,
                (age - 0.32f) / 0.38f
            )
        );

        // 大きい状態から通常サイズへ縮小
        float size =
            362.0f *
            (1.0f +
                0.32f * (1.0f - p) * (1.0f - p));

        // ランク画像
        Image(
            ranks,
            392, 381,
            size, size,
            { 1, 1, 1, p },
            cell
        );

        // 捕獲までの時間
        Text(
            timeLabel,
            392, 607,
            525, 70
        );

        // 残り時間
        Text(
            remainingLabel,
            392, 679,
            525, 70
        );
    }

    // =========================
    // タイトルへ戻る案内
    // =========================

    float alpha =
        0.82f + 0.18f * std::sin(3.0f * age);

    Text(
        prompt,
        392, 805,
        550, 60,
        { 1, 1, 1, alpha }
    );
}