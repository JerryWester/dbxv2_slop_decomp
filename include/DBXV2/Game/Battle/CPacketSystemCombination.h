#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG { namespace Game { namespace Battle {

// RTTI names. These wrappers borrow their data; the fixed-size constructors
// advertise 0x7c bytes. The original nominal payload types remain unknown.
class CPacketSystemCombinationNtc : public NetPacketBase {
public:
    CPacketSystemCombinationNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemCombinationNtc(const void* data);
    ~CPacketSystemCombinationNtc() override;
    int vf01() override;
    static CPacketSystemCombinationNtc* Create(const void* data, int size);
};

class CPacketSystemCombinationReq : public NetPacketBase {
public:
    CPacketSystemCombinationReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemCombinationReq(const void* data);
    ~CPacketSystemCombinationReq() override;
    int vf01() override;
    static CPacketSystemCombinationReq* Create(const void* data, int size);
};

static_assert(sizeof(CPacketSystemCombinationNtc) == 0x18, "observed factory allocation");
static_assert(sizeof(CPacketSystemCombinationReq) == 0x18, "observed factory allocation");

}}}
