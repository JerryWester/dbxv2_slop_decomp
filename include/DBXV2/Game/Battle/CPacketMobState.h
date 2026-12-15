#pragma once
#include <cstddef>
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// Observed 60-byte payload view; nominal type and field meanings are unknown.
struct MobStatePacketData {
    NetPacketHead m_head;
    unsigned short m_values08[3];
    unsigned short m_values0e[3];
    unsigned char m_unknown14[0x10];
    float m_value24;
    unsigned char m_unknown28[4];
    unsigned short m_value2c;
    unsigned char m_unknown2e[0xe];
};
static_assert(sizeof(MobStatePacketData) == 0x3c, "fixed constructor payload size");
static_assert(offsetof(MobStatePacketData, m_values08) == 0x08, "first encoded triple");
static_assert(offsetof(MobStatePacketData, m_values0e) == 0x0e, "second encoded triple");
static_assert(offsetof(MobStatePacketData, m_value24) == 0x24, "observed float load");
static_assert(offsetof(MobStatePacketData, m_value2c) == 0x2c, "last encoded value");

// RTTI: CPacketMobState : NetPacketBase : INetPacket. Borrows its payload.
class CPacketMobState : public NetPacketBase {
public:
    CPacketMobState(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobState(const void* data);
    ~CPacketMobState() override;
    int vf01() override;
    static CPacketMobState* Create(const void* data, int size);
};
static_assert(sizeof(CPacketMobState) == 0x18, "observed factory allocation");

}}}
