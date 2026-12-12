#include "Game/Battle/NeQEnd.h"

namespace XG {
namespace Game {
namespace Battle {

// Quest battle system (dat_1415681b8). GUESS: names.
struct QuestEndSystem {
    void SetClientState(const QuestEndClientState* state, int session);  // sub_1408102b0
    void SetHostState(const QuestEndHostState* state);                   // sub_1408105a0
};
extern QuestEndSystem* g_1415681b8;

NeQEnd::NeQEnd() {
    vf01();
}

int NeQEnd::GetPacketType() {
    return 0x41;
}

// Hands a received state to the quest battle system.
int NeQEnd::vf06(NetPacketBase* packet) {
    switch (packet->GetSubType()) {
    case 0x42:
        if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            const QEndClientData* data =
                static_cast<const QEndClientData*>(packet->GetData());
            if (data != nullptr) {
                QuestEndClientState state;
                state.m_player00 = data->m_player08;
                state.m_half02 = data->m_half0a;
                state.m_half04 = data->m_half0c;
                state.m_half06 = data->m_half0e;
                state.m_half08 = data->m_half10;
                state.m_half0a = data->m_half12;
                state.m_half0c = data->m_half14;
                state.m_count10 = data->m_count18;
                state.m_count14 = data->m_count1c;
                state.m_value18 = data->m_value16;
                if (g_1415681b8 != nullptr) {
                    g_1415681b8->SetClientState(
                        &state, static_cast<const NetPacketHead*>(packet->m_data08)->m_session02);
                }
                return 1;
            }
        }
        break;
    case 0x43:
        if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            const QEndHostData* data =
                static_cast<const QEndHostData*>(packet->GetData());
            if (data != nullptr) {
                QuestEndHostState state;
                state.m_time00 = data->m_time08;
                for (int i = 0; i < QuestEndHostState::kPlayerCount; ++i) {
                    state.m_players04[i] = data->m_players0c[i];
                    state.m_half08[i] = data->m_half10[i];
                    state.m_half10[i] = data->m_half18[i];
                    state.m_half18[i] = data->m_half20[i];
                    state.m_half20[i] = data->m_half28[i];
                    state.m_half28[i] = data->m_half30[i];
                    state.m_half30[i] = data->m_half38[i];
                    state.m_value38[i] = data->m_value40[i];
                }
                if (g_1415681b8 != nullptr) {
                    g_1415681b8->SetHostState(&state);
                }
                return 1;
            }
        }
        break;
    }
    return 0;
}

void NeQEnd::RequestClient(const QuestEndClientState& state, int flag) {
    MonitorLock lock(m_monitor08);
    ClientEntry entry;
    entry.m_data00.m_player08 = state.m_player00;
    entry.m_data00.m_half0a = state.m_half02;
    entry.m_data00.m_half0c = state.m_half04;
    entry.m_data00.m_half0e = state.m_half06;
    entry.m_data00.m_half10 = state.m_half08;
    entry.m_data00.m_half12 = state.m_half0a;
    entry.m_data00.m_half14 = state.m_half0c;
    entry.m_data00.m_count18 = state.m_count10;
    entry.m_data00.m_count1c = state.m_count14;
    entry.m_data00.m_value16 = state.m_value18;
    entry.m_flag20 = flag;
    m_clients48.push_back(entry);
}

void NeQEnd::RequestHost(const QuestEndHostState& state, int flag) {
    MonitorLock lock(m_monitor08);
    HostEntry entry;
    entry.m_data00.m_time08 = state.m_time00;
    for (int i = 0; i < QuestEndHostState::kPlayerCount; ++i) {
        entry.m_data00.m_players0c[i] = state.m_players04[i];
        entry.m_data00.m_half10[i] = state.m_half08[i];
        entry.m_data00.m_half18[i] = state.m_half10[i];
        entry.m_data00.m_half20[i] = state.m_half18[i];
        entry.m_data00.m_half28[i] = state.m_half20[i];
        entry.m_data00.m_half30[i] = state.m_half28[i];
        entry.m_data00.m_half38[i] = state.m_half30[i];
        entry.m_data00.m_value40[i] = state.m_value38[i];
    }
    entry.m_flag48 = flag;
    m_hosts60.push_back(entry);
}

// Sends every queued state, then empties both queues.
void NeQEnd::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_clients48.size(); ++i) {
        ClientEntry entry = m_clients48[i];
        SendClient(entry.m_data00, entry.m_flag20);
    }
    m_clients48.clear();
    for (unsigned int i = 0; i < m_hosts60.size(); ++i) {
        HostEntry entry = m_hosts60[i];
        SendHost(entry.m_data00, entry.m_flag48);
    }
    m_hosts60.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
