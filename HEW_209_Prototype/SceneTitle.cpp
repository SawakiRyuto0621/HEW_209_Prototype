
#include "SceneTitle.h"
#include "Sprite.h"
#include "Texture.h"
#include <Input.h>

// タイトル画像
static Texture* g_pTitleTexture = nullptr;

// 初期化処理
void InitSceneTitle()
{
    // タイトル画像を作成
    g_pTitleTexture = new Texture();

    // 画像読み込み
    HRESULT hr = g_pTitleTexture->Create("karititle.png");

    // 読み込み失敗時
    if (FAILED(hr))
    {
        delete g_pTitleTexture;
        g_pTitleTexture = nullptr;
    }
}

// 終了処理
void UninitSceneTitle()
{
    if (g_pTitleTexture != nullptr)
    {
        delete g_pTitleTexture;
        g_pTitleTexture = nullptr;
    }
}

// 更新処理
void UpdateSceneTitle()
{
    // Enterキーでゲーム開始
    if (IsKeyTrigger(VK_RETURN))
    {
        // ここにゲームシーンへの切り替え処理を書く
    }
}

// 描画処理
void DrawSceneTitle()
{
    if (g_pTitleTexture == nullptr)
        return;

    // テクスチャ設定
    Sprite::SetTexture(g_pTitleTexture);

    // 画面中央に配置
    Sprite::SetOffset(
        DirectX::XMFLOAT2(0.0f, 0.0f)
    );

    // 画面全体に表示（960×540）
    Sprite::SetSize(
        DirectX::XMFLOAT2(960.0f, 540.0f)
    );

    // UV設定
    Sprite::SetUVPos(
        DirectX::XMFLOAT2(0.0f, 0.0f)
    );

    Sprite::SetUVScale(
        DirectX::XMFLOAT2(1.0f, 1.0f)
    );

    // 描画
    Sprite::Draw();
}
