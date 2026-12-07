//当たり判定
#pragma once
#include <DirectXMath.h>


class Collision {
public:
    //---当たり判定の形状
    //立方体
    struct Box {
        DirectX::XMFLOAT3 center; // 中心座標
        DirectX::XMFLOAT3 size;   // サイズ
        float rotationZ = 0.0f;   // Z軸の回転角度
    };
    struct Sphere {
        DirectX::XMFLOAT3 center;  // 中心座標
        float    radius;           // 半径
    };

    //---  
    struct Result {
        bool     isHit;         // 当たったかどうか
        DirectX::XMFLOAT3 pos;  // ヒット位置
        DirectX::XMFLOAT3 dir;  // ヒット方
    };

public:
    static Result Hit(Box a, Box b);        //立方体同士の当たり判定
    static Result Hit(Sphere a, Sphere b);  //球同士の当たり判定
    static void Draw(Box box);              //ボックスのデバック表示
   
};