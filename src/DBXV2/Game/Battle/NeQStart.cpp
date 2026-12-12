#include "Game/Battle/NeQStart.h"

namespace XG {
namespace Game {
namespace Battle {

// Quest battle system (dat_1415681b8). GUESS: names.
struct QuestStartSystem {
    void SetClientState(const QuestStartClientState* state, int session);  // sub_140810920
    void SetHostState(const QuestStartHostState* state);                   // sub_1408109c0
};
extern QuestStartSystem* g_1415681b8;

NeQStart::NeQStart() {
    vf01();
}

int NeQStart::GetPacketType() {
    return 0x3e;
}

// Hands a received state to the quest battle system.
int NeQStart::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    if (packet->GetData() == nullptr) {
        return 0;
    }
    switch (packet->GetSubType()) {
    case 0x3f:
        if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            const QStartClientData* data =
                static_cast<const QStartClientData*>(packet->GetData());
            if (data != nullptr) {
                QuestStartClientState state;
                state.m_value00 = data->m_value08;
                if (g_1415681b8 != nullptr) {
                    g_1415681b8->SetClientState(
                        &state, static_cast<const NetPacketHead*>(packet->m_data08)->m_session02);
                }
            }
        }
        break;
    case 0x40:
        if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            const QStartHostData* data =
                static_cast<const QStartHostData*>(packet->GetData());
            if (data != nullptr) {
                QuestStartHostState state;
                state.m_value00 = data->m_value08;
                state.m_value04 = data->m_value0c;
                state.m_first08 = data->m_first10;
                state.m_second10 = data->m_second18;
                state.m_count18 = data->m_count20;
                state.m_flag1c = data->m_flag24;
                state.m_first20 = data->m_first28;
                state.m_second28 = data->m_second30;
                state.m_count30 = data->m_count38;
                state.m_flag34 = data->m_flag3c;
                if (g_1415681b8 != nullptr) {
                    g_1415681b8->SetHostState(&state);
                }
            }
        }
        break;
    }
    return 1;
}

void NeQStart::RequestClient(const QuestStartClientState& state, int flag) {
    MonitorLock lock(m_monitor08);
    ClientEntry entry;
    entry.m_data00.m_value08 = state.m_value00;
    entry.m_flag10 = flag;
    m_clients48.push_back(entry);
}

void NeQStart::RequestHost(const QuestStartHostState& state, int flag) {
    MonitorLock lock(m_monitor08);
    HostEntry entry;
    entry.m_data00.m_value08 = state.m_value00;
    entry.m_data00.m_value0c = state.m_value04;
    entry.m_data00.m_first10 = state.m_first08;
    entry.m_data00.m_second18 = state.m_second10;
    entry.m_data00.m_count20 = state.m_count18;
    entry.m_data00.m_flag24 = state.m_flag1c;
    entry.m_data00.m_first28 = state.m_first20;
    entry.m_data00.m_second30 = state.m_second28;
    entry.m_data00.m_count38 = state.m_count30;
    entry.m_data00.m_flag3c = state.m_flag34;
    entry.m_flag40 = flag;
    m_hosts60.push_back(entry);
}

// Sends every queued state, then empties both queues.
void NeQStart::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_clients48.size(); ++i) {
        ClientEntry entry = m_clients48[i];
        SendClient(entry.m_data00, entry.m_flag10);
    }
    m_clients48.clear();
    for (unsigned int i = 0; i < m_hosts60.size(); ++i) {
        HostEntry entry = m_hosts60[i];
        SendHost(entry.m_data00, entry.m_flag40);
    }
    m_hosts60.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
