#pragma once
#include "FlightUI.h"
#include <chrono>
#include <cmath>

// ロード中の説明画面。画像と文字は初回起動時に準備し、再プレイでも使い回す。
class LoadingScreen final
{
    using Clock = std::chrono::steady_clock;
    Texture forest, pixel, mission, deadline, objective, loadingText, readyText, errorText;
    Clock::time_point firstDraw{};
    bool shown = false;

    // フェードイン完了後、説明がはっきり読める状態になってから計測する。
    float Seconds() const
    {
        if (!shown) return 0.f;
        return std::chrono::duration<float>(Clock::now() - firstDraw).count();
    }

public:
    LoadingScreen()
    {
        // 進捗バーと画像がない時の背景に使う白い1画素を生成する。
        constexpr std::uint32_t White = 0xffffffffu;
        pixel.Create(DXGI_FORMAT_R8G8B8A8_UNORM, 1, 1, &White);
        FlightUI::Load(forest, "Assets/Texture/Loading.png");

        // ゲーム内の制限時間を変更しても説明が食い違わないよう、秒数は固定しない。
        constexpr int LabelWidth = 1280, LabelHeight = 200;
        constexpr int CaptionSize = 62, HeadingSize = 114, ObjectiveSize = 116;
        const wchar_t* jp = L"Yu Gothic UI";
        FlightUI::Label(mission, L"M I S S I O N", LabelWidth, LabelHeight, CaptionSize);
        FlightUI::Label(deadline, L"制限時間内に", LabelWidth, LabelHeight, HeadingSize, jp);
        FlightUI::Label(objective, L"獲物を捕まえよう！", LabelWidth, LabelHeight, ObjectiveSize, jp);
        FlightUI::Label(loadingText, L"LOADING...", LabelWidth, LabelHeight, CaptionSize);
        FlightUI::Label(readyText, L"READY", LabelWidth, LabelHeight, CaptionSize);
        FlightUI::Label(errorText, L"読み込み失敗　Enter でタイトルへ", LabelWidth, LabelHeight, CaptionSize, jp);
    }

    // 前のプレイの表示時間を引き継がない。
    void Reset() { shown = false; }
    bool WasShown() const { return shown; }

    // 高速なPCでも説明を読める時間を確保する。読み込み時間もこの秒数に含める。
    bool CanLeave() const
    {
        constexpr float MinimumSeconds = 2.5f;
        return shown && Seconds() >= MinimumSeconds;
    }

    void Draw(float progress, bool failed, bool fullyVisible)
    {
        // 画面が見えた次の更新から重い処理を始める。描画と Present は既存の Main が担当。
        if (fullyVisible && !shown)
        {
            firstDraw = Clock::now();
            shown = true;
        }

        // FlightUI の仮想座標に合わせ、説明を左の暗い森に収める。
        constexpr float Width = 1600.f, Height = 900.f;
        constexpr float CenterX = 370.f, TextWidth = 640.f, TextHeight = 100.f;
        constexpr float MissionY = 235.f, LineOneY = 335.f, LineTwoY = 420.f;
        constexpr float StatusY = 630.f, BarY = 685.f;
        constexpr float BarWidth = 492.f, BarHeight = 8.f, Half = 0.5f;
        const DirectX::XMFLOAT4 mint{0.37f, 1.f, 0.86f, 1.f};
        const DirectX::XMFLOAT4 dark{0.02f, 0.09f, 0.13f, 1.f};
        const DirectX::XMFLOAT4 track{0.66f, 0.89f, 1.f, 0.22f};

        // 背景の読み込みに失敗しても、説明を暗い無地の上に表示する。
        if (forest.GetResource())
            FlightUI::Image(forest, Width*Half, Height*Half, Width, Height);
        else
            FlightUI::Image(pixel, Width*Half, Height*Half, Width, Height, dark);
        FlightUI::Text(mission, CenterX, MissionY, TextWidth, TextHeight, mint);
        FlightUI::Text(deadline, CenterX, LineOneY, TextWidth, TextHeight);
        FlightUI::Text(objective, CenterX, LineTwoY, TextWidth, TextHeight);

        // 失敗した状態で本編に進まず、戻り方を表示する。
        if (failed)
        {
            FlightUI::Text(errorText, CenterX, StatusY, TextWidth, TextHeight);
            return;
        }

        // 各工程の所要時間は異なるため、バーは完了した件数の割合を表す。
        constexpr float BaseAlpha = 0.82f, PulseAlpha = 0.18f, PulseSpeed = 5.f;
        const float alpha = BaseAlpha + PulseAlpha * std::sin(Seconds()*PulseSpeed);
        FlightUI::Text(progress >= 1.f ? readyText : loadingText, CenterX, StatusY,
                       TextWidth, TextHeight, {1.f, 1.f, 1.f, alpha});
        FlightUI::Image(pixel, CenterX, BarY, BarWidth, BarHeight, track);

        // 中心座標を移動してバーの左端を固定する。
        const float filled = BarWidth * progress;
        if (filled > 0.f)
            FlightUI::Image(pixel, CenterX - (BarWidth-filled)*Half, BarY, filled, BarHeight, mint);
    }
};
