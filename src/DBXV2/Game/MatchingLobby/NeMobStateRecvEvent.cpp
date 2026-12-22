#include "Game/MatchingLobby/NeMobStateRecvEvent.h"
#include "Game/MatchingLobby/CPacketMobStatusRecv.h"
#include "Game/MatchingLobby/NetworkManager.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

NeMobStateRecvEvent::NeMobStateRecvEvent() {
    vf01();
}

// Stores the sender's profile blocks in the manager's member table.
int NeMobStateRecvEvent::vf05(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MobStateRecvData* data = static_cast<const MobStateRecvData*>(packet->GetData());
    if (data != nullptr) {
        MemberProfile profile;
        profile.m_status00 = data->m_status08;
        profile.m_blocke0 = data->m_blocke8;
        profile.m_block14e = data->m_block144;
        // GetInstance() written out, as in NeRoomEvent::vf05.
        NetworkManager* manager = NetworkManager::s_instance;
        if (manager == nullptr) {
            manager = XG_NEW NetworkManager();
            NetworkManager::s_instance = manager;
        }
        MemberProfileTable& members = manager->m_members68;
        unsigned __int64 key = profile.m_status00.m_keyb0;
        members.SetMember(profile.m_status00.m_unknowna8, key, data->m_head.m_session02);
        if (data->m_flags158 & 1) {
            members.SetStatus(key, profile.m_status00);
        }
        if (data->m_flags158 & 2) {
            members.SetBlock5c(key, profile.m_blocke0);
        }
        if (data->m_flags158 & 4) {
            members.SetBlock14(key, profile.m_block14e);
        }
        return 1;
    }
    return 0;
}

// Sends a copy of the payload with the own session slot and a new sequence.
void NeMobStateRecvEvent::SendData(const MobStateRecvData* source, int flag, int target, int mode) {
    NetworkManager::GetInstance()->UpdateSession();
    MobStateRecvData data = *source;
    data.m_head.SetSession(NetworkManager::GetInstance()->m_session50);
    data.m_head.m_sequence04 = NextSequence();
    CPacketMobStatusRecv packet(&data);
    if (mode == 1) {
        NetworkManager::GetInstance()->Queue(&packet, flag, target);
    } else {
        NetworkManager::GetInstance()->Send(&packet, mode, target);
    }
}

void NeMobStateRecvEvent::RequestBlock5c(const Lobby::LobbyCharaEntry* entry, int value) {
    Func465500(entry, -1, value, 3, 2);
}

void NeMobStateRecvEvent::RequestTo(const Lobby::LobbyCharaEntry* entry, int target, int value) {
    Func465500(entry, target, value, 1, 7);
}

void NeMobStateRecvEvent::RequestBlock14(const Lobby::LobbyCharaEntry* entry, int value) {
    Func465500(entry, -1, value, 3, 4);
}

// Sends every queued entry, then empties the queue.
void NeMobStateRecvEvent::vf03(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        SendData(&entry.m_data10, entry.m_flag04, entry.m_target00, entry.m_mode08);
    }
    m_queue48.clear();
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
