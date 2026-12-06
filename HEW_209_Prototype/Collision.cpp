#include "Collision.h"
#include <Geometory.h>


Collision::Result Collision::Hit(Box a, Box b)
{
    Result out = {};

    // 回転角度から各ボックスのX軸・Y軸を計算
    float cosA = cosf(a.rotationZ);
    float sinA = sinf(a.rotationZ);

    float cosB = cosf(b.rotationZ);
    float sinB = sinf(b.rotationZ);

    // ボックスAのローカル軸
    DirectX::XMFLOAT2 aX = { cosA, sinA };
    DirectX::XMFLOAT2 aY = { -sinA, cosA };

    // ボックスBのローカル軸
    DirectX::XMFLOAT2 bX = { cosB, sinB };
    DirectX::XMFLOAT2 bY = { -sinB, cosB };

    // 中心座標の差
    float dx = a.center.x - b.center.x;
    float dy = a.center.y - b.center.y;
    float dz = a.center.z - b.center.z;

    float halfAX = a.size.x * 0.5f;
    float halfAY = a.size.y * 0.5f;
    float halfAZ = a.size.z * 0.5f;

    float halfBX = b.size.x * 0.5f;
    float halfBY = b.size.y * 0.5f;
    float halfBZ = b.size.z * 0.5f;

    float minOverlap = FLT_MAX;
    DirectX::XMFLOAT3 minDir = {};

    // 軸ごとの当たり判定
    auto CheckAxis = [&](float axisX, float axisY, float axisZ)
        {
            // ボックスAの投影半径
            float radiusA =
                halfAX * fabsf(axisX * aX.x + axisY * aX.y) +
                halfAY * fabsf(axisX * aY.x + axisY * aY.y) +
                halfAZ * fabsf(axisZ);

            // ボックスBの投影半径
            float radiusB =
                halfBX * fabsf(axisX * bX.x + axisY * bX.y) +
                halfBY * fabsf(axisX * bY.x + axisY * bY.y) +
                halfBZ * fabsf(axisZ);

            // 中心間の距離を軸に投影
            float distance = dx * axisX + dy * axisY + dz * axisZ;

            // めり込み量
            float overlap = radiusA + radiusB - fabsf(distance);

            // 重なっていなければ当たっていない
            if (overlap < 0.0f)
                return false;

            // 最小のめり込み量を保存
            if (overlap < minOverlap)
            {
                minOverlap = overlap;

                float direction = distance >= 0.0f ? 1.0f : -1.0f;

                minDir.x = axisX * direction;
                minDir.y = axisY * direction;
                minDir.z = axisZ * direction;
            }

            return true;
        };

    // AとBそれぞれのX軸・Y軸で判定
    if (!CheckAxis(aX.x, aX.y, 0.0f)) return out;
    if (!CheckAxis(aY.x, aY.y, 0.0f)) return out;
    if (!CheckAxis(bX.x, bX.y, 0.0f)) return out;
    if (!CheckAxis(bY.x, bY.y, 0.0f)) return out;

    // Z軸方向の判定
    if (!CheckAxis(0.0f, 0.0f, 1.0f)) return out;

    // すべての軸で重なっていればヒット
    out.isHit = true;

    // 最小のめり込み方向
    out.dir = minDir;

    // ヒット位置
    out.pos.x = b.center.x + minDir.x *
        (halfBX * fabsf(minDir.x * bX.x + minDir.y * bX.y) +
            halfBY * fabsf(minDir.x * bY.x + minDir.y * bY.y));

    out.pos.y = b.center.y + minDir.y *
        (halfBX * fabsf(minDir.x * bX.x + minDir.y * bX.y) +
            halfBY * fabsf(minDir.x * bY.x + minDir.y * bY.y));

    out.pos.z = b.center.z + minDir.z * halfBZ;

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
    // 拡大縮小
    DirectX::XMMATRIX S =
        DirectX::XMMatrixScaling(
            box.size.x,
            box.size.y,
            box.size.z);

    // Z軸回転
    DirectX::XMMATRIX R =
        DirectX::XMMatrixRotationZ(box.rotationZ);

    // 移動
    DirectX::XMMATRIX T =
        DirectX::XMMatrixTranslation(
            box.center.x,
            box.center.y,
            box.center.z);

    // 行列計算
    DirectX::XMMATRIX mat = S * R * T;

    DirectX::XMFLOAT4X4 fMat;

    mat = DirectX::XMMatrixTranspose(mat);
    DirectX::XMStoreFloat4x4(&fMat, mat);

    // 図形を表示
    Geometory::SetWorld(fMat);
    Geometory::DrawBox();
}
