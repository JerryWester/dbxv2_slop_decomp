#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x11 payload (0x10 bytes). GUESS: field names.
struct SystemFlagData {
    SystemFlagData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x11;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x11
    short m_session08;
    unsigned short m_index0a;
    unsigned int m_flags0c;  // bit 31: from the host; bit 30: from RequestState
};
static_assert(sizeof(SystemFlagData) == 0x10, "observed payload size");

// CPacketSystemFlag : NetPacketBase (vtable dat_140f8e480).
class CPacketSystemFlag : public NetPacketBase {
public:
    CPacketSystemFlag(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemFlag(const SystemFlagData* data);
    ~CPacketSystemFlag() override;
    static CPacketSystemFlag* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemFlag : INetworkBroadcast : INetworkEvent (vtable dat_140f8e3a8),
// plus Singleton<NeSystemFlag> at +0x40 (vtable dat_140f8e420 in the
// constructor; instance dat_141581a08). Flag changes are queued under the
// monitor and sent on the next update.
class NeSystemFlag : public INetworkBroadcast, public XG::Singleton<NeSystemFlag> {
public:
    NeSystemFlag();
    ~NeSystemFlag() override {}

    // ICF body 0x140206fa0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140213820
    int vf06(NetPacketBase* packet) override;    // 0x1402135d0
    int GetPacketType() override;                // 0x1402135c0

    // GUESS: names. Host only.
    void Request(unsigned int flags, unsigned short index, int session);  // 0x140213630
    // Queues the current state of the flag object (Send target 6).
    void RequestState(int flag);  // 0x140213710

private:
    struct Entry {
        SystemFlagData m_data00;
        int m_target10;  // Send arguments
        int m_flag14;
    };

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
