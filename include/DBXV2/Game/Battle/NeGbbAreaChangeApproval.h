#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x72 payload (0x14 bytes), preset by its inline constructor.
struct GbbAreaChangeApprovalData {
    GbbAreaChangeApprovalData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x72;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x72
    short m_kind08;        // GUESS: name
    short m_player0a;      // requesting player
    short m_area0c;        // GUESS: name
    short m_unknown0e;
    short m_unknown10;
};
static_assert(sizeof(GbbAreaChangeApprovalData) == 0x14, "observed payload size");

// CPacketGbbAreaChangeApproval : NetPacketBase (vtable dat_140f8e668).
class CPacketGbbAreaChangeApproval : public NetPacketBase {
public:
    CPacketGbbAreaChangeApproval(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbAreaChangeApproval(const GbbAreaChangeApprovalData* data);
    ~CPacketGbbAreaChangeApproval() override;
    // Slot 1 inherits NetPacketBase::vf01 (native vtable +8: 0x1401ff590).
    static CPacketGbbAreaChangeApproval* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbAreaChangeApproval : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8e590), plus Singleton<NeGbbAreaChangeApproval> at +0x40 (vtable
// dat_140f8e608 in the constructor; instance dat_1415811e8). Asks the host to
// approve a player's area change; NeGbbAreaChangeResponse carries the answer.
class NeGbbAreaChangeApproval : public INetworkBroadcast,
                                public XG::Singleton<NeGbbAreaChangeApproval> {
public:
    NeGbbAreaChangeApproval();
    ~NeGbbAreaChangeApproval() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;  // 0x140213ba0
    int GetPacketType() override;              // 0x140213b90
    int vf10() override;                       // ICF ret_1_14001FA10

    // 0x140213c80
    int Request(int kind, int player, int area, int unknown0e, int unknown10);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
