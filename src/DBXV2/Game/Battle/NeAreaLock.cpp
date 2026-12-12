#include "Game/Battle/NeAreaLock.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Area lock table reached through the battle system
// (dat_1415681b8 +0x908).
struct AreaLockTable {
    void Lock(short area, int unknown);  // sub_1407ca330
    void Unlock(int area);               // sub_1407ca340
};
struct AreaLockSystem {
    unsigned char m_unknown000[0x908];
    AreaLockTable* m_table908;
};
extern AreaLockSystem* g_1415681b8;

NeAreaLock::NeAreaLock() {
    vf01();
}

int NeAreaLock::GetPacketType() {
    return 0x46;
}

// Applies a lock/unlock received from another player.
int NeAreaLock::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const AreaLockData* data = static_cast<const AreaLockData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_mode0a == 2) {
        g_1415681b8->m_table908->Unlock(data->m_area08);
    } else {
        g_1415681b8->m_table908->Lock(data->m_area08, 0);
    }
    return 1;
}

// Queues a broadcast lock request while the session is connected.
void NeAreaLock::Request(short area, short mode) {
    AreaLockData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 0x46;
    data.m_head.m_session02 = -1;
    data.m_area08 = area;
    data.m_mode0a = mode;
    Queue(-1, data);
}

// Sends every queued request, then empties the queue.
// PARTIAL: only because ~CPacketAreaLock is inlined here (see below). With that
// destructor out of line this source is exact.
void NeAreaLock::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        if (entry.m_target == -1) {
            AreaLockData data = entry.m_data;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketAreaLock packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
        } else {
            AreaLockData data = entry.m_data;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketAreaLock packet(&data);
            g_14157f0b0->SendTo(&packet, entry.m_target, 1);
        }
    }
    m_queue48.clear();
}

CPacketAreaLock::CPacketAreaLock(const AreaLockData* data) : NetPacketBase(data, sizeof(AreaLockData)) {
}

// The retail deleting destructor 0x140203da0 inlines this body while vf04 calls the
// out-of-line copy 0x140203d90; one unit at /Ob1 cannot give both. Inline is kept
// because the deleting destructor was exact first (see issue #806).
inline CPacketAreaLock::~CPacketAreaLock() {
}

CPacketAreaLock* CPacketAreaLock::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAreaLock(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
