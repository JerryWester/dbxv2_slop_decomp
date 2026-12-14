#pragma once
#include "Game/Battle/INetworkEvent.h"
#include <string.h>

namespace XG { namespace Game { namespace Battle {

// GUESS: field names. Both packets borrow this observed 12-byte view. The
// notice accepts value08 < 2, value0a < 3 and session0b in -1..13; the request
// requires value08 == 1 and value0a <= 1, and does not check the last byte.
struct SystemExclusionData {
    // Request initialization observed in NeSystemExclusion's array and reset
    // temporaries (#1167); the packet wrappers themselves borrow this storage.
    SystemExclusionData() {
        memset(this, 0, sizeof(*this));
        m_head.m_type00 = 5;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned short m_value08;
    unsigned char m_value0a;
    char m_session0b;
};
static_assert(sizeof(SystemExclusionData) == 0xc, "observed packet extent");

// Native RTTI: CPacketSystemExclusionNtc : NetPacketBase : INetPacket.
// Six vtable slots; only the destructor and validation slot are overridden.
class CPacketSystemExclusionNtc : public NetPacketBase {
public:
    CPacketSystemExclusionNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemExclusionNtc(const void* data);
    ~CPacketSystemExclusionNtc() override;
    int vf01() override;
    static CPacketSystemExclusionNtc* Create(const void* data, int size);
};

class CPacketSystemExclusionReq : public NetPacketBase {
public:
    CPacketSystemExclusionReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemExclusionReq(const void* data);
    ~CPacketSystemExclusionReq() override;
    int vf01() override;
    static CPacketSystemExclusionReq* Create(const void* data, int size);
};
static_assert(sizeof(CPacketSystemExclusionNtc) == 0x18, "factory allocation");
static_assert(sizeof(CPacketSystemExclusionReq) == 0x18, "factory allocation");

}}}
