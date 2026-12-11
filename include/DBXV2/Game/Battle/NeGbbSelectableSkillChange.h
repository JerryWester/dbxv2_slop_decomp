#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x6d payload (0x18 bytes): a selectable-skill change for a
// battle player slot. GUESS: meanings after the slot. The empty user
// constructor keeps /GS off the Request locals (see AreaLockData).
struct GbbSelectableSkillChangeData {
    GbbSelectableSkillChangeData() {}

    NetPacketHead m_head;  // type 0x6d
    short m_slot08;
    short m_value0a;
    short m_value0c;
    short m_unknown0e;
    int m_value10;
    short m_value14;
    short m_value16;
};
static_assert(sizeof(GbbSelectableSkillChangeData) == 0x18, "observed payload size");

// Packet type 0x6e payload (0x10 bytes): the synced (confirmed) change.
struct GbbSelectableSkillChangeSyncedData {
    GbbSelectableSkillChangeSyncedData() {}

    NetPacketHead m_head;  // type 0x6e
    short m_slot08;        // preset -1
    short m_value0a;       // preset -1
    int m_value0c;
};
static_assert(sizeof(GbbSelectableSkillChangeSyncedData) == 0x10, "observed payload size");

// CPacketGbbSelectableSkillChange : NetPacketBase (vtable dat_140f8f7b8).
// NeGbbItemStateNotice also sends its payload in this packet.
class CPacketGbbSelectableSkillChange : public NetPacketBase {
public:
    CPacketGbbSelectableSkillChange(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbSelectableSkillChange(const GbbSelectableSkillChangeData* data);
    ~CPacketGbbSelectableSkillChange() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbSelectableSkillChange* Create(const void* data, int size);
};

// CPacketGbbSelectableSkillChangeSynced : NetPacketBase (vtable dat_140f8f7f0).
class CPacketGbbSelectableSkillChangeSynced : public NetPacketBase {
public:
    CPacketGbbSelectableSkillChangeSynced(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbSelectableSkillChangeSynced(const GbbSelectableSkillChangeSyncedData* data);
    ~CPacketGbbSelectableSkillChangeSynced() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbSelectableSkillChangeSynced* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbSelectableSkillChange : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8f5f8), plus Singleton<NeGbbSelectableSkillChange> at +0x40
// (vtable dat_140f8f670 in the constructor, dat_140f8f5e8 in the
// destructors; instance dat_1415811f8).
class NeGbbSelectableSkillChange : public INetworkBroadcast,
                                   public XG::Singleton<NeGbbSelectableSkillChange> {
public:
    NeGbbSelectableSkillChange();
    ~NeGbbSelectableSkillChange() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04() override;                          // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140216bd0
    int GetPacketType() override;                  // 0x140216bb0
    int vf10() override;                           // ICF ret_1_14001FA10

    // GUESS: name and value meanings.
    void Request(short slot, int value0a, int value0c, int value10, short value14,
                 short value16);  // 0x140216c90
};

// NeGbbSelectableSkillChangeSynced : INetworkBroadcast : INetworkEvent
// (vtable dat_140f8f690), plus Singleton<NeGbbSelectableSkillChangeSynced>
// at +0x40 (vtable dat_140f8f708 in the constructor; instance
// dat_1415811f0).
class NeGbbSelectableSkillChangeSynced : public INetworkBroadcast,
                                         public XG::Singleton<NeGbbSelectableSkillChangeSynced> {
public:
    NeGbbSelectableSkillChangeSynced();
    ~NeGbbSelectableSkillChangeSynced() override {}

    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04() override;                          // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140216c30
    int GetPacketType() override;                  // 0x140216bc0
    int vf10() override;                           // ICF ret_1_14001FA10

    // GUESS: name and value meanings. Sends to the given slot only.
    void Request(short slot, int value0a, int value0c);  // 0x140216e00
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
