#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x71 payload (20 bytes), the same shape as the type 0x70
// GbbItemStateConfirmData. GUESS: field meanings after the slot.
struct GbbItemStateNoticeData {
    GbbItemStateNoticeData() {}

    NetPacketHead m_head;  // type 0x71
    short m_slot08;        // battle player slot
    short m_value0a;
    short m_value0c;
    short m_value0e;
    short m_value10;
    short m_unknown12;
};
static_assert(sizeof(GbbItemStateNoticeData) == 0x14, "observed payload size");

// CPacketGbbItemStateNotice : NetPacketBase : INetPacket (vtable
// dat_140f8f160, 0x18 bytes). Only the deleting destructor (with the
// destructor inlined) and the factory survive: NeGbbItemStateNotice::Request
// sends its payload in a CPacketGbbSelectableSkillChange instead.
class CPacketGbbItemStateNotice : public NetPacketBase {
public:
    CPacketGbbItemStateNotice(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketGbbItemStateNotice() override {}
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbItemStateNotice* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbItemStateNotice : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8f088, 14 slots), plus Singleton<NeGbbItemStateNotice> at +0x40
// (vtable dat_140f8f100, instance dat_141581100). The host sends a notice to
// every session slot (itself through vf06); receivers forward the payload to
// the battle system.
class NeGbbItemStateNotice : public INetworkBroadcast, public XG::Singleton<NeGbbItemStateNotice> {
public:
    NeGbbItemStateNotice();
    ~NeGbbItemStateNotice() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;    // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140215900
    int GetPacketType() override;                  // 0x1402158f0
    int vf09() override;                           // ICF ret_1_14001FA10

    // GUESS: name and the meaning of the last four values.
    void Request(short slot, int value0a, int value0c, short value0e, short value10);  // 0x140215960
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
