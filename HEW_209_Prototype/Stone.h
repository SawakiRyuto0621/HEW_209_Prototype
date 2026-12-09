#pragma once
#include "StoneDefinition.h"

class Stone
{
private:
    StoneType m_type;
    DirectX::XMFLOAT3 m_localPos;

public:
    Stone(
        StoneType type,
        const DirectX::XMFLOAT3& pos
    );

    StoneType GetType() const;

    const DirectX::XMFLOAT3&
        GetLocalPos() const;

    void SetLocalPos(
        const DirectX::XMFLOAT3& pos
    );

    DirectX::XMFLOAT3
        GetWorldPos(float chipZ) const;
};