#pragma once
#include <cstddef>
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// Required receive prefix only; total payload extent and field meanings unknown.
struct MobStateDeltaPrefix {
    NetPacketHead m_head;
    unsigned int m_value08;
};
static_assert(offsetof(MobStateDeltaPrefix, m_value08) == 8, "observed dword load");

// RTTI: CPacketMobStateDelta : NetPacketBase : INetPacket. Borrows its payload.
class CPacketMobStateDelta : public NetPacketBase {
public:
    CPacketMobStateDelta(const void* data, int size);
    ~CPacketMobStateDelta() override;
    int vf01() override;
    static CPacketMobStateDelta* Create(const void* data, int size);
};
static_assert(sizeof(CPacketMobStateDelta) == 0x18, "observed factory allocation");

}}}
