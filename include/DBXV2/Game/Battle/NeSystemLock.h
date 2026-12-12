#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet types 7 (request) and 8 (notice), 0x18 bytes: up to two
// pairs of battle slots to lock onto each other. GUESS: field names. The
// store before the memset is visible in the NeSystemLock constructor.
struct SystemLockData {
    explicit SystemLockData(unsigned char type = 7) {
        m_head.m_unknown03 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = type;
        m_head.m_session02 = -1;
        std::memset(m_first08, -1, sizeof(m_first08));
        std::memset(m_second0a, -1, sizeof(m_second0a));
        m_area14 = -1;
        m_value16 = 0;
    }

    NetPacketHead m_head;  // type 7 or 8
    char m_first08[2];     // battle slots, -1 for none
    char m_second0a[2];
    unsigned short m_value0c[2];  // one per first slot
    unsigned short m_value10[2];  // one per second slot
    short m_area14;        // GBB area both players must be in
    unsigned short m_value16;
};
static_assert(sizeof(SystemLockData) == 0x18, "observed payload size");

// CPacketSystemLockReq : NetPacketBase (vtable dat_140f90a58, type 7).
class CPacketSystemLockReq : public NetPacketBase {
public:
    CPacketSystemLockReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemLockReq(const SystemLockData* data);
    ~CPacketSystemLockReq() override;
    int vf01() override;  // folded with CPacketSystemLockNtc::vf01
    static CPacketSystemLockReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const SystemLockData* GetBody(NetPacketBase* packet);
};

// CPacketSystemLockNtc : NetPacketBase (vtable dat_140f90a90, type 8).
class CPacketSystemLockNtc : public NetPacketBase {
public:
    CPacketSystemLockNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemLockNtc(const SystemLockData* data);
    ~CPacketSystemLockNtc() override;
    int vf01() override;  // 0x14021b980
    static CPacketSystemLockNtc* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemLock : INetworkBroadcast : INetworkEvent (vtable dat_140f90930),
// plus Singleton<NeSystemLock> at +0x40 (vtable dat_140f909a8 in the
// constructor; instance dat_141580cf0). The host keeps the latest lock
// request of every session slot and announces it on the next update.
class NeSystemLock : public INetworkBroadcast, public XG::Singleton<NeSystemLock> {
public:
    NeSystemLock();
    ~NeSystemLock() override {}

    void vf01() override;                               // 0x14021b280
    void vf03(const NeBattlePlayer* player) override;   // 0x14021b1d0
    void vf04(Job::HandlePrefix* job) override;         // 0x14021b5c0
    int vf05(NetPacketBase* packet) override;           // 0x14021b160
    int vf06(NetPacketBase* packet) override;           // 0x14021af90
    int vf07() override;                                // ICF 0x140087050
    int GetPacketType() override;                       // ICF 0x140087030
    int vf09() override;                                // ICF, returns 1

    void SwapRequests(int slot_a, int slot_b);  // 0x14021af40 (GUESS: name)

private:
    // Pending request per session slot; session -1 when there is none.
    SystemLockData m_requests48[14];  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
