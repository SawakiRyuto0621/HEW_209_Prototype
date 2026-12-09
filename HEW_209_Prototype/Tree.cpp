// 木
// 林　11/16 作成
// 林　11/22 木のペア生成を作成
// 林　12/09 木を再設計

#include "Tree.h"

Tree::Tree(
    TreeType type,
    const DirectX::XMFLOAT3& pos)
    : m_type(type)
    , m_localPos(pos)
    , m_collision{}
{
    SetLocalPos(pos);
}

TreeType Tree::GetType() const
{
    return m_type;
}

const DirectX::XMFLOAT3&
Tree::GetLocalPos() const
{
    return m_localPos;
}

void Tree::SetLocalPos(
    const DirectX::XMFLOAT3& pos)
{
    m_localPos = pos;

    const auto& def =
        GetTreeDefinition(m_type);

    m_collision.center = {
        pos.x + def.collisionOffset.x,
        pos.y + def.collisionOffset.y,
        pos.z + def.collisionOffset.z
    };

    m_collision.size = def.collisionSize;
    m_collision.rotationZ = 0.0f;
}

DirectX::XMFLOAT3
Tree::GetWorldPos(float chipZ) const
{
    auto pos = m_localPos;
    pos.z += chipZ;

    return pos;
}

Collision::Box
Tree::GetCollisionBox(float chipZ) const
{
    auto box = m_collision;
    box.center.z += chipZ;

    return box;
}