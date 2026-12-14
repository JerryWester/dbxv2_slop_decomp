#include "Game/Battle/NeSystemCombiAnnaounce.h"
#include "Game/Battle/NeBattlePlayer.h"
#include "Game/Battle/CPacketSystemCombination.h"
#include "Game/Battle/Core/MainSystem.h"

namespace XG { namespace Game { namespace Battle {

extern Core::MainSystem* g_1415681c0;
extern NeNetworkManager* g_14157f0b0;
// External adapter performs virtual GetData; original nominal return type unknown.
const CombiAnnounceData* sub_14020ef00(NetPacketBase* packet);

NeSystemCombiAnnaounce::NeSystemCombiAnnaounce() { vf01(); }
int NeSystemCombiAnnaounce::GetPacketType() { return 0x5f; }
int NeSystemCombiAnnaounce::vf07() { return 0x5e; }

void NeSystemCombiAnnaounce::vf01() {
    INetworkEvent::vf01();
    for (int i = 0; i < 14; ++i) m_pending48[i] = CombiAnnounceData();
}

void NeSystemCombiAnnaounce::vf03(const NeBattlePlayer* player) {
    if (player) m_pending48[player->m_index44] = CombiAnnounceData();
}

int NeSystemCombiAnnaounce::vf05(NetPacketBase* packet) {
    const CombiAnnounceData* data = sub_14020ef00(packet);
    if (!data) return 0;
    m_pending48[data->m_head.m_session02] = *data;
    return 1;
}

int NeSystemCombiAnnaounce::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04))
        return 0;
    const CombiAnnounceData* data = static_cast<const CombiAnnounceData*>(packet->GetData());
    if (!data) return 0;
    Core::MainSystem* system = g_1415681c0;
    CombiAnnounceNotification notice = {nullptr, 0};
    notice.m_player00 = system->GetPlayer(data->m_player08);
    notice.m_state08 = data->m_state09;
    system->m_sub4dc8.Func14C130(&notice);
    return 1;
}

void NeSystemCombiAnnaounce::vf04(Job::HandlePrefix*) {
    NeNetworkManager* network = g_14157f0b0;
    for (int i = 0; i < 14; ++i) {
        CombiAnnounceData& pending = m_pending48[i];
        if (pending.m_head.m_session02 < 0) continue;
        CombiAnnounceData data;
        data.m_head.SetSession(network->GetLocalPlayer());
        data.m_head.m_sequence04 = NextSequence();
        data.m_player08 = pending.m_player08;
        data.m_state09 = pending.m_state09;
        // Retail calls this fixed-size (0x7c) wrapper with the local 12-byte
        // record. Preserve that observed boundary; transmission is external.
        CPacketSystemCombinationNtc packet(&data);
        network->Send(&packet, 4, 1);
        int sequence = pending.m_head.m_sequence04;
        pending = CombiAnnounceData();
        pending.m_head.m_sequence04 = sequence;
    }
}

}}}
