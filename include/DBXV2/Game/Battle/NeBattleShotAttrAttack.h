#pragma once
#include <list>
#include <cstring>
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/CPacketShotAttrAttack.h"
#include "Game/Battle/Shot/IActor.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Payload0x18. Field names describe wire positions until provider meanings are known.
struct ShotAttrAttackData {
    ShotAttrAttackData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x32;
        m_head.m_session02 = -1;
    }
    NetPacketHead m_head;
    short m_kind08;
    short m_kind0a;
    short m_kind0c;
    short m_stage0e;
    int m_key10;
    unsigned char m_player14;
    unsigned char m_value15;
    unsigned short m_extra16;
};

struct QueuedShotAttrAttack {
    // The producer initializes the header, then fills the body from callbacks.
    // The send path constructs a separate, fully zeroed wire payload.
    QueuedShotAttrAttack() {
        m_head.m_type00 = 0x32;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
    }
    NetPacketHead m_head;
    short m_kind08;
    short m_kind0a;
    short m_kind0c;
    short m_stage0e;
    int m_key10;
    unsigned char m_player14;
    unsigned char m_value15;
    unsigned short m_extra16;
    int m_flag18;
};

void sub_14001f580(void* object);  // folded caller ABI only

class NeBattleShotAttrAttack : public INetworkBroadcast,
                               public XG::Singleton<NeBattleShotAttrAttack> {
public:
    NeBattleShotAttrAttack();
    ~NeBattleShotAttrAttack() override {}
    void vf01() override {
        sub_14001f580(this);
        m_pending48.clear();
    }
    void vf04(Job::HandlePrefix* job) override;
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;
    int vf10() override;  // external folded return1 alias

    void Queue(int player, Shot::IActor* actor, unsigned char value,
               unsigned short extra, int flag);

private:
    int ShouldSuppress(const void* data);
    std::list<QueuedShotAttrAttack> m_pending48;
};

}}}
