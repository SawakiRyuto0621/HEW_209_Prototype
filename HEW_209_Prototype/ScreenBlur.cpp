#include "ScreenBlur.h"
#include "Sprite.h"
#include "DirectX.h"


// コンストラクタ
ScreenBlur::ScreenBlur()
    : m_pRenderTarget(nullptr)
    , m_pPixelShader(nullptr)
    , m_power(0.0f)
    , m_capturing(false)
    , m_ready(false)
{
}

// デストラクタ
ScreenBlur::~ScreenBlur()
{
    Uninit();
}

// 初期化
bool ScreenBlur::Init()
{
    Uninit();

    // 通常のレンダーターゲットを取得
    RenderTarget* screen = GetDefaultRTV();

    if (!screen)
        return false;

    // ブラー用レンダーターゲットの生成
    m_pRenderTarget = new RenderTarget();

    if (FAILED(m_pRenderTarget->Create(
        DXGI_FORMAT_R8G8B8A8_UNORM,
        screen->GetWidth(),
        screen->GetHeight())))
    {
        Uninit();
        return false;
    }

    // ラジアルブラー用ピクセルシェーダー
    const char* code = R"HLSL(

Texture2D sceneTex : register(t0);
SamplerState samp : register(s0);

cbuffer BlurParam : register(b0)
{
    float4 param;
};

float4 main(
    float4 pos : SV_POSITION,
    float2 uv : TEXCOORD0
) : SV_TARGET
{
    // 画面中央からの方向ベクトル
    float2 ray = uv - float2(0.5, 0.5);

    // 左右マスク
    float sideMask = smoothstep(
        0.18, 0.38, abs(ray.x)
    );

    // 後方マスク
    float rearMask = smoothstep(
        0.65, 0.95, uv.y
    );

    // 上部マスク
    float topMask = lerp(
    0.35, 1.0,
    smoothstep(0.30, 0.55, uv.y)
);

    // キャラクターの中心座標
    float2 playerCenter = float2(0.5, 0.75);

    // キャラクターの保護範囲
    float2 playerRay = uv - playerCenter;
    playerRay /= float2(0.18, 0.12);

    // キャラクターマスク
    float playerMask = smoothstep(
        1.0, 1.4, length(playerRay)
    );

    // 左右のブラー強度
   float sideAmount = sideMask * 0.38 * topMask;

    // 後方のブラー強度
    float rearAmount = rearMask * 0.26;

    // 左右と後方の強度を統合
    float blurAmount = max(
        sideAmount, rearAmount
    );

    // 最終的なブラー強度
   float amount = saturate(param.x)
             * blurAmount
             * playerMask;

    // 色の累積
    float3 color = float3(0.0, 0.0, 0.0);

    // 12回サンプリング
    [unroll]
    for (int i = 0; i < 12; ++i)
    {
        float t = i / 11.0;

        float2 sampleUV = clamp(
            uv - ray * amount * t,
            param.yz,
            1.0 - param.yz
        );

        color += sceneTex.Sample(
            samp, sampleUV
        ).rgb;
    }

    // 平均色を出力
    return float4(color / 12.0, 1.0);
}

)HLSL";


    // ピクセルシェーダーの生成
    m_pPixelShader = new PixelShader();

    if (FAILED(m_pPixelShader->Compile(code)))
    {
        Uninit();
        return false;
    }

    return true;
}

// 終了処理
void ScreenBlur::Uninit()
{
    End();

    m_ready = false;

    SAFE_DELETE(m_pRenderTarget);
    SAFE_DELETE(m_pPixelShader);
}

// 描画先をRenderTargetに変更
void ScreenBlur::Begin()
{
    m_ready = false;

    // ブラーが不要な場合は処理しない
    if (m_power <= 0.0f ||
        !m_pRenderTarget ||
        !m_pPixelShader)
    {
        return;
    }

    // テクスチャのバインドを解除
    ID3D11ShaderResourceView* empty = nullptr;

    GetContext()->PSSetShaderResources(
        0, 1, &empty
    );

    // 描画先を変更
    SetRenderTargets(
        1,
        &m_pRenderTarget,
        GetDefaultDSV()
    );

    // レンダーターゲットをクリア
    const float clear[4] = {
        0.0f, 0.0f, 0.0f, 1.0f
    };

    m_pRenderTarget->Clear(clear);

    // 深度バッファをクリア
    GetDefaultDSV()->Clear();

    m_capturing = true;
}

// 通常の画面に戻す
void ScreenBlur::End()
{
    if (!m_capturing)
        return;

    RenderTarget* screen = GetDefaultRTV();

    // 通常の描画先に戻す
    SetRenderTargets(
        1,
        &screen,
        GetDefaultDSV()
    );

    m_capturing = false;
    m_ready = true;
}

// ブラーの強さを設定
void ScreenBlur::SetPower(float power)
{
    m_power = power;

    // ブラーの強さを制限
    if (m_power < 0.0f)
    {
        m_power = 0.0f;
    }
    else if (m_power > 1.0f)
    {
        m_power = 1.0f;
    }
}

// ブラーをかけて描画
void ScreenBlur::Draw()
{
    if (!m_ready || m_capturing)
        return;

    m_ready = false;

    // 単位行列の作成
    DirectX::XMFLOAT4X4 identity;

    DirectX::XMStoreFloat4x4(
        &identity,
        DirectX::XMMatrixIdentity()
    );

    // シェーダーに渡すパラメータ
    DirectX::XMFLOAT4 param(
        m_power,
        0.5f / m_pRenderTarget->GetWidth(),
        0.5f / m_pRenderTarget->GetHeight(),
        0.0f
    );

    m_pPixelShader->WriteBuffer(0, &param);

    // 描画設定
    SetDepthTest(DEPTH_DISABLE);
    SetBlendMode(BLEND_NONE);
    SetCullingMode(D3D11_CULL_NONE);

    // シェーダー設定
    Sprite::SetVertexShader(nullptr);
    Sprite::SetPixelShader(m_pPixelShader);

    // 行列設定
    Sprite::SetWorld(identity);
    Sprite::SetView(identity);
    Sprite::SetProjection(identity);

    // 画面全体に描画する設定
    Sprite::SetOffset({ 0.0f, 0.0f });
    Sprite::SetSize({ 2.0f, 2.0f });

    Sprite::SetUVPos({ 0.0f, 0.0f });
    Sprite::SetUVScale({ 1.0f, 1.0f });

    Sprite::SetColor({
        1.0f, 1.0f, 1.0f, 1.0f
        });

    // レンダーターゲットをテクスチャとして使用
    Sprite::SetTexture(m_pRenderTarget);

    // ブラーを適用して描画
    Sprite::Draw();

    // テクスチャのバインドを解除
    ID3D11ShaderResourceView* empty = nullptr;

    GetContext()->PSSetShaderResources(
        0, 1, &empty
    );

    // 描画設定を戻す
    Sprite::SetTexture(nullptr);
    Sprite::SetPixelShader(nullptr);

    SetCullingMode(D3D11_CULL_BACK);
    SetBlendMode(BLEND_ALPHA);
}