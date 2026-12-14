#pragma once
#include <cstring>
#include "Game/Battle/INetworkEvent.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

struct CombiNetDisconnectData {
    CombiNetDisconnectData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x65;
        m_head.m_session02 = -1;
        m_value08 = -1;
    }
    NetPacketHead m_head;
    short m_value08;
    unsigned short m_unknown0a;
};

class NeSystemCombiNetDisconnect : public INetworkEvent,
                                  public XG::Singleton<NeSystemCombiNetDisconnect> {
public:
    NeSystemCombiNetDisconnect();
    ~NeSystemCombiNetDisconnect() override {}
    void vf01() override;
    void vf03(const NeBattlePlayer* player) override;
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;  // external alias of Announce's 12-byte copy
    int vf06(NetPacketBase* packet) override;
    int vf07() override;
    int GetPacketType() override;
    int vf09() override;  // external folded return1
    int vf10() override;  // external folded return0
private:
    CombiNetDisconnectData m_pending48[14];
};

static_assert(sizeof(CombiNetDisconnectData) == 12, "observed pending record stride");
static_assert(sizeof(NeSystemCombiNetDisconnect) == 0xf0, "observed factory allocation");

}}}
