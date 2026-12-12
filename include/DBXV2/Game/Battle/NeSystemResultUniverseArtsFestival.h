#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x16 payload (0x10 bytes). GUESS: field names. The constructor
// clears the head but not the value.
struct SystemResultUniverseArtsFestivalData {
    SystemResultUniverseArtsFestivalData() : m_head() {
        m_head.m_type00 = 0x16;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x16
    long long m_score08;
};
static_assert(sizeof(SystemResultUniverseArtsFestivalData) == 0x10, "observed payload size");

// CPacketSystemResultUniverseArtsFestival : NetPacketBase (vtable
// dat_140f92fa8).
class CPacketSystemResultUniverseArtsFestival : public NetPacketBase {
public:
    CPacketSystemResultUniverseArtsFestival(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemResultUniverseArtsFestival(const SystemResultUniverseArtsFestivalData* data);
    ~CPacketSystemResultUniverseArtsFestival() override;
    static CPacketSystemResultUniverseArtsFestival* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemResultUniverseArtsFestival : INetworkBroadcast : INetworkEvent
// (vtable dat_140f92ed0), plus Singleton<NeSystemResultUniverseArtsFestival>
// at +0x40 (vtable dat_140f92f48 in the constructor; instance
// dat_141581a78). Same queue as NeSystemResultEvaluate for a 64-bit value.
class NeSystemResultUniverseArtsFestival
    : public INetworkBroadcast,
      public XG::Singleton<NeSystemResultUniverseArtsFestival> {
public:
    NeSystemResultUniverseArtsFestival();
    ~NeSystemResultUniverseArtsFestival() override {}

    // Shared ICF body (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x1402242c0
    int vf06(NetPacketBase* packet) override;    // 0x1402241e0
    int GetPacketType() override;                // 0x1402241d0

    // Does not take the monitor.
    void Request(long long score);  // 0x140224240 (GUESS: names)

private:
    struct Entry {
        int m_target00;  // session slot, -1 for all
        SystemResultUniverseArtsFestivalData m_data08;
    };

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
