#pragma once
#include <cstddef>
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// Observed 20-byte payload view; nominal type and field meanings unknown.
struct MobStateLiteData {
    NetPacketHead m_head;
    unsigned char m_unknown08[4];
    float m_value0c;
    unsigned char m_unknown10[4];
};
static_assert(sizeof(MobStateLiteData) == 0x14, "fixed constructor payload size");
static_assert(offsetof(MobStateLiteData, m_value0c) == 0x0c, "observed float load");

// RTTI: CPacketMobStateLite : NetPacketBase : INetPacket. Borrows its payload.
class CPacketMobStateLite : public NetPacketBase {
public:
    CPacketMobStateLite(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStateLite(const void* data);
    ~CPacketMobStateLite() override;
    int vf01() override;
    static CPacketMobStateLite* Create(const void* data, int size);
};
static_assert(sizeof(CPacketMobStateLite) == 0x18, "observed factory allocation");

}}}
