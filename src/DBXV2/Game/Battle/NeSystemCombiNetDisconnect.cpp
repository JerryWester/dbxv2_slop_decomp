#include "Game/Battle/NeSystemCombiNetDisconnect.h"
#include "Game/Battle/NeBattlePlayer.h"
#include "Game/Battle/CombiCombinationData.h"
#include "Game/Battle/CPacketSystemCombination.h"
#include "Game/Battle/Core/MainSystem.h"

namespace XG { namespace Game { namespace Battle {

extern Core::MainSystem* g_1415681c0;
extern NeNetworkManager* g_14157f0b0;

NeSystemCombiNetDisconnect::NeSystemCombiNetDisconnect() { vf01(); }
int NeSystemCombiNetDisconnect::GetPacketType() { return 0x66; }
int NeSystemCombiNetDisconnect::vf07() { return 0x65; }

void NeSystemCombiNetDisconnect::vf01() {
    INetworkEvent::vf01();
    for (int i = 0; i < 14; ++i) m_pending48[i] = CombiNetDisconnectData();
}

void NeSystemCombiNetDisconnect::vf03(const NeBattlePlayer* player) {
    if (player) m_pending48[player->m_index44] = CombiNetDisconnectData();
}

int NeSystemCombiNetDisconnect::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04))
        return 0;
    if (!packet->GetData()) return 0;
    return 1;
}

void NeSystemCombiNetDisconnect::vf04(Job::HandlePrefix*) {
    NeNetworkManager* network = g_14157f0b0;
    Core::MainSystem* system = g_1415681c0;
    for (int i = 0; i < 14; ++i) {
        CombiNetDisconnectData& pending = m_pending48[i];
        if (pending.m_head.m_session02 < 0) continue;
        CombiDisconnectSnapshot snapshot;
        if (system->m_sub4dc8.Func14C7C0(pending.m_value08, &snapshot, network->GetLocalPlayer())) {
            CombiCombinationNtcData data;
            data.m_head.SetSession(network->GetLocalPlayer());
            data.m_head.m_sequence04 = NextSequence();
            system->m_sub4dc8.Func14CD10(&snapshot, &data.m_body08);
            data.m_body08.m_value6c = snapshot.m_value44;
            data.m_body08.m_session6e = pending.m_head.m_session02;
            CPacketSystemCombinationNtc packet(&data);
            network->Send(&packet, 4, 1);
        }
        // Capture after all controller/send/destructor callbacks, even on failure.
        int sequence = pending.m_head.m_sequence04;
        pending = CombiNetDisconnectData();
        pending.m_head.m_sequence04 = sequence;
    }
}

}}}
