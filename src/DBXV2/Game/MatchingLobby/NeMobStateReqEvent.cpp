#include "Game/MatchingLobby/NeMobStateReqEvent.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/MatchingLobby/CPacketMobStatusReq.h"
#include "Game/MatchingLobby/NeMobStateRecvEvent.h"
#include "Game/MatchingLobby/NetworkManager.h"

namespace XG {
namespace Game {

namespace Lobby {
extern LobbyCharaTable* g_141568240;
}  // namespace Lobby

namespace MatchingLobby {

// GUESS: name. Object at dat_1415851d8; its slot 1 gates the answer.
struct MobStateReqStage {
    virtual ~MobStateReqStage();
    virtual int vf01();
};
extern MobStateReqStage* g_1415851d8;

NeMobStateReqEvent::NeMobStateReqEvent() {
    vf01();
}

// Answers a request with the own character entry (id 0).
int NeMobStateReqEvent::vf05(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MobStateReqData* data = static_cast<const MobStateReqData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    int session = data->m_head.m_session02;
    NeMobStateRecvEvent* recv = NeMobStateRecvEvent::GetInstancePtr();
    if (recv != nullptr) {
        if (g_1415851d8 == nullptr || !g_1415851d8->vf01()) {
            return 0;
        }
        const Lobby::LobbyCharaEntry* entry = Lobby::g_141568240->Find(0);
        recv->RequestTo(entry, session, 1);
    }
    return 1;
}

// Queues a request to one session.
void NeMobStateReqEvent::Request(int target) {
    MonitorLock lock(m_monitor08);
    Entry entry;
    entry.m_flag04 = 3;
    entry.m_target00 = target;
    m_queue48.push_back(entry);
}

// Sends every queued request, then empties the queue.
void NeMobStateReqEvent::vf03(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        int target = entry.m_target00;
        int flag = entry.m_flag04;
        NetworkManager::GetInstance()->UpdateSession();
        MobStateReqData data = entry.m_data08;
        data.m_head.SetSession(NetworkManager::GetInstance()->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketMobStatusReq packet(&data);
        NetworkManager::GetInstance()->Send(&packet, flag, target);
    }
    m_queue48.clear();
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
