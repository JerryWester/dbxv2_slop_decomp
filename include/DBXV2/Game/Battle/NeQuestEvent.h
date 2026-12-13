#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/CPacketQEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// A quest event as the quest battle system (dat_1415681b8) handles it,
// 0x1c bytes. GUESS: field names.
struct QuestEventInfo {
    // The event of a received packet (inlined into NeQuestEvent::vf06).
    explicit QuestEventInfo(const struct QEventData* data);

    int m_slot00;           // battle slot (char in the packet)
    int m_value04;          // short in the packet
    int m_value08;          // short in the packet
    unsigned short m_id0c;  // low 12 bits travel in the packet
    int m_session10;        // sending session (-1 locally)
    unsigned short m_value14;
    unsigned short m_value16;
    int m_unknown18;
};

// Payload of packet type 0x44, 0x14 bytes. GUESS: field names. The stores
// before the memset are visible in the request functions (as SystemLockData).
struct QEventData {
    QEventData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x44;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x44
    short m_value08;
    short m_value0a;
    char m_slot0c;
    char m_session0d;
    union {
        unsigned short m_event0e;  // whole word, handed on by vf06
        struct {
            unsigned short m_id0e : 12;
            unsigned short m_kind0e : 4;  // 1 or 2, the request that queued it
        };
    };
    union {
        unsigned int m_packed10;  // the request functions pack both words
        struct {
            unsigned short m_value10;
            unsigned short m_value12;
        };
    };
};
static_assert(sizeof(QEventData) == 0x14, "observed payload size");

inline QuestEventInfo::QuestEventInfo(const QEventData* data)
    : m_slot00(data->m_slot0c),
      m_value04(data->m_value08),
      m_value08(data->m_value0a),
      m_id0c(data->m_event0e),
      m_session10(-1),
      m_value14(data->m_value10),
      m_value16(data->m_value12),
      m_unknown18(0) {
}

extern NeNetworkManager* g_14157f0b0;

// NeQuestEvent : INetworkBroadcast : INetworkEvent (vtable dat_140f91c20),
// plus Singleton<NeQuestEvent> at +0x40 (vtable dat_140f91c98 in the
// constructor; instance dat_141581a20). Forwards quest events to the quest
// battle system of the other players.
class NeQuestEvent : public INetworkBroadcast, public XG::Singleton<NeQuestEvent> {
public:
    struct Entry {
        int m_flag00;    // last argument of Send
        int m_target04;  // second argument of Send
        QEventData m_data08;
    };

    NeQuestEvent();  // 0x14021f5e0
    ~NeQuestEvent() override {}

    // 0x14021f870, inlined into the constructor.
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x14021fb30
    int vf06(NetPacketBase* packet) override;    // 0x14021f7c0
    int GetPacketType() override;                // 0x14021f7b0

    // GUESS: names. Queue an event for target 8 (with the event's own
    // session) or for target 6 (with this machine's session).
    void Request(const QuestEventInfo* info, int flag);       // 0x14021f900
    void RequestLocal(const QuestEventInfo* info, int flag);  // 0x14021fa10

private:
    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
