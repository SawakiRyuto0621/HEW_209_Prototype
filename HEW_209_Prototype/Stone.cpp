#include "Stone.h"

Stone::Stone(
    StoneType type,
    const DirectX::XMFLOAT3& pos)
    : m_type(type)
    , m_localPos(pos)
{
}

StoneType Stone::GetType() const
{
    return m_type;
}

const DirectX::XMFLOAT3&
Stone::GetLocalPos() const
{
    return m_localPos;
}

void Stone::SetLocalPos(
    const DirectX::XMFLOAT3& pos)
{
    m_localPos = pos;
}

DirectX::XMFLOAT3
Stone::GetWorldPos(float chipZ) const
{
    auto pos = m_localPos;
    pos.z += chipZ;

    return pos;
}