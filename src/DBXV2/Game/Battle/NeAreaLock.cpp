#include "Game/Battle/NeAreaLock.h"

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
    if (!SetReceivedSequence(static_cast<const AreaLockData*>(packet->m_data08)->m_sequence04)) {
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
    AreaLockData data = {};
    data.m_type00 = 0x46;
    data.m_session02 = 0xff;
    data.m_area08 = area;
    data.m_mode0a = mode;
    Queue(-1, data);
}

// Sends every queued request, then empties the queue.
// PARTIAL: same calls and relocations, but retail keeps the entry copy and
// the packet in separate stack slots (data at +0x28/+0x38, entry +0x48, packet
// +0x58), calls ~CPacketAreaLock out of line, and swaps the index/size
// registers in the loop.
void NeAreaLock::vf04() {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        if (entry.m_target == -1) {
            Broadcast(entry.m_data);
        } else {
            SendTo(entry.m_target, entry.m_data);
        }
    }
    m_queue48.clear();
}

CPacketAreaLock::CPacketAreaLock(const AreaLockData* data) : NetPacketBase(data, sizeof(AreaLockData)) {
}

// The deleting destructor 0x140203da0 inlines this body (vptr store, then
// ~NetPacketBase), so it is inline. PARTIAL: retail vf04 still calls the
// out-of-line copy 0x140203d90, where ours inlines it.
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
