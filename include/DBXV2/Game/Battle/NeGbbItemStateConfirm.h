#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x70 payload (20 bytes): an item state confirmation for one of
// the 14 battle player slots. GUESS: field meanings after the slot.
struct GbbItemStateConfirmData {
    GbbItemStateConfirmData() {}

    NetPacketHead m_head;  // type 0x70
    short m_slot08;        // battle player slot (0..13)
    short m_value0a;
    short m_value0c;
    short m_value0e;
    short m_value10;
    short m_unknown12;
};
static_assert(sizeof(GbbItemStateConfirmData) == 0x14, "observed payload size");

// CPacketGbbItemStateConfirm : NetPacketBase : INetPacket (vtable
// dat_140f8efa0, 0x18 bytes).
class CPacketGbbItemStateConfirm : public NetPacketBase {
public:
    CPacketGbbItemStateConfirm(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbItemStateConfirm(const GbbItemStateConfirmData* data);
    ~CPacketGbbItemStateConfirm() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbItemStateConfirm* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbItemStateConfirm : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8eec8, 14 slots), plus Singleton<NeGbbItemStateConfirm> at +0x40
// (vtable dat_140f8eeb8, instance dat_141581108). No queue: Request sends at
// once (or applies locally on the host), and receivers forward the payload
// to the battle system.
class NeGbbItemStateConfirm : public INetworkBroadcast, public XG::Singleton<NeGbbItemStateConfirm> {
public:
    NeGbbItemStateConfirm();
    ~NeGbbItemStateConfirm() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;    // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140215500
    int GetPacketType() override;                  // 0x1402154f0
    int vf10() override;                           // ICF ret_1_14001FA10

    // GUESS: name and the meaning of the last four values.
    void Request(short slot, int value0a, int value0c, short value0e, short value10);  // 0x140215560
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
