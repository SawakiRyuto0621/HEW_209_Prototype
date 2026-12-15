// 木の管理クラス
// モデル共有・描画・衝突判定・隙間加速

#include "TreeManager.h"
#include "TreeDefinition.h"
#include "StageChip.h"
#include "ShaderList.h"

#include <cstdio>
#include <cfloat>
#include <cmath>    //距離計算・絶対値計算
#include <utility>  //モデル配列の移動
namespace
{
    // パーティクルを処理する距離
    constexpr float WindVisibleDistance = 80.0f;

    // 両端の木の描画密度
    // 1：通常、2：2倍、3：3倍
    constexpr int EdgeTreeDensity = 3;

    // 不正な密度設定を防止
    static_assert(EdgeTreeDensity >= 1, "Invalid edge tree density");

    // マップ中央から左右の端までの距離
    constexpr float MapHalfWidth =
        (StageChip::Columns - 1) * StageChip::PitchX() * 0.5f;

    // 座標判定の浮動小数点誤差を許容
    constexpr float EdgePositionTolerance = 0.01f;

    // 背景用の木を追加する間隔
    constexpr float EdgeTreeSpacing =
        StageChip::Length() / StageChip::Rows / EdgeTreeDensity;

    // 現在のチップを基準に、前後に描画する枚数を指定する
    constexpr int DrawChipsBehind = 1;
    constexpr int DrawChipsAhead = 3;

    // チップの先頭Zを基準に判定するため、再配置後の配列順に依存しない
    bool IsTreeChipVisible(float chipZ, float playerZ)
    {
        constexpr float length = StageChip::Length();

        // プレイヤーが次のチップに入った瞬間に描画範囲を切り替える
        const float firstPlayerZ = chipZ - DrawChipsAhead * length;
        const float endPlayerZ = chipZ + (DrawChipsBehind + 1) * length;
        return firstPlayerZ <= playerZ && playerZ < endPlayerZ;
    }
}

// 描画に使う頂点と同じ座標系で、モデルごとに初回だけ測定する。
bool TreeManager::CalculateGeometry(Model& model, float targetHeight, TreeGeometry& result)
{
    if (!std::isfinite(targetHeight) || targetHeight <= 0.0f) return false;

    const unsigned int count = model.GetMeshNum();
    float minY = FLT_MAX, maxY = -FLT_MAX;

    // 幹と葉が別メッシュでも、根元から葉の先までを全高とする。
    for (unsigned int i = 0; i < count; ++i)
    {
        const auto* mesh = model.GetMesh(i);
        if (!mesh) return false;
        for (const auto& vertex : mesh->vertices)
        {
            const auto& p = vertex.pos;
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                return false;
            if (p.y < minY) minY = p.y;
            if (p.y > maxY) maxY = p.y;
        }
    }
    if (maxY <= minY) return false;  // 頂点なし、または高さゼロ
    const float height = maxY - minY;
    if (!std::isfinite(height)) return false;
    const float scale = targetHeight / height;
    if (!std::isfinite(scale) || scale <= 0.0f) return false;

    // 下端1%の頂点だけで底面の中心を求め、枝の張り出しを除く。
    // 平均値ではなく範囲の中心を使い、重複頂点の影響を避ける。
    const float baseTop = minY + height * 0.01f;
    float minX = FLT_MAX, maxX = -FLT_MAX;
    float minZ = FLT_MAX, maxZ = -FLT_MAX;
    for (unsigned int i = 0; i < count; ++i)
    {
        const auto* mesh = model.GetMesh(i);
        for (const auto& vertex : mesh->vertices)
        {
            const auto& p = vertex.pos;
            if (p.y > baseTop) continue;
            if (p.x < minX) minX = p.x;
            if (p.x > maxX) maxX = p.x;
            if (p.z < minZ) minZ = p.z;
            if (p.z > maxZ) maxZ = p.z;
        }
    }
    result = { minX * 0.5f + maxX * 0.5f, minY,
               minZ * 0.5f + maxZ * 0.5f, height, scale };
    return true;
}

// 木の共有モデルの初期化
bool TreeManager::Initialize()
{
    // 既にすべてのモデルが読み込まれている場合
    // 再読み込みを行わない
    bool loaded = true;

    for (const auto& model : m_models)
    {
        if (!model)
        {
            loaded = false;
            break;
        }
    }

    if (loaded)
    {
        return true;
    }

// ========================================================
// 木専用のピクセルシェーダー
// ========================================================

    auto treePS = std::make_unique<PixelShader>();

    const char* code = R"HLSL(

Texture2D treeColor : register(t0);
SamplerState treeSampler : register(s0);

// ========================================================
// Lighting parameters
// ========================================================

// 光の方向
static const float3 LIGHT_DIRECTION =
    float3(-0.44f, 0.82f, -0.36f);

// 光が当たっていない部分の基本的な明るさ
static const float AMBIENT_POWER = 0.58f;

// 光が当たった部分の明るさ
static const float DIFFUSE_POWER = 0.47f;

// 木全体の色味補正
static const float3 TREE_COLOR =
    float3(0.86f, 1.04f, 0.91f);

// 透明部分の判定基準
static const float ALPHA_CUTOFF = 0.3f;

// ========================================================
// Fog parameters
// ========================================================

// 霧がかかり始める奥行き
static const float FOG_START = 32.0f;

// 霧が最大になる奥行き
static const float FOG_END = 118.0f;

// 霧の強さ
static const float FOG_POWER = 0.87f;

// 霧の色
static const float3 FOG_COLOR =
    float3(0.60f, 0.78f, 0.80f);

// ========================================================
// Vertex shader output
// ========================================================

struct PS_IN
{
    float4 pos    : SV_POSITION;
    float3 normal : NORMAL0;
    float2 uv     : TEXCOORD0;
    float4 color  : COLOR0;
    float4 wPos   : POSITION0;
};

// ========================================================
// Pixel shader
// ========================================================

float4 main(PS_IN input) : SV_TARGET
{
    // ----------------------------------------------------
    // 1. テクスチャの色を取得
    // ----------------------------------------------------

    float4 albedo =
        treeColor.Sample(treeSampler, input.uv);

    // 透明な部分は描画しない
    clip(albedo.a - ALPHA_CUTOFF);

    // ----------------------------------------------------
    // 2. 法線の正規化
    // ----------------------------------------------------

    float3 normal = normalize(input.normal);

    // ----------------------------------------------------
    // 3. 光の当たり具合を計算
    // ----------------------------------------------------

    // 面の向きと光の方向から明るさを求める
    float diffuse = saturate(
        dot(normal, LIGHT_DIRECTION)
    );

    // 環境光と拡散光を合成
    float light =
        AMBIENT_POWER +
        DIFFUSE_POWER * diffuse;

    // ----------------------------------------------------
    // 4. 木の色味を調整
    // ----------------------------------------------------

    float3 rgb =
        albedo.rgb *
        light *
        TREE_COLOR;

    // ----------------------------------------------------
    // 5. カメラからの奥行きを取得
    // ----------------------------------------------------

    // 透視投影時のSV_POSITION.wの逆数を利用
    float viewDepth = rcp(input.pos.w);

    // ----------------------------------------------------
    // 6. 遠景に霧を適用
    // ----------------------------------------------------

    // 遠くなるほど霧を強くする
    float fog = smoothstep(
        FOG_START,
        FOG_END,
        viewDepth
    );

    // 木の色と霧の色を合成
    rgb = lerp(
        rgb,
        FOG_COLOR,
        fog * FOG_POWER
    );

    // ----------------------------------------------------
    // 7. 最終的な描画色を出力
    // ----------------------------------------------------

    return float4(rgb, 1.0f);
}

)HLSL";

//=============================================================

    if (FAILED(treePS->Compile(code)))
    {
        MessageBoxA(nullptr, "Tree shader compile failed", "Tree shader", MB_OK);
        return false;
    }
    // モデル側のテクスチャの寿命に依存しないよう、初期化時に一度だけ読み込む
    const char* const paths[] = {
        "Assets/Model/tree/sugi_aiStandardSurface2_BaseColor.png",
        "Assets/Model/tree/sugi_aiStandardSurface3_BaseColor.png",
        "Assets/Model/tree/sequoiatree_01_aiStandardSurface4_BaseColor.png",
        "Assets/Model/tree/sequoiatree_01_aiStandardSurface1_AlbedoTransparency.png",
    };
    decltype(m_treeColors) colors{};
    for (unsigned int k = 0; k < colors.size(); ++k)
    {
        auto image = std::make_unique<Texture>();
        const HRESULT hr = image->Create(paths[k]);
        if (FAILED(hr) || !image->GetResource())
        {
            char error[320] = {};
            std::snprintf(error, sizeof(error), "[TreeColor] FAILED 0x%08lX %s\n",
                static_cast<unsigned long>(hr), paths[k]);
            MessageBoxA(nullptr, error, "Tree texture error", MB_OK);
            return false;
        }
        colors[k] = std::move(image);
    }
    decltype(m_models) models{};
    decltype(m_geometry) geometry{};

    // 木の種類数だけモデルを読み込む
    for (int i = 0; i < TypeCount; ++i)
    {
        // 配列番号をマップIDに変換
        // 0～2 → 1～3
        const TreeType type = static_cast<TreeType>(i + 1);

        // 種類ごとの設定を取得
        const auto& def =GetTreeDefinition(type);

        // モデルの生成
        models[i] = std::make_unique<Model>();

        // 種類に対応したFBXを読み込む
        if (!models[i]->Load(def.modelPath,1.0f,Model::None))
        {
            // モデルの読み込みに失敗
            MessageBoxA(nullptr,def.modelPath,"Tree Model Load Error",MB_OK );
            return false;
        }

        // 表示する高さは従来どおり当たり判定の高さに合わせる。
        if (!CalculateGeometry(*models[i], def.collisionSize.y, geometry[i]))
        {
            MessageBoxA(nullptr, def.modelPath, "Invalid tree geometry or height", MB_OK);
            return false;
        }
    }

    // 全モデルの読み込みに成功した場合のみ
    // 管理用配列に移動する
    m_geometry = geometry;
    m_models = std::move(models);
    m_treePS = std::move(treePS);
    m_treeColors = std::move(colors);

    return true;
}

// 木の共有モデルの解放
void TreeManager::Release()
{
    // 種類ごとの共有モデルを解放する
    for (auto& model : m_models)
    {
        // unique_ptrが所有するModelを破棄
        model.reset();
    }
    for (auto& image : m_treeColors) image.reset();
    m_treePS.reset();
    m_geometry = {};
}

void TreeManager::UpdateWind(const std::vector<StageChip*>& chips, float playerZ)
{
    for (StageChip* chip : chips)
    {
        if (!chip)
        {
            continue;
        }

        // チップのワールド座標
        const float chipZ = chip->GetPosZ();

        for (auto& pair : chip->GetPairs())
        {
            // ペアのワールドZ座標
            const float worldZ =
                chipZ + pair.boostArea.center.z;

            // 遠くのパーティクルは処理しない
            if (std::abs(worldZ - playerZ) > WindVisibleDistance)
            {
                continue;
            }

            // パーティクルの更新
            pair.wind.Update();
        }
    }
}

void TreeManager::DrawWind(const std::vector<StageChip*>& chips, float playerZ)
{
    for (const StageChip* chip : chips)
    {
        if (!chip)
        {
            continue;
        }

        // チップのワールド座標
        const float chipZ = chip->GetPosZ();

        for (const auto& pair : chip->GetPairs())
        {
            // ペアのワールドZ座標
            const float worldZ =
                chipZ + pair.boostArea.center.z;

            // 遠くのパーティクルは描画しない
            if (std::abs(worldZ - playerZ)> WindVisibleDistance)
            {
                continue;
            }

            // パーティクルの描画
            pair.wind.Draw(chipZ);
        }
    }
}

// StageChipに配置された木の描画
void TreeManager::Draw(const std::vector<StageChip*>& chips, float playerZ)
{
    // 木を描画する前のラスタライザー設定を保存
    ID3D11DeviceContext* context = GetContext();

    ID3D11RasterizerState* previousRasterizer = nullptr;

    context->RSGetState(&previousRasterizer);

    // 葉や枝の裏面も描画する
    SetCullingMode(D3D11_CULL_NONE);

    // すべてのマップチップを確認
    for (const auto* chip : chips)
    {
        // 無効なチップは処理しない
        if (!chip)
        {
            continue;
        }

        // チップのワールドZ座標を取得
        const float chipZ = chip->GetPosZ();

        // 範囲外なら木の取得とチップ内の全描画を省略する
        if (!IsTreeChipVisible(chipZ, playerZ))
        {
            continue;
        }

        // チップに配置されている木を取得
        const auto& trees = chip->GetTrees();

        // チップ内の木を描画
        for (const auto& tree : trees)
        {
            // CSVに配置された通常の木を描画
            DrawTree(tree, chipZ);

            // 木のX座標を取得
            const float x = tree.GetWorldPos(chipZ).x;

            // 左右の端にある木以外は追加描画しない
            if (std::abs(std::abs(x) - MapHalfWidth) > EdgePositionTolerance)
            {
                continue;
            }

            // 左右の端の木だけZ方向の隙間を埋める
            for (int i = 1; i < EdgeTreeDensity; ++i)
            {
                // 追加描画する木の移動量を計算
                const float offsetZ =
                    EdgeTreeSpacing * static_cast<float>(i);

                // 描画のみ追加し、衝突判定は増やさない
                DrawTree(tree, chipZ - offsetZ);
            }
        }
    }

    // 木の描画前の設定に戻す
    // プレイヤーや他のオブジェクトへの影響を防ぐ
    context->RSSetState(previousRasterizer);

    // RSGetStateで取得した参照を解放
    if (previousRasterizer)
    {
        previousRasterizer->Release();
    }

}
// 木1本分の描画
void TreeManager::DrawTree(const Tree& tree,float chipZ)
{
    // 木の種類をモデル配列番号に変換
    // スギ     : 1 → 0
    // セコイア : 2 → 1
    // トウヒ   : 3 → 2
    const int index =
        static_cast<int>(tree.GetType()) - 1;

    // 配列の範囲外アクセスを防止
    if (index < 0 || index >= TypeCount)
    {
        return;
    }

    // 種類に対応した共有モデルを取得
    Model* model = m_models[index].get();

    // モデルが存在しない場合は描画しない
    if (!model)
    {
        return;
    }

    // 初期化時に保存した値を全ての木で共有する。
    const auto pos = tree.GetWorldPos(chipZ);

    // 自動計算したモデル情報を取得
    const auto& g = m_geometry[index];
    const float scale = g.scale;

    // 木の種類ごとの設定を取得
    const auto& def = GetTreeDefinition(tree.GetType());

    // 根元を原点に移動

    const auto root = DirectX::XMMatrixTranslation(-g.x, -g.y, -g.z);

    // 自動計算した拡大率に種類ごとの補正倍率を適用
    const auto S = DirectX::XMMatrixScaling(
        scale * def.scale.x, // 横幅
        scale * def.scale.y, // 高さ
        scale * def.scale.z  // 奥行き
    );

    // マップ上の配置座標に移動
    const auto T = DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);

    DirectX::XMMATRIX mat = root * S * T;

    mat = DirectX::XMMatrixTranspose(mat);
    DirectX::XMFLOAT4X4 fMat;
    DirectX::XMStoreFloat4x4( &fMat, mat );
    ShaderList::SetWorld(fMat);

    // モデルの描画
    // モデルのメッシュ数を取得
    const auto meshCount = model->GetMeshNum();

    // メッシュごとに描画する
    for (unsigned int i = 0;i < meshCount; ++i)
    {
        // 描画するメッシュを取得
        const Model::Mesh* mesh =model->GetMesh(i);

        if (!mesh)
        {
            continue;
        }

        // 添付FBXのマテリアル順。トウヒだけ葉、幹の順
        static constexpr unsigned int slots[TypeCount][2] = {
            { 0, 1 }, { 2, 3 }, { 1, 0 }
        };
        if (mesh->materialID >= 2) continue;
        const auto slot = slots[index][mesh->materialID];
        Texture* tex = m_treeColors[slot].get();
        auto* srv = tex ? tex->GetResource() : nullptr;
        if (!mesh->pMesh || !m_treePS) continue;
        if (!srv) continue;
        // Bind後に画像を設定し、再バインドを挟まず描画
        ShaderList::GetVS(ShaderList::VS_WORLD)->Bind();
        m_treePS->Bind();
        auto* context = GetContext();
        ID3D11SamplerState* previous = nullptr;
        context->PSGetSamplers(0, 1, &previous);
        SetSamplerState(SAMPLER_LINEAR);
        context->PSSetShaderResources(0, 1, &srv);
        mesh->pMesh->Draw();
        context->PSSetSamplers(0, 1, &previous);
        if (previous) previous->Release();
    }

//デバック用当たり判定描画処理
//#if _DEBUG
//    Collision::Draw(tree.GetCollisionBox(chipZ));
//#endif
}

// プレイヤーと木の衝突判定
bool TreeManager::CheckCollision(const std::vector<StageChip*>& chips,const Collision::Box& playerBox)
{
    // マップチップを順番に確認
    for (const auto* chip : chips)
    {
        if (!chip || !chip->MayHitTree(playerBox))
        {
            continue;
        }
        // チップのワールドZ座標
        const float chipZ = chip->GetPosZ();
        // チップ内の木を確認
        for (const auto& tree : chip->GetTrees())
        {
            // 木の当たり判定をワールド座標で取得
            const auto treeBox =tree.GetCollisionBox(chipZ);

            // Z方向の簡易判定
            // プレイヤーと木のZ方向の距離
            const float distanceZ =std::abs( playerBox.center.z - treeBox.center.z);

            // 衝突する可能性のある最大距離
            const float rangeZ =(playerBox.size.z + treeBox.size.z) * 0.5f;

            // Z方向に離れている木は衝突判定を行わない
            if (distanceZ > rangeZ)
            {
                continue;
            }
            // 衝突判定
            const auto result = Collision::Hit(playerBox,treeBox );
            // 木に衝突した場合
            if (result.isHit)
            {
                return true;
            }
        }
    }

    // どの木にも衝突していない
    return false;
}

// 木の隙間を通過したか判定する
bool TreeManager::CheckBoost(
    const std::vector<StageChip*>& chips,
    const DirectX::XMFLOAT3& prevPos,
    const DirectX::XMFLOAT3& currentPos,
    const DirectX::XMFLOAT3& playerHalfSize)
{
    // 前フレームからのZ方向の移動量
    const float moveZ = currentPos.z - prevPos.z;

    // 前方に移動していない場合は加速判定を行わない
    if (moveZ <= 0.0f)
    {
        return false;
    }
    // 各マップチップを確認
    for (auto* chip : chips)
    {
        if (!chip)
        {
            continue;
        }

        // チップのワールドZ座標を取得
        const float chipZ = chip->GetPosZ();

        // 有効な加速ペアのみ確認
        for (auto& pair : chip->GetPairs())
        {
            // 既に加速したペアは除外
            if (pair.used)
            {
                continue;
            }
            // 加速エリアのワールドZ座標
            const float areaZ = pair.boostArea.center.z + chipZ;

            // 加速エリアの通過判定
            // 前フレームと現在フレームの間で加速エリア中央を横切ったか確認
            if (prevPos.z >= areaZ || currentPos.z < areaZ)
            {
                continue;
            }
            // 加速エリアを通過した瞬間の移動割合を計算
            // t = 0 : 移動前
            // t = 1 : 移動後
            const float t = (areaZ - prevPos.z) / moveZ;

            // 通過した瞬間のX座標
            const float crossX = prevPos.x + (currentPos.x - prevPos.x) * t;

            // 通過した瞬間のY座標
            const float crossY = prevPos.y + (currentPos.y - prevPos.y) * t;

            // 隙間に収まっているか確認
            // 加速エリアの半分の横幅
            const float areaHalfX = pair.boostArea.size.x * 0.5f;

            // 加速エリアの半分の高さ
            const float areaHalfY = pair.boostArea.size.y * 0.5f;

            // プレイヤーの中心から加速エリアの中心までの横方向距離
            const float distanceX =std::abs(crossX -pair.boostArea.center.x);

            // プレイヤーの中心から加速エリアの中心までの縦方向距離
            const float distanceY =std::abs(crossY -pair.boostArea.center.y);

            // プレイヤー全体が横幅に収まるか
            const bool insideX =distanceX + playerHalfSize.x<= areaHalfX;

            // プレイヤー全体が高さに収まるか
            const bool insideY = distanceY + playerHalfSize.y <= areaHalfY;

			// 全部の条件を満たしている場合は加速成功
            if (insideX && insideY)
            {
                // 同じペアで繰り返し加速しないようにする
                pair.used = true;

                // SceneGameに加速成功を返す
                return true;
            }
        }
    }

    return false;
}