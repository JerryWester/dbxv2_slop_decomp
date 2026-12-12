#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x45, 0x0c bytes. GUESS: field names.
struct QuestAreaLeaderData {
    QuestAreaLeaderData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x45;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x45
    short m_area08;
    short m_leader0a;      // battle slot leading the area
};
static_assert(sizeof(QuestAreaLeaderData) == 0x0c, "observed payload size");

// CPacketQuestAreaLeader : NetPacketBase (vtable dat_140f91fc0, type 0x45).
class CPacketQuestAreaLeader : public NetPacketBase {
public:
    CPacketQuestAreaLeader(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketQuestAreaLeader(const QuestAreaLeaderData* data);
    ~CPacketQuestAreaLeader() override;
    static CPacketQuestAreaLeader* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeAreaLeader : INetworkBroadcast : INetworkEvent (vtable dat_140f92320),
// plus Singleton<NeAreaLeader> at +0x40 (vtable dat_140f92398 in the
// constructor; instance dat_141581a28). Tells the other players which battle
// slot leads a quest area.
class NeAreaLeader : public INetworkBroadcast, public XG::Singleton<NeAreaLeader> {
public:
    struct Entry {
        QuestAreaLeaderData m_data00;
        int m_flag0c;  // last argument of Send
    };

    NeAreaLeader();
    ~NeAreaLeader() override {}

    // ICF body shared_vfunc_140203AC0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140220d60
    int vf06(NetPacketBase* packet) override;    // 0x140220b50
    int GetPacketType() override;                // 0x140220b40
    int vf09() override;                         // ICF ret_1_14001FA10
    int vf10() override;                         // ICF ret_1_14001FA10

    // Queues every area leader of the battle system (GUESS: name).
    void RequestAll(int flag);  // 0x140220bb0
    // Queues one area leader (GUESS: name).
    void Request(int area, int leader, int flag);  // 0x140220cb0

private:
    // GUESS: inlined helpers. The caller of Queue holds the monitor.
    void Queue(int area, int leader, int flag) {
        Entry entry;
        entry.m_data00.m_area08 = area;
        entry.m_data00.m_leader0a = leader;
        entry.m_flag0c = flag;
        m_queue48.push_back(entry);
    }
    void Send(const QuestAreaLeaderData& leader, int flag) {
        QuestAreaLeaderData data = leader;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQuestAreaLeader packet(&data);
        g_14157f0b0->Send(&packet, 3, flag);
    }

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
