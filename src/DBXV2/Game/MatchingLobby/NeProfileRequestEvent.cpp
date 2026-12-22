#include "Game/MatchingLobby/NeProfileRequestEvent.h"
#include "Game/MatchingLobby/CPacketProfileRequest.h"
#include "Game/MatchingLobby/NetworkManager.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

NeProfileRequestEvent::NeProfileRequestEvent() {
    vf01();
}

void NeProfileRequestEvent::Request(unsigned char blocks, int flag, int target) {
    MonitorLock lock(m_monitor08);
    Entry entry;
    entry.m_flag04 = flag;
    entry.m_target00 = target;
    entry.m_data08.m_blocks08 = blocks;
    m_queue48.push_back(entry);
}

void NeProfileRequestEvent::RequestBlock1(int flag, int target) {
    Request(1, flag, target);
}

void NeProfileRequestEvent::RequestBlock2(int flag, int target) {
    Request(2, flag, target);
}

void NeProfileRequestEvent::RequestBlock4(int flag, int target) {
    Request(4, flag, target);
}

// Sends every queued request, then empties the queue.
void NeProfileRequestEvent::vf03(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        int target = entry.m_target00;
        int flag = entry.m_flag04;
        NetworkManager::GetInstance()->UpdateSession();
        ProfileRequestData data = entry.m_data08;
        data.m_head.SetSession(NetworkManager::GetInstance()->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketProfileRequest packet(&data);
        NetworkManager::GetInstance()->Queue(&packet, flag, target);
    }
    m_queue48.clear();
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
