#include "Game/Battle/NeAreaLeader.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Quest battle system (dat_1415681b8).
struct AreaLeaderSystem {
    int GetArea(int slot);                  // sub_14080dba0
    void SetAreaLeader(int area, int slot);  // sub_140812b00

    unsigned char m_unknown000[0x468];
    short* m_leaders468;  // 16 battle slots, negative for none
};
extern AreaLeaderSystem* g_1415681b8;

NeAreaLeader::NeAreaLeader() {
    vf01();
}

int NeAreaLeader::GetPacketType() {
    return 0x45;
}

// Applies an area leader announced by another player.
int NeAreaLeader::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const QuestAreaLeaderData* data = static_cast<const QuestAreaLeaderData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    if (g_1415681b8 != nullptr) {
        g_1415681b8->SetAreaLeader(data->m_area08, data->m_leader0a);
    }
    return 1;
}

// Queues the leader of every slot entry, with the area it is in.
void NeAreaLeader::RequestAll(int flag) {
    AreaLeaderSystem* system = g_1415681b8;
    if (system == nullptr) {
        return;
    }
    const short* leaders = system->m_leaders468;
    if (leaders == nullptr) {
        return;
    }
    for (int i = 0; i < 16; ++i, ++leaders) {
        short leader = *leaders;
        if (leader >= 0) {
            int area = system->GetArea(leader);
            MonitorLock lock(m_monitor08);
            Queue(area, leader, flag);
        }
    }
}

void NeAreaLeader::Request(int area, int leader, int flag) {
    MonitorLock lock(m_monitor08);
    Queue(area, leader, flag);
}

// Sends every queued leader, then empties the queue.
void NeAreaLeader::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        Send(entry.m_data00, entry.m_flag0c);
    }
    m_queue48.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
