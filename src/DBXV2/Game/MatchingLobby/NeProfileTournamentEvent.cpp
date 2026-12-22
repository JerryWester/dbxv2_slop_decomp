#include "Game/MatchingLobby/NeProfileTournamentEvent.h"
#include "Game/MatchingLobby/CPacketProfileTournament.h"
#include "Game/MatchingLobby/NetworkManager.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

NeProfileTournamentEvent::NeProfileTournamentEvent() {
    vf01();
}

// Sends every queued entry, then empties the queue.
void NeProfileTournamentEvent::vf03(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        int target = entry.m_target00;
        int flag = entry.m_flag04;
        ProfileTournamentData data = entry.m_data08;
        data.m_head.SetSession(NetworkManager::GetInstance()->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketProfileTournament packet(&data);
        NetworkManager::GetInstance()->Queue(&packet, flag, target);
    }
    m_queue48.clear();
}

// Returns 1 for a sender without a session value and for any subtype but 11.
int NeProfileTournamentEvent::vf09(NetPacketBase* packet) {
    const NetPacketHead* head = static_cast<const NetPacketHead*>(packet->m_data08);
    if (!NetworkManager::GetInstance()->GetSessionValue(head->m_session02)) {
        return 1;
    }
    return head->m_unknown01 != 11;
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
