// SceneTitle が Flight を所有し、毎フレームの処理を委譲する。
// 入力や動きは Update → Step、画面への描画は Draw → Render を参照。
// 文字と画像を描く共通処理は FlightUI.h、暗転とシーンの破棄は SceneManager.cpp にある。

#include "SceneTitle.h"
#include "SceneManager.h"
#include "Camera.h"
#include "Input.h"
#include "Defines.h"
#include "Ground.h"
#include "ShaderList.h"
#include "FlightUI.h"
#include <cmath>
#include <cfloat>

namespace
{
using namespace DirectX;
constexpr float diveSeconds = 2.15f; //Gameへの切り替えを予約するまでの秒数
constexpr float cruiseHeight = 30.0f;// 待機時の鳥の基準高度
float smooth(float p) { return p*p*(3.f-2.f*p); }// 進行度を受け取り、開始時と終了時に動きが緩やかになるように補間

// 飛行中は斜め後ろから追尾し、降下後は CameraPlayer の初期配置に合わせる。
class TitleCamera final : public Camera
{
public:
    // 鳥の中心座標
    XMFLOAT3 bird={0,cruiseHeight,0};

    float clock = 0; //タイトル開始からの秒数
    float progress = 0; //急降下の進行度

    void Update() override
    {
        float k = smooth(progress);//降下後の姿勢への移行量
        float plunge = std::sin(XM_PI*progress);//降下の中間だけ 1 になり、終点で 0 に戻る
        float side = (1 - k)*(2.1f + 1.25f * std::sin(clock * 0.43f));// 飛行中はカメラを左右に揺らす
      
        m_pos= { bird. x + side, bird.y + 3.f + 4.7f * plunge,
                 bird. z - 8.0f + 1.9f * (1 - k) + 2.7f * plunge};  // 降下の途中は鳥の上方に回り込み、最後に鳥の上方 3、後方 8 へ戻す。

        m_look = { bird.x,bird.y + 0.72f * (1 - k),bird.z + 0.7f * plunge }; // 注視点を鳥の少し上から中心へ移す
       
        m_fovy = XMConvertToRadians(49.f + 11.f * k + 15.f * plunge); // 縦画角を 49 度から始め、降下中に広げて速度感を出し、本編の 60 度に合わせる。
       
        // カメラから描画できる最遠距離と最近距離
        m_far=155.f;
        m_near=0.12f;
    }
};

// Falcon の Params と下の定数バッファの並びを一致させる。
// motion の x は秒数、y は翼を畳む強さ、z は翼幅の半分、w は左右の中心。
// HLSL 内のコメントは実行時にコンパイラへ渡るため英数字で記載する。
// 翼の付け根は固定し、翼端ほど大きく回転させる。
// 投影前のモデル空間で変形。急降下中は翼を尾側へ引き寄せる。

const char* wingCode=R"HLSL(
cbuffer Flight : register(b0) {
    float4x4 world;
    float4x4 view;
    float4x4 proj;
    float4 motion; // time, dive, half span, center X
};
// V is a model vertex. O carries the clip position, normal, UV, color and world position.
struct V {float3 p:POSITION;float3 n:NORMAL0;float2 uv:TEXCOORD0;float4 c:COLOR0;};
struct O {float4 p:SV_POSITION;float3 n:NORMAL0;float2 uv:TEXCOORD0;float4 c:COLOR0;float4 wp:POSITION0;};
O main(V v) {
    O o;
    // Measure lateral distance from the center. The wing tip is at u = 1.
    float x=v.p.x-motion.w;
    float u=saturate(abs(x)/motion.z);
    // Keep the torso rigid and ease into wing movement beyond the shoulder.
    float arm=max(0.0,abs(x)-motion.z*0.17);
    float weight=smoothstep(0.15,0.48,u);
    // Delay the beat at the tips. Fade the beat into a swept pose during the dive.
    float beat=sin(motion.x*10.5-u*0.92);
    float a=weight*(0.38*beat*(1-motion.y)+0.16*motion.y);
    float sweep=motion.y*weight*0.91;
    // Split the wing displacement into upward and backward components.
    float rise=arm*sin(a);
    float back=arm*cos(a)*sin(sweep);
    // Mirror the change in projected span on the two sides of the body.
    v.p.x-=sign(x)*arm*(1-cos(a)*cos(sweep));
    // Match Player.cpp rotation (X -45, Y 180).
    v.p.y+=(rise-back)*0.707107;
    v.p.z+=(rise+back)*0.707107;
    // Approximate the normal change so the wing lighting follows the motion.
    v.n.x-=sign(x)*sin(a)*v.n.y;
    // Transform the deformed vertex from model space to world space and then clip space.
    o.wp=mul(float4(v.p,1),world);
    o.p=mul(mul(o.wp,view),proj);
    o.n=normalize(mul(v.n,(float3x3)world));
    o.uv=v.uv; o.c=v.c;
    return o;
}
)HLSL";

// 【スギのピクセルシェーダー】Forest がメッシュごとに幹または葉の色画像を t0 に渡す。
// 遠景の木を空の色になじませ、描画範囲端での出現を目立たなくする。
const char* pineCode=R"HLSL(
Texture2D image:register(t0);
SamplerState samp:register(s0);
float4 main(float4 p:SV_POSITION,float3 n:NORMAL0,float2 uv:TEXCOORD0,float4 color:COLOR0,float4 wp:POSITION0):SV_TARGET {
    // Discard nearly transparent texels so leaf cutouts do not hide the background.
    float4 albedo=image.Sample(samp,uv);
    clip(albedo.a-0.3);
    // Combine a minimum ambient term with directional light and a subtle green tint.
    float light=0.58+0.47*saturate(dot(normalize(n),float3(-0.44,0.82,-0.36)));
    float3 rgb=albedo.rgb*light*float3(0.86,1.04,0.91);
    // Blend toward the haze color as world Z increases from 32 to 118.
    float fog=smoothstep(32,118,wp.z);
    return float4(lerp(rgb,float3(0.60,0.78,0.80),fog*0.87),1);
}
)HLSL";

// 【木の配置】整数 ID から毎回同じ 0～1 の値を作る。
// 毎フレーム乱数を引き直すと、木の位置や高さが描画のたびに変わってしまう。
float noise(unsigned n)
{
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; n^=n>>16;
    return (n&65535u)/65535.f;
}
}

// タイトルの開始から終了まで使うデータをまとめて管理する。
// タイトルに戻ると新しい Flight が作られ、急降下の状態も初期値に戻る。
struct SceneTitle::Flight
{
    TitleCamera camera; // カメラは鳥の位置、時間、降下の進行度も保持する。
    Ground ground;
    Model bird, pine;   // 鳥とスギを各 1 モデルだけ読み込む。森は同じスギを異なる行列で繰り返し描く。

    VertexShader wings; // 鳥の頂点変形
    PixelShader leaves; // 幹と葉の色・霧を担当
    Texture sky, logo, enter, bark, needles; // 空、タイトルロゴ、Enter 案内、幹、葉の順。案内は文字から生成

    // diving は入力済みフラグ。残りのフラグは各素材やシェーダーの利用可否を表す。
    bool diving = false, birdOK = false, pineOK = false, wingOK = false;

    float elapsed = 0; //急降下の経過秒数
    float distance = 0; // 森の移動量
    float halfSpan = 1.14f; // 翼の変形基準
    float center = 0;       // 翼の変形基準

    XMFLOAT3 base={}; // スギの配置基準
    float treeHeight=1; // 拡大縮小する前のモデルの高さ

    // 初シーン生成時に一度だけ素材を読み込み、モデルの寸法を測る。
    Flight()
    {
        FlightUI::Load(sky, "Assets/Model/sky.jpg");
        FlightUI::Load(logo, "Assets/Texture/TitleLogo.png");

        // 幅 1040、高さ 138 の画像に文字を描く。画面上の表示サイズは Render で指定する。
        FlightUI::Label(enter, L"PRESS  ENTER", 1040, 138, 89);

        // 俯瞰時に森の下から地面の端が見えにくいよう、広い地面を配置する。
        ground.SetPos(0, -0.4f, 45);
        ground.SetScale(280, 0.5f, 260);

        // 本編と同じ鳥の FBX を同じ読み込み倍率で使う。
        birdOK = bird.Load("Assets/Model/falcon2.fbx", 0.03f);
        if (!birdOK) MessageBoxA(nullptr, "falcon2.fbx", "WIND RUSH", MB_OK);

        // すべてのメッシュから左右端の X 座標を探す。中心が原点からずれたモデルにも対応する。
        float lo = FLT_MAX, hi = -FLT_MAX;
        if(birdOK) for(unsigned i = 0; i < bird.GetMeshNum();++i)
            for (const auto& v : bird.GetMesh(i)->vertices)
            {
                lo = std::fmin(lo, v.pos.x); hi = std::fmax(hi, v.pos.x);
            }

        // 有効な幅が取れない場合は初期値を使い、シェーダーでのゼロ除算を避ける。
        if (hi > lo) {
            halfSpan = (hi - lo) * 0.5f; center = (hi + lo) * 0.5f;}

        // コンパイル失敗時は Falcon で通常の頂点シェーダーに切り替えて滑空させる。
        wingOK = SUCCEEDED(wings.Compile(wingCode));
        if (!wingOK) OutputDebugStringA("Title wing shader failed. Using glide.\n");

        // スギ本体、幹と葉の画像、専用シェーダーがすべて準備できた時だけ森を描く。
        pineOK = pine.Load("Assets/Model/tree/sugi.fbx", 1.f, Model::None)
            && FlightUI::Load(bark, "Assets/Model/tree/sugi_aiStandardSurface2_BaseColor.png")
            && FlightUI::Load(needles, "Assets/Model/tree/sugi_aiStandardSurface3_BaseColor.png")
            && SUCCEEDED(leaves.Compile(pineCode));
        if(pineOK)
        {
            // FBXの原点が幹の中心からずれているので全メッシュから補正する。
            XMFLOAT3 a(FLT_MAX, FLT_MAX, FLT_MAX), b(-FLT_MAX, -FLT_MAX, -FLT_MAX);
            for(unsigned i = 0;i < pine.GetMeshNum();++i)
                for(const auto& v:pine.GetMesh(i)->vertices)
                {
                    a.x = std::fmin(a.x, v.pos.x); b.x = std::fmax(b.x, v.pos.x);
                    a.y = std::fmin(a.y, v.pos.y); b.y = std::fmax(b.y, v.pos.y);
                    a.z = std::fmin(a.z, v.pos.z); b.z = std::fmax(b.z, v.pos.z);
                }
            // 高さが正なら、外接ボックスの底面中央を配置基準として保存する。
            pineOK=b.y>a.y;
            if (pineOK) { base = { (a.x + b.x) * 0.5f,a.y,(a.z + b.z) * 0.5f }; treeHeight = b.y - a.y; }
        }
        if(!pineOK) MessageBoxA(nullptr,"Check sugi.fbx and tree shader","WIND RUSH",MB_OK);
        // 最初の Update より先に Draw が呼ばれても正しい視点で描けるようにする。
        camera.Update();
    }

    // 更新処理
    void Step()
    {
        // 固定時間で進める
        constexpr float dt = 1.f / FPS;
        // 最初の Enter 入力で降下を開始する
        if (!diving && IsKeyTrigger(VK_RETURN)) diving = true;
        if (diving) elapsed += dt;
        camera.clock += dt; // 羽ばたきや文字の明滅に使う時間は、待機中も進行

        // 降下完了後は進行度を 1 に固定
        float p = camera.progress = std::fmin(1.f, elapsed / diveSeconds);
        float k = smooth(p);

        // 横揺れと上下動を弱め、最終的に本編の開始位置 (0, 1.5, 0) へ合わせる。
        camera.bird.x = 1.15f * std::sin(camera.clock * 0.72f) * (1 - k);
        camera.bird.y = 1.5f + (cruiseHeight - 1.5f + 0.32f * std::sin(camera.clock * 1.9f)) * (1 - k);

        // 森を後方へ送って長時間の待機でも座標精度を保つ。
        // 移動速度を毎秒 9 から 37 に上げる。6 間隔 × 256 行の周期で距離を折り返す。
        distance = std::fmod(distance + dt * (9.f + 28.f * k), 1536.f);

        // 鳥の新しい位置を基準に視点を計算してから遷移を判定する。
        camera.Update();

        // ここでは遷移を予約するだけ。暗転完了後に SceneManager がタイトルを破棄する。
        if (p >= 1.f) RequestScene(SCENE_GAME);
    }

    // 森の描画
    void Forest()
    {
        if (!pineOK) return;
        // 現在の行より 2 行手前から計 23 行分を描画候補にする。
        int first = static_cast<int>(distance / 6.f) - 2;
        ShaderList::GetVS(ShaderList::VS_WORLD)->Bind();
        for (int row = first; row < first + 23; ++row)
        {
            // 行の基準座標から進んだ距離を引き、森が手前へ流れるようにする。
            float z = row * 6.f - distance;
            for (int col = -10; col <= 10; ++col)
            {
                if (!col) continue; // 中央を飛行コースとして空ける
                // 行番号の下位 8 ビットを使い、256 行で同じ配置に戻す。列ごとに固有の ID を作る。
                unsigned id = (static_cast<unsigned>(row) & 255u) * 64u + unsigned(col + 10);
                // 左右の間隔は 5.6。最大で左右 1.4 ずらして格子状の並びを崩す。
                float x = col * 5.6f + 2.8f * (noise(id) - 0.5f);
                // 近くで左右に大きく外れた木を省く。奥ほど描画候補の幅を広げる。
                if (std::fabs(x) > 23.f + std::fmax(z, 0.f) * 1.4f) continue;
                // 高さ、回転、奥行きには別々の ID を使い、同じ変化が繰り返されるのを防ぐ。
                float height = 14.f + 10.f * noise(id + 20000);
                float s = height / treeHeight;
                // 根元を原点へ移動 → 幅を広げて拡縮 → Y 軸回転 → 最終位置に配置する。
                auto world = XMMatrixTranslation(-base.x, -base.y, -base.z)
                    * XMMatrixScaling(s * 1.5f, s, s * 1.5f)
                    * XMMatrixRotationY(noise(id + 40000) * XM_2PI)
                    * XMMatrixTranslation(x, -0.25f, z + 4.f * noise(id + 60000));
                // 本編のシェーダーと同じ規約で、転置したワールド行列を渡す。
                XMFLOAT4X4 w;
                XMStoreFloat4x4(&w, XMMatrixTranspose(world));
                ShaderList::SetWorld(w);
                for (unsigned i = 0; i < pine.GetMeshNum(); ++i)
                {
                    auto m = pine.GetMesh(i);
                    if (!m->pMesh) continue;
                    // このスギの FBX ではマテリアル 0 が幹、それ以外が葉。モデル変更時の確認箇所。
                    leaves.SetTexture(0, m->materialID == 0 ? &bark : &needles);
                    leaves.Bind();
                    m->pMesh->Draw();
                }
            }
        }
    }

    // 鳥の描画
    void Falcon()
    {
        if (!birdOK) return;
        // dive は降下中間で最大、完了時に 0。降下が終わると翼を再び広げる。
        float p = camera.progress, k = smooth(p), dive = std::sin(XM_PI * p);
        float size = 1.5f + 0.40f * (1 - k);

        // 最後の倍率は本編と同じ (1.5, 3, 1)。FBX の向きを補正してから前傾と左右の傾きを付ける。
        auto w = XMMatrixScaling(size, 1.6f + 1.4f * k, 1.4f - 0.4f * k)
            * XMMatrixRotationX(-XM_PIDIV4) * XMMatrixRotationY(XM_PI)
            * XMMatrixRotationX(0.86f * dive)
            * XMMatrixRotationZ(0.13f * std::sin(camera.clock * 1.1f) * (1 - k) - 0.19f * dive)
            * XMMatrixTranslation(camera.bird.x, camera.bird.y, 0);

        // 頂点シェーダーの b0 に渡すデータ。行列 3 個と float4 1 個を HLSL と同じ順に並べる。
        struct Params { XMFLOAT4X4 world, view, proj; XMFLOAT4 motion; } buf;
        XMStoreFloat4x4(&buf.world, XMMatrixTranspose(w));

        // Camera の取得関数は既定で転置済みの行列を返すため、ここでは再転置しない。
        buf.view = camera.GetViewMatrix(); buf.proj = camera.GetProjectionMatrix();
        buf.motion = { camera.clock,dive,halfSpan,center };

        // 翼のシェーダーが使えない場合も標準の VS_WORLD に行列を設定して鳥を表示する。
        if (wingOK) wings.WriteBuffer(0, &buf);
        else ShaderList::SetWorld(buf.world);
        bird.SetVertexShader(wingOK ? &wings : ShaderList::GetVS(ShaderList::VS_WORLD));
        // 鳥の色と光の計算は本編と同じランバート反射のシェーダーを使う。
        bird.SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT));
        for(unsigned i=0;i<bird.GetMeshNum();++i)
        {
            const auto* mesh = bird.GetMesh(i);
            // 無効なメッシュや範囲外のマテリアルを飛ばし、有効な部品ごとに材質を設定する。
            if (!mesh->pMesh || mesh->materialID >= bird.GetMaterialNum()) continue;
            ShaderList::SetMaterial(*bird.GetMaterial(mesh->materialID));
            bird.Draw(i);
        }
    }

    // 描画 空の画像 → 地面 → 森 → 鳥 → タイトルロゴ → Enter
    void Render()
    {
        FlightUI::Image(sky, 800, 450, 1600, 900);

        // 2D の空を描いた後、3D 用の視点と投影行列を設定する。
        ShaderList::SetView(camera.GetViewMatrix());
        ShaderList::SetProjection(camera.GetProjectionMatrix());
        SetSamplerState(SAMPLER_LINEAR);
        SetDepthTest(DEPTH_ENABLE);
        ground.Draw();

        // 葉や翼の裏側が消えないよう一時的に両面を描き、終わったら背面を除外する。
        SetCullingMode(D3D11_CULL_NONE);
        Forest();
        Falcon();
        SetCullingMode(D3D11_CULL_BACK);

        // Enter を押してから 0.42 秒かけてロゴだけを透明にする。画面全体の暗転は別処理。
        float a = std::fmax(0.f, 1.f - elapsed / 0.42f);
        if (a > 0) FlightUI::Image(logo, 800, 182, 700, 350, { 1,1,1,a });

        // 入力前だけ案内を表示する。透明度は 0.64～1.0 の範囲で周期的に変化する。
        if (!diving) FlightUI::Text(enter, 800, 798, 520, 69,
            { 1,1,1,0.82f + 0.18f * std::sin(camera.clock * 3.6f) });
    }
};

// 生成時に Flight を作り、破棄時は unique_ptr に解放を任せる。
SceneTitle::SceneTitle():flight(std::make_unique<Flight>()) {}
SceneTitle::~SceneTitle() = default;

// SceneManager から呼ばれる更新と描画を、それぞれ Flight の担当関数へ渡す。
void SceneTitle::Update() { flight->Step(); }
void SceneTitle::Draw() { flight->Render(); }
