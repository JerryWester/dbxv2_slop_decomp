#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. One slot of the Gbb item layout (ff ff 00 00: empty).
struct GbbItemSlot {
    GbbItemSlot() : m_unknown00(0xff), m_unknown01(0xff), m_unknown02(0) {}

    unsigned char m_unknown00;
    unsigned char m_unknown01;
    short m_unknown02;
};
static_assert(sizeof(GbbItemSlot) == 4, "observed element size");

// GUESS: the Gbb item layout, one slot followed by an array of twelve (the
// default constructor copies one empty slot over the twelve only).
struct GbbItemLayout {
    GbbItemLayout() {
        GbbItemSlot empty;
        for (int i = 0; i < 12; ++i) {
            m_slots04[i] = empty;
        }
    }

    GbbItemSlot m_slot00;
    GbbItemSlot m_slots04[12];
};
static_assert(sizeof(GbbItemLayout) == 0x34, "observed copy size");

// Packet type 0x6f payload (0x3c bytes). The out-of-line constructor
// 0x140214f30 presets the head (session 0xff) and an empty layout.
struct GbbItemLayoutSyncData {
    GbbItemLayoutSyncData();

    NetPacketHead m_head;      // type 0x6f
    GbbItemLayout m_layout08;  // +0x08
};
static_assert(sizeof(GbbItemLayoutSyncData) == 0x3c, "observed payload size");

// CPacketGbbItemLayoutSync : NetPacketBase : INetPacket (vtable
// dat_140f8ede0, 0x18 bytes).
class CPacketGbbItemLayoutSync : public NetPacketBase {
public:
    CPacketGbbItemLayoutSync(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbItemLayoutSync(const GbbItemLayoutSyncData* data);
    ~CPacketGbbItemLayoutSync() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbItemLayoutSync* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbItemLayoutSync : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8ed08, 14 slots), plus Singleton<NeGbbItemLayoutSync> at +0x40
// (vtable dat_140f8ed80, instance dat_141581110). Request sends the item
// layout to every other session slot; receivers forward it to the battle
// system.
class NeGbbItemLayoutSync : public INetworkBroadcast, public XG::Singleton<NeGbbItemLayoutSync> {
public:
    NeGbbItemLayoutSync();
    ~NeGbbItemLayoutSync() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;    // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140215110
    int GetPacketType() override;                  // 0x140215100

    void Request(const GbbItemLayout* layout);     // 0x140215170
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
