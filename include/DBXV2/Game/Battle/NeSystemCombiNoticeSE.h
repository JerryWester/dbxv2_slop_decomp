#pragma once
#include "Game/Battle/INetworkEvent.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Borrowed receive prefix only; value meanings and the complete packet are unknown.
struct CombiNoticeSEData {
    NetPacketHead m_head;
    unsigned char m_unknown08[2];
    short m_value0a;
    short m_value0c;
};

class NeSystemCombiNoticeSE : public INetworkBroadcast,
                              public XG::Singleton<NeSystemCombiNoticeSE> {
public:
    NeSystemCombiNoticeSE();
    ~NeSystemCombiNoticeSE() override {}
    void vf04(Job::HandlePrefix* job) override;  // external folded alias
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;
    int vf09() override;  // external folded return1 alias
};

}}}
