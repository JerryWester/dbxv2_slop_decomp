#include "Game/Battle/NeQuestEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Quest event handler of the quest battle system.
struct QuestEventHandler {
    void Receive(const QuestEventInfo& info, int session);  // sub_140806910
};

// GUESS: names. Quest battle system (dat_1415681b8).
struct QuestEventSystem {
    unsigned char m_unknown000[0x930];
    QuestEventHandler* m_events930;
};
extern QuestEventSystem* g_1415681b8;

NeQuestEvent::NeQuestEvent() {
    vf01();
}

int NeQuestEvent::GetPacketType() {
    return 0x44;
}

// Hands a quest event of another player to the quest battle system.
// Equivalent source: retail schedules the event's stores in field order and
// keeps the system pointer in rcx; the instructions are otherwise the same.
int NeQuestEvent::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const QEventData* data = static_cast<const QEventData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    QuestEventSystem* system = g_1415681b8;
    if (system != nullptr) {
        system->m_events930->Receive(QuestEventInfo(data), data->m_session0d);
    }
    return 1;
}

// Request and RequestLocal are equivalent source: retail builds the packed
// dword in r8d (one byte shorter); the instructions are otherwise the same.
void NeQuestEvent::Request(const QuestEventInfo* info, int flag) {
    MonitorLock lock(m_monitor08);
    Entry entry;
    entry.m_target04 = 8;
    entry.m_flag00 = flag;
    entry.m_data08.m_session0d = static_cast<char>(info->m_session10);
    entry.m_data08.m_slot0c = static_cast<char>(info->m_slot00);
    entry.m_data08.m_value08 = static_cast<short>(info->m_value04);
    entry.m_data08.m_value0a = static_cast<short>(info->m_value08);
    entry.m_data08.m_id0e = info->m_id0c;
    entry.m_data08.m_kind0e = 2;
    entry.m_data08.m_packed10 = static_cast<unsigned int>(info->m_value14) | static_cast<unsigned int>(info->m_value16) << 16;
    m_queue48.push_back(entry);
}

void NeQuestEvent::RequestLocal(const QuestEventInfo* info, int flag) {
    MonitorLock lock(m_monitor08);
    int session = g_14157f0b0->m_session50;
    Entry entry;
    entry.m_target04 = 6;
    entry.m_flag00 = flag;
    entry.m_data08.m_session0d = static_cast<char>(session);
    entry.m_data08.m_slot0c = static_cast<char>(info->m_slot00);
    entry.m_data08.m_value08 = static_cast<short>(info->m_value04);
    entry.m_data08.m_value0a = static_cast<short>(info->m_value08);
    entry.m_data08.m_id0e = info->m_id0c;
    entry.m_data08.m_kind0e = 1;
    entry.m_data08.m_packed10 = static_cast<unsigned int>(info->m_value14) | static_cast<unsigned int>(info->m_value16) << 16;
    m_queue48.push_back(entry);
}

// Sends and empties the queue.
void NeQuestEvent::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        int target = entry.m_target04;
        QEventData data = entry.m_data08;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketQEvent packet(&data);
        g_14157f0b0->Send(&packet, target, entry.m_flag00);
    }
    m_queue48.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
