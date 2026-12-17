#include "EffectManager.h"
#include "DirectX.h"

// Effekseer関連はこのcpp内だけで使用する
#include <Effekseer.h>
#include <EffekseerRendererDX11.h>

namespace
{
    // エフェクトの最大インスタンス数
    constexpr int MaxInstances = 2000;

    // 最大描画矩形数
    constexpr int MaxSprites = 2000;

    // エフェクト管理
    Effekseer::ManagerRef g_manager;

    // DirectX11用レンダラー
    EffekseerRendererDX11::RendererRef g_renderer;
}

//----------------------------------------
// Effekseer初期化
//----------------------------------------
bool EffectManager::Init()
{
    // 二重初期化を防止
    if (g_manager && g_renderer)
        return true;

    // DirectX11のデバイス取得確認
    if (!GetDevice() || !GetContext())
    {
        OutputDebugStringA(
            "[Effekseer] DirectX Device Error\n");

        return false;
    }

    // DirectX11用レンダラー生成
    g_renderer =
        EffekseerRendererDX11::Renderer::Create(
            GetDevice(),
            GetContext(),
            MaxSprites);

    // レンダラー生成確認
    if (!g_renderer)
    {
        OutputDebugStringA(
            "[Effekseer] Renderer Create Failed\n");

        return false;
    }

    // エフェクト管理クラス生成
    g_manager =
        Effekseer::Manager::Create(MaxInstances);

    // 管理クラス生成確認
    if (!g_manager)
    {
        OutputDebugStringA(
            "[Effekseer] Manager Create Failed\n");

        Uninit();
        return false;
    }

    // ゲームに合わせて左手座標系に設定
    g_manager->SetCoordinateSystem(
        Effekseer::CoordinateSystem::LH);

    // スプライト描画機能を登録
    g_manager->SetSpriteRenderer(
        g_renderer->CreateSpriteRenderer());

    // テクスチャ読み込み機能を登録
    g_manager->SetTextureLoader(
        g_renderer->CreateTextureLoader());

    // 初期化成功
    OutputDebugStringA(
        "[Effekseer] Init OK\n");

    return true;
}

//----------------------------------------
// Effekseer終了処理
//----------------------------------------
void EffectManager::Uninit()
{
    // 再生中のエフェクトをすべて停止
    if (g_manager)
    {
        g_manager->StopAllEffects();
    }

    // 管理クラスの解放
    g_manager.Reset();

    // レンダラーの解放
    g_renderer.Reset();

    OutputDebugStringA(
        "[Effekseer] Uninit OK\n");
}