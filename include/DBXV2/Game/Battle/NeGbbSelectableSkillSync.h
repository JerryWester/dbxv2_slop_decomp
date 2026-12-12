#pragma once
#include <algorithm>
#include <cstddef>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: a player's selectable skill set, six ids (-1: none).
struct GbbSelectableSkillSet {
    // Not a constructor: the payload presets its head first.
    void Reset() {
        for (int i = 0; i < 6; ++i) {
            m_ids[i] = -1;
        }
    }
    int m_ids[6];
};
static_assert(sizeof(GbbSelectableSkillSet) == 0x18, "observed copy size");

// Packet type 0x6c payload (0x20 bytes). The constructor presets the head, then
// an empty skill set. GUESS: form of the clear over head bytes +3..+7; a plain
// loop, memset or separate member stores do not give the retail stores.
struct GbbSelectableSkillSyncData {
    GbbSelectableSkillSyncData() {
        m_head.m_type00 = 0x6c;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        std::fill_n(reinterpret_cast<unsigned char*>(&m_head) + offsetof(NetPacketHead, m_unknown03),
                    sizeof(NetPacketHead) - offsetof(NetPacketHead, m_unknown03), 0);
        m_skills08.Reset();
    }

    NetPacketHead m_head;            // type 0x6c
    GbbSelectableSkillSet m_skills08;  // +0x08
};
static_assert(sizeof(GbbSelectableSkillSyncData) == 0x20, "observed payload size");

// CPacketGbbSelectableSkillSync : NetPacketBase (vtable dat_140f8f9b0).
class CPacketGbbSelectableSkillSync : public NetPacketBase {
public:
    CPacketGbbSelectableSkillSync(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbSelectableSkillSync(const GbbSelectableSkillSyncData* data);
    ~CPacketGbbSelectableSkillSync() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbSelectableSkillSync* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbSelectableSkillSync : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8f8d8), plus Singleton<NeGbbSelectableSkillSync> at +0x40
// (vtable dat_140f8f950 in the constructor; instance dat_141581200).
class NeGbbSelectableSkillSync : public INetworkBroadcast,
                                 public XG::Singleton<NeGbbSelectableSkillSync> {
public:
    NeGbbSelectableSkillSync();
    ~NeGbbSelectableSkillSync() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;    // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;      // 0x140217280
    int GetPacketType() override;                  // 0x140217270
    int vf09() override;                           // ICF ret_1_14001FA10

    void Request(const GbbSelectableSkillSet* skills);  // 0x1402172e0
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
