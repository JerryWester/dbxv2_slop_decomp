#include "Game/Battle/NeGbbMsCommonCommand.h"

namespace XG {
namespace Game {
namespace Battle {

extern GbbMissionBattleSystem* g_1415681c0;

NeGbbMsCommonCommand::NeGbbMsCommonCommand() {
    vf01();
}

int NeGbbMsCommonCommand::GetPacketType() {
    return 0x76;
}

// Hands a received command to the mission object it names.
int NeGbbMsCommonCommand::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbMsCommonCommandData* data =
        static_cast<const GbbMsCommonCommandData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbMissionBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    GBBMissionCommon* mission = system->m_missionsf2b0.Find(data->m_key08.m_mission01);
    if (mission != nullptr && mission->m_unknown0c == data->m_key08.m_unknown02) {
        mission->vf14(data->m_head.m_session02, data->m_key08.m_command04, &data->m_args10);
    }
    return 1;
}

// Sends a command from the host to every other session slot, then runs it
// locally through the receive path.
void NeGbbMsCommonCommand::Broadcast(const GBBMissionCommon* mission, unsigned char command,
                                     const GbbMsCommandArgs* args) {
    if (!g_1415681c0->IsGbb() || !g_14157f0b0->IsHost()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    GbbMsCommonCommandData data;
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_key08.Reset();
    data.m_key08.m_mission01 = mission->m_id10;
    data.m_key08.SetUnknown02(mission->m_unknown0c);
    data.m_key08.m_unknown03 = mission->m_unknown12;
    data.m_key08.m_command04 = command;
    if (args != nullptr) {
        data.m_args10 = *args;
    } else {
        data.m_args10.m_kind00 = -1;
    }
    for (unsigned int target = 0; target < count; ++target) {
        CPacketGbbMsCmnCmd packet(&data);
        if (session == target) {
            continue;
        }
        g_14157f0b0->SendTo(&packet, target, 1);
    }
    for (unsigned int target = 0; target < count; ++target) {
        if (session == target) {
            CPacketGbbMsCmnCmd packet(&data);
            vf06(&packet);
        }
    }
}

// Runs a command locally when the session and local player slots agree,
// otherwise sends it.
void NeGbbMsCommonCommand::Request(const GBBMissionCommon* mission, unsigned char command,
                                   const GbbMsCommandArgs* args) {
    if (!g_1415681c0->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    GbbMsCommonCommandData data;
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_key08.Reset();
    data.m_key08.m_mission01 = mission->m_id10;
    data.m_key08.SetUnknown02(mission->m_unknown0c);
    data.m_key08.m_unknown03 = mission->m_unknown12;
    data.m_key08.m_command04 = command;
    if (args != nullptr) {
        data.m_args10 = *args;
    } else {
        data.m_args10.m_kind00 = -1;
    }
    CPacketGbbMsCmnCmd packet(&data);
    if (session == g_14157f0b0->GetLocalPlayer()) {
        vf06(&packet);
    } else {
        g_14157f0b0->Send(&packet, 2, 1);
    }
}

CPacketGbbMsCmnCmd::CPacketGbbMsCmnCmd(const GbbMsCommonCommandData* data)
    : NetPacketBase(data, sizeof(GbbMsCommonCommandData)) {
}

// Out of line: the senders call 0x140217eb0. PARTIAL: the retail deleting
// destructor 0x140217ec0 inlines it (see CPacketGbbBattleStats).
CPacketGbbMsCmnCmd::~CPacketGbbMsCmnCmd() {
}

CPacketGbbMsCmnCmd* CPacketGbbMsCmnCmd::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsCmnCmd(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
