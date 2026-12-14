#pragma once
#include <cstring>
#include "Game/Battle/INetworkEvent.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

class Mob;

struct CombiAnnounceData {
    CombiAnnounceData() {
        // Header suffix initialization also appears in QEndClientData.
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x5f;
        m_head.m_session02 = -1;
        m_player08 = -1;
        m_state09 = 0;
    }
    NetPacketHead m_head;
    char m_player08;
    char m_state09;
    unsigned short m_reserved0a;
};

// Caller ABI of the notification passed to MainSystem +0x4dc8.
struct CombiAnnounceNotification {
    Mob* m_player00;
    int m_state08;
};

// RTTI spelling; factory allocation 0xf0. Fourteen pending records at +0x48.
class NeSystemCombiAnnaounce : public INetworkEvent,
                              public XG::Singleton<NeSystemCombiAnnaounce> {
public:
    NeSystemCombiAnnaounce();
    ~NeSystemCombiAnnaounce() override {}
    void vf01() override;
    void vf03(const NeBattlePlayer* player) override;
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;
    int vf06(NetPacketBase* packet) override;
    int vf07() override;
    int GetPacketType() override;
    int vf09() override;  // external folded return1 alias
    int vf10() override;  // external folded return0 alias

private:
    CombiAnnounceData m_pending48[14];
};

static_assert(sizeof(CombiAnnounceData) == 12, "observed pending record stride");
static_assert(sizeof(NeSystemCombiAnnaounce) == 0xf0, "observed factory allocation");

}}}
