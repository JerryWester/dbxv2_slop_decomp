#pragma once
#include "Game/Battle/INetworkEvent.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Observed receive prefix (packet type 0x63), not a complete packet contract.
struct CombiDownRecoveryData {
    NetPacketHead m_head;
    int m_value08;
    unsigned char m_unknown0c;
    char m_player0d;
};

// Receive-only Combination event: vtable 0x140f8d388, singleton dat_1415819d8.
class NeSystemCombiDownRecovery : public INetworkBroadcast,
                                  public XG::Singleton<NeSystemCombiDownRecovery> {
public:
    NeSystemCombiDownRecovery();
    ~NeSystemCombiDownRecovery() override {}
    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;
    int vf09() override;  // external folded return1 alias
};

}}}
