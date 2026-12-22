#include "Game/MatchingLobby/NeProfileRecordEvent.h"
#include "Game/MatchingLobby/CPacketProfileRecord.h"
#include "Game/MatchingLobby/NetworkManager.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// Probably implicit in the original: cl keeps the implicit constructor out of
// line, as retail does, when the file has further users of it (slot 5 and
// 0x1404662b0, not written). Defined here to stand in for those users.
ProfileRecordBlock::ProfileRecordBlock(const ProfileRecordBlock& other) = default;

NeProfileRecordEvent::NeProfileRecordEvent() {
    vf01();
}

// Sends every queued entry, then empties the queue.
void NeProfileRecordEvent::vf03(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        int target = entry.m_target00;
        int flag = entry.m_flag04;
        NetworkManager::GetInstance()->UpdateSession();
        ProfileRecordData data = entry.m_data08;
        data.m_head.SetSession(NetworkManager::GetInstance()->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketProfileRecord packet(&data);
        NetworkManager::GetInstance()->Queue(&packet, flag, target);
    }
    m_queue48.clear();
}

// Returns 1 for a sender without a session value and for any subtype but 10.
int NeProfileRecordEvent::vf09(NetPacketBase* packet) {
    const NetPacketHead* head = static_cast<const NetPacketHead*>(packet->m_data08);
    if (!NetworkManager::GetInstance()->GetSessionValue(head->m_session02)) {
        return 1;
    }
    return head->m_unknown01 != 10;
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
