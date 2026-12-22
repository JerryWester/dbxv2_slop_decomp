#include "Game/MatchingLobby/NeRoomEvent.h"
#include "Game/MatchingLobby/CPacketRoomEvent.h"
#include "Game/MatchingLobby/NetworkManager.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

NeRoomEvent::NeRoomEvent() {
    vf01();
}

// Stores the sender's profile blocks in the manager's member table.
int NeRoomEvent::vf05(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MemberProfileData* data = static_cast<const MemberProfileData*>(packet->GetData());
    if (data != nullptr) {
        MemberProfile profile;
        profile.m_status00 = data->m_status10;
        profile.m_block14e = data->m_blockf0;
        profile.m_blocke0 = data->m_block104;
        // GetInstance() written out: cl keeps a single call to it out of line here.
        NetworkManager* manager = NetworkManager::s_instance;
        if (manager == nullptr) {
            manager = XG_NEW NetworkManager();
            NetworkManager::s_instance = manager;
        }
        MemberProfileTable& members = manager->m_members68;
        if (data->m_flags08 & 1) {
            unsigned __int64 key = profile.m_status00.m_keyb0;
            members.SetMember(profile.m_status00.m_unknowna8, key, data->m_head.m_session02);
            members.SetStatus(key, profile.m_status00);
            members.SetBlock5c(key, profile.m_blocke0);
            members.SetBlock14(key, profile.m_block14e);
        }
        return 1;
    }
    return 0;
}

void NeRoomEvent::Request(int target, int value) {
    Func46A690(target, 1, value);
}

// Sends every queued entry, then empties the queue.
void NeRoomEvent::vf03(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        int target = entry.m_target00;
        int flag = entry.m_flag04;
        NetworkManager::GetInstance()->UpdateSession();
        MemberProfileData data = entry.m_data08;
        data.m_head.SetSession(NetworkManager::GetInstance()->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketRoomEvent packet(&data);
        NetworkManager::GetInstance()->Send(&packet, flag, target);
    }
    m_queue48.clear();
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
