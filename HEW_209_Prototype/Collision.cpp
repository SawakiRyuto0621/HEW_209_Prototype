#include "Collision.h"
#include <Geometory.h>


Collision::Result Collision::Hit(Box a, Box b)
{
    // 結果を格納する変数を準備
    Result out = {};

    // 計算用の型に変更
    DirectX::XMVECTOR vPosA = DirectX::XMLoadFloat3(&a.center);
    DirectX::XMVECTOR vPosB = DirectX::XMLoadFloat3(&b.center);
    DirectX::XMVECTOR vSizeA = DirectX::XMLoadFloat3(&a.size);
    DirectX::XMVECTOR vSizeB = DirectX::XMLoadFloat3(&b.size);


    // ボックスの半分のサイズを取得
    vSizeA = DirectX::XMVectorScale(vSizeA, 0.5f);
    vSizeB = DirectX::XMVectorScale(vSizeB, 0.5f);

    // ボックスの書く軸の最大値、最小値を取得
    DirectX::XMVECTOR vMaxA = DirectX::XMVectorAdd(vPosA, vSizeA);
    DirectX::XMVECTOR vMinA = DirectX::XMVectorSubtract(vPosA, vSizeA);
    DirectX::XMVECTOR vMaxB = DirectX::XMVectorAdd(vPosB, vSizeB);
    DirectX::XMVECTOR vMinB = DirectX::XMVectorSubtract(vPosB, vSizeB);
    DirectX::XMFLOAT3 maxA, minA, maxB, minB;

    DirectX::XMStoreFloat3(&maxA, vMaxA);
    DirectX::XMStoreFloat3(&minA, vMinA);
    DirectX::XMStoreFloat3(&maxB, vMaxB);
    DirectX::XMStoreFloat3(&minB, vMinB);

    // 判定前はヒットしていないとみなす
    out.isHit = false;

    // ボックスの各軸同士の関係から当たり判定を行う
    if (maxA.x >= minB.x && minA.x <= maxB.x)
    {
        if (maxA.y >= minB.y && minA.y <= maxB.y)
        {
            if (maxA.z >= minB.z && minA.z <= maxB.z)
            {

                //ヒット！
                out.isHit = true;

                // めり込み量の計算
                DirectX::XMVECTOR vLen = DirectX::XMVectorAdd(vSizeA, vSizeB);      // それぞれの大きさを合算
                DirectX::XMVECTOR vDist = DirectX::XMVectorSubtract(vPosA, vPosB);  // それぞれの距離を計算
                vDist = DirectX::XMVectorAbs(vDist);               // 距離を絶対値に変換
                vDist = DirectX::XMVectorSubtract(vLen, vDist);    // サイズと距離からめり込み計算

                // めり込み量を格納
                DirectX::XMFLOAT3 overlap;
                DirectX::XMStoreFloat3(&overlap, vDist);

                // ヒット位置をAの位置に仮置き
                out.pos = a.center;

                // 最小のめり込み方向へ補正
                if (overlap.x < overlap.y && overlap.x < overlap.z) {
                    out.dir.x = a.center.x < b.center.x ? -1.0f : 1.0f;
                    out.pos.x = b.center.x + b.size.x * 0.5f * out.dir.x;
                }
                else if (overlap.y < overlap.x && overlap.y < overlap.z) {
                    out.dir.y = a.center.y < b.center.y ? -1.0f : 1.0f;
                    out.pos.y = b.center.y + b.size.y * 0.5f * out.dir.y;
                }
                else {
                    out.dir.z = a.center.z < b.center.z ? -1.0f : 1.0f;
                    out.pos.z = b.center.z + b.size.z * 0.5f * out.dir.z;
                }
            }
        }
    }

    return out;
}

Collision::Result Collision::Hit(Sphere a, Sphere b)
{
    // 結果を格納する変数を準備
    Result out = {};

    // 計算用の型に変換
    DirectX::XMVECTOR vPosA = DirectX::XMLoadFloat3(&a.center);
    DirectX::XMVECTOR vPosB = DirectX::XMLoadFloat3(&b.center);

    // 2点の位置から距離ベクトルを計算
    DirectX::XMVECTOR vDist = DirectX::XMVectorSubtract(vPosA, vPosB);

    // 距離ベクトルから長さを取得
    DirectX::XMVECTOR vLen = DirectX::XMVector3Length(vDist);

    float length;
    length = DirectX::XMVectorGetX(vLen);


    // 球の半径と2点間の距離から球の当たり判定を計算
    out.isHit = (length <= a.radius + b.radius);

    return out;
}

void Collision::Draw(Box box)
{
    // 表示のための行列計算
    DirectX::XMMATRIX S = DirectX::XMMatrixScaling(
        box.size.x, box.size.y, box.size.z);
    DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(
        box.center.x, box.center.y, box.center.z);
    DirectX::XMFLOAT4X4 fMat;

    DirectX::XMMATRIX mat = S * T;
    mat = DirectX::XMMatrixTranspose(mat);
    DirectX::XMStoreFloat4x4(&fMat, mat);

    //行列を設定して図形を表示
    Geometory::SetWorld(fMat);
    Geometory::DrawBox();
}

