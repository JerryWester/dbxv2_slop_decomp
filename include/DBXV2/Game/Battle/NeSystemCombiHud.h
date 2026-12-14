#pragma once
#include "Game/Battle/INetworkEvent.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Observed receive prefix, not a complete packet/ownership contract.
struct CombiHudData {
    NetPacketHead m_head;
    unsigned char m_unknown08[4];
    char m_source0c;
    unsigned char m_unknown0d[3];
    float m_value10;
    float m_value14;
    float m_value18;
};

class NeSystemCombiHud : public INetworkBroadcast,
                         public XG::Singleton<NeSystemCombiHud> {
public:
    NeSystemCombiHud();
    ~NeSystemCombiHud() override {}
    void vf04(Job::HandlePrefix* job) override;  // external folded alias
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;
    int vf09() override;  // external folded return1 alias
};

}}}
