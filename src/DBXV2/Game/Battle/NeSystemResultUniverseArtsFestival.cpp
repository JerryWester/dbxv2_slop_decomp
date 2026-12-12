#include "Game/Battle/NeSystemResultUniverseArtsFestival.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Object that collects every session slot's battle result (the
// same one NeSystemResult writes).
struct ResultBoard {
    static ResultBoard* Get();  // sub_14023fd50

    unsigned char m_unknown000[0x220];
    long long m_scores220[6];  // one per session slot
};

NeSystemResultUniverseArtsFestival::NeSystemResultUniverseArtsFestival() {
    vf01();
}

int NeSystemResultUniverseArtsFestival::GetPacketType() {
    return 0x16;
}

// Stores the sender's score in its slot.
int NeSystemResultUniverseArtsFestival::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemResultUniverseArtsFestivalData* data =
        static_cast<const SystemResultUniverseArtsFestivalData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    ResultBoard* board = ResultBoard::Get();
    board->m_scores220[data->m_head.m_session02] = data->m_score08;
    return 1;
}

// Queues this machine's score for every slot.
void NeSystemResultUniverseArtsFestival::Request(long long score) {
    SystemResultUniverseArtsFestivalData data;
    data.m_score08 = score;
    if (g_14157f0b0->IsConnected()) {
        Entry entry;
        entry.m_target00 = -1;
        entry.m_data08 = data;
        m_queue48.push_back(entry);
    }
}

// Sends and empties the queue.
void NeSystemResultUniverseArtsFestival::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        if (entry.m_target00 == -1) {
            SystemResultUniverseArtsFestivalData data = entry.m_data08;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemResultUniverseArtsFestival packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
        } else {
            SystemResultUniverseArtsFestivalData data = entry.m_data08;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemResultUniverseArtsFestival packet(&data);
            g_14157f0b0->SendTo(&packet, entry.m_target00, 1);
        }
    }
    m_queue48.clear();
}

CPacketSystemResultUniverseArtsFestival::CPacketSystemResultUniverseArtsFestival(
    const SystemResultUniverseArtsFestivalData* data)
    : NetPacketBase(data, sizeof(SystemResultUniverseArtsFestivalData)) {
}

// Out of line: vf04 calls 0x140224440. PARTIAL: the retail deleting
// destructor 0x140224450 inlines it (see CPacketGbbBattleStats).
CPacketSystemResultUniverseArtsFestival::~CPacketSystemResultUniverseArtsFestival() {
}

CPacketSystemResultUniverseArtsFestival* CPacketSystemResultUniverseArtsFestival::Create(
    const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResultUniverseArtsFestival(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
