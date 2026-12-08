//–Ø
#pragma once

#include "TreeDefinition.h"
#include "Collision.h"

class Tree
{
private:
    TreeType m_type;
    DirectX::XMFLOAT3 m_localPos;
    Collision::Box m_collision;

public:
    Tree(
        TreeType type,
        const DirectX::XMFLOAT3& pos
    );

    TreeType GetType() const;

    const DirectX::XMFLOAT3&
        GetLocalPos() const;

    void SetLocalPos(
        const DirectX::XMFLOAT3& pos
    );

    DirectX::XMFLOAT3
        GetWorldPos(float chipZ) const;

    Collision::Box
        GetCollisionBox(float chipZ) const;
};