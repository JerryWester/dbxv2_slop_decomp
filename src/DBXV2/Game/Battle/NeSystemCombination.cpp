#include "Game/Battle/NeSystemCombination.h"
#include "Game/Battle/NeBattlePlayer.h"
#include "Game/Battle/CPacketSystemCombination.h"
#include "Game/Battle/Core/MainSystem.h"

namespace XG { namespace Game { namespace Battle {

extern Core::MainSystem* g_1415681c0;
extern NeNetworkManager* g_14157f0b0;
// External adapter performs virtual GetData; original nominal return type unknown.
const CombiCombinationReqData* sub_14020ef00(NetPacketBase* packet);

void CombiCombinationPending::Clear() {
    CombiCombinationReqData data;
    data.Reset();
    m_data = data;
}

NeSystemCombination::NeSystemCombination() {
    INetworkEvent::vf01();
    for (int i = 0; i < 14; ++i) m_pending48[i].Clear();
}

int NeSystemCombination::GetPacketType() { return 0x61; }
int NeSystemCombination::vf07() { return 0x60; }

void NeSystemCombination::vf01() {
    INetworkEvent::vf01();
    for (int i = 0; i < 14; ++i) {
        CombiCombinationReqData data;
        data.Reset();
        m_pending48[i].m_data = data;
    }
}

void NeSystemCombination::vf03(const NeBattlePlayer* player) {
    if (!player) return;
    m_pending48[player->m_index44].Clear();
    for (int i = 0; i < 14; ++i) {
        CombiCombinationReqData& pending = m_pending48[i].m_data;
        if (pending.m_head.m_session02 < 0) continue;
        int index = player->m_index44;
        for (int k = 0; k < 3; ++k) {
            if (index == pending.m_body08.Members04()[k]) pending.m_body08.Members04()[k] = -1;
        }
    }
}

int NeSystemCombination::vf05(NetPacketBase* packet) {
    const CombiCombinationReqData* data = sub_14020ef00(packet);
    if (!data) return 0;
    m_pending48[data->m_head.m_session02].m_data = *data;
    return 1;
}

int NeSystemCombination::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04))
        return 0;
    const CombiCombinationReqData* data =
        static_cast<const CombiCombinationReqData*>(packet->GetData());
    if (!data) return 0;
    Core::MainSystem* system = g_1415681c0;
    CombiDisconnectSnapshot snapshot;
    system->m_sub4dc8.Func14CEF0(&data->m_body08, &snapshot);
    NeBattlePlayer* first = snapshot.Func107830(0);
    NeBattlePlayer* second = snapshot.Func107830(1);
    if (first && second) {
        if (!system->Func156210(first->m_index44, second->m_index44)) return 0;
        if (system->IsGbbMode()) {
            if (first->Func1400c95f0() != data->m_body08.m_value6c) return 0;
            if (second->Func1400c95f0() != data->m_body08.m_value6c) return 0;
        }
    }
    system->m_sub4dc8.Func14D480(&snapshot);
    return 1;
}

void NeSystemCombination::vf04(Job::HandlePrefix*) {
    NeNetworkManager* network = g_14157f0b0;
    Core::MainSystem* system = g_1415681c0;
    for (int i = 0; i < 14; ++i) {
        CombiCombinationReqData& pending = m_pending48[i].m_data;
        if (pending.m_head.m_session02 < 0) continue;
        CombiDisconnectSnapshot snapshot;
        system->m_sub4dc8.Func14CEF0(&pending.m_body08, &snapshot);
        if (system->m_sub4dc8.Func14C9F0(&snapshot, network->GetLocalPlayer())) {
            CombiCombinationNtcData data;
            data.m_head.SetSession(network->GetLocalPlayer());
            data.m_head.m_sequence04 = NextSequence();
            system->m_sub4dc8.Func14CD10(&snapshot, &data.m_body08);
            data.m_body08.m_value6c = pending.m_body08.m_value6c;
            data.m_body08.m_session6e = pending.m_body08.m_session6e;
            CPacketSystemCombinationNtc packet(&data);
            network->Send(&packet, 4, 1);
        }
        int sequence = pending.m_head.m_sequence04;
        CombiCombinationReqData cleared;
        cleared.Reset();
        pending = cleared;
        pending.m_head.m_sequence04 = sequence;
    }
}

}}}
