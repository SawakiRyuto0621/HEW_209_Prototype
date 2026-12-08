// 木の管理クラス
// モデル共有・描画・衝突判定・隙間加速

#include "TreeManager.h"
#include "TreeDefinition.h"
#include "StageChip.h"
#include "ShaderList.h"

#include <cmath>    //距離計算・絶対値計算
#include <utility>  //モデル配列の移動
namespace
{
    // パーティクルを処理する距離
    constexpr float WindVisibleDistance = 80.0f;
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

    // 読み込み途中で失敗した場合に備え、
    // 一時的な配列にモデルを保持する
    decltype(m_models) models{};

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

        // 使用する頂点シェーダーを設定
        models[i]->SetVertexShader(ShaderList::GetVS(ShaderList::VS_WORLD ));

        // 使用するピクセルシェーダーを設定
        models[i]->SetPixelShader(ShaderList::GetPS(ShaderList::PS_LAMBERT ));
    }

    // 全モデルの読み込みに成功した場合のみ
    // 管理用配列に移動する
    m_models = std::move(models);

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
void TreeManager::Draw(const std::vector<StageChip*>& chips)
{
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

        // チップに配置されている木を取得
        const auto& trees = chip->GetTrees();

        // チップ内の木を描画
        for (const auto& tree : trees)
        {
            DrawTree(tree, chipZ);
        }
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

    // 種類ごとの共通パラメータを取得
    const auto& def =
        GetTreeDefinition(tree.GetType());

    // チップの相対座標から
    // ワールド座標を取得
    const auto pos =
        tree.GetWorldPos(chipZ);

    // モデルの拡大率を取得
    const auto& scale = def.scale;

    // ワールド変換行列の作成
    DirectX::XMMATRIX S =DirectX::XMMatrixScaling( scale.x, scale.y, scale.z );
    DirectX::XMMATRIX T =DirectX::XMMatrixTranslation( pos.x,  pos.y,  pos.z  );
    DirectX::XMMATRIX mat = S * T;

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

        // メッシュに対応する
        // マテリアルを取得
        const Model::Material* material = model->GetMaterial(mesh->materialID);

        if (!material)
        {
            continue;
        }

        // シェーダーにマテリアルを設定
        ShaderList::SetMaterial(*material);

        // メッシュを描画
        model->Draw(i);
    }

#if _DEBUG

    // 木の当たり判定をワールド座標で表示
    Collision::Draw(
        tree.GetCollisionBox(chipZ)
    );

#endif
}

// プレイヤーと木の衝突判定
bool TreeManager::CheckCollision(const std::vector<StageChip*>& chips,const Collision::Box& playerBox)
{
    // マップチップを順番に確認
    for (const auto* chip : chips)
    {
        if (!chip)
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