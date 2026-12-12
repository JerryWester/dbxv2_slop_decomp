#include "Game/Battle/NeGbbMsCommonSyncReply.h"

namespace XG {
namespace Game {
namespace Battle {

extern GbbMissionBattleSystem* g_1415681c0;

NeGbbMsCommonSyncReply::NeGbbMsCommonSyncReply() {
    vf01();
}

int NeGbbMsCommonSyncReply::GetPacketType() {
    return 0x75;
}

// Hands a received reply to the mission object it names.
int NeGbbMsCommonSyncReply::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbMsCommonSyncReplyData* data =
        static_cast<const GbbMsCommonSyncReplyData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbMissionBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    GBBMissionCommon* mission = system->m_missionsf2b0.Find(data->m_key08.m_mission01);
    if (mission != nullptr && mission->m_unknown0c == data->m_key08.m_unknown02) {
        mission->ReceiveSyncReply(data->m_session10);
    }
    return 1;
}

// Replies to a mission sync: runs locally when the session and local player
// slots agree, otherwise sends the reply.
void NeGbbMsCommonSyncReply::Request(unsigned char mission, unsigned char unknown02) {
    if (!g_1415681c0->IsGbb() || g_14157f0b0->IsHost()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    GbbMsCommonSyncReplyData data;
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_key08.Reset();
    data.m_key08.m_mission01 = mission;
    data.m_key08.m_unknown02 = static_cast<signed char>(unknown02);
    data.m_session10 = static_cast<short>(session);
    CPacketGbbMsCommonSyncReply packet(&data);
    if (session == g_14157f0b0->GetLocalPlayer()) {
        vf06(&packet);
    } else {
        g_14157f0b0->Send(&packet, 2, 1);
    }
}

CPacketGbbMsCommonSyncReply::CPacketGbbMsCommonSyncReply(const GbbMsCommonSyncReplyData* data)
    : NetPacketBase(data, sizeof(GbbMsCommonSyncReplyData)) {
}

// Out of line: Request calls 0x140218c50. PARTIAL: the retail deleting
// destructor 0x140218c60 inlines it (see CPacketGbbBattleStats).
CPacketGbbMsCommonSyncReply::~CPacketGbbMsCommonSyncReply() {
}

CPacketGbbMsCommonSyncReply* CPacketGbbMsCommonSyncReply::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsCommonSyncReply(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
