#include "Game/Battle/NeSystemChat.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. The battle scene shows the message of a session slot.
struct ChatScene {
    void ShowSystemChat(int session, int message);  // sub_1401b7030
};
struct ChatBattleSystem {
    unsigned char m_unknown0000[0x4a58];
    ChatScene* m_scene4a58;
};
extern ChatBattleSystem* g_1415681c0;

NeSystemChat::NeSystemChat() {
    vf01();
}

int NeSystemChat::GetPacketType() {
    return 0x0d;
}

// Shows a message sent by another player.
int NeSystemChat::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemChatData* data = static_cast<const SystemChatData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    ChatScene* scene = g_1415681c0->m_scene4a58;
    if (scene == nullptr) {
        return 0;
    }
    scene->ShowSystemChat(data->m_head.m_session02, data->m_message08);
    return 1;
}

void NeSystemChat::Request(int message) {
    MonitorLock lock(m_monitor08);
    SystemChatData data;
    data.m_message08 = message;
    m_queue48.push_back(data);
}

// Sends and empties the queue.
void NeSystemChat::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        SystemChatData data = m_queue48[i];
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketSystemChat packet(&data);
        g_14157f0b0->Send(&packet, 4, 1);
    }
    m_queue48.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
