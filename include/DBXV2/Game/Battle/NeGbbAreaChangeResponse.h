#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x73 payload (0x0c bytes), preset by its inline constructor.
struct GbbAreaChangeResponseData {
    GbbAreaChangeResponseData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x73;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x73
    short m_player08;      // requesting player
    short m_approved0a;
};
static_assert(sizeof(GbbAreaChangeResponseData) == 0x0c, "observed payload size");

// CPacketGbbAreaChangeResponse : NetPacketBase (vtable dat_140f8e828).
class CPacketGbbAreaChangeResponse : public NetPacketBase {
public:
    CPacketGbbAreaChangeResponse(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbAreaChangeResponse(const GbbAreaChangeResponseData* data);
    ~CPacketGbbAreaChangeResponse() override;
    // Slot 1 inherits NetPacketBase::vf01 (native vtable +8: 0x1401ff590).
    static CPacketGbbAreaChangeResponse* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// GUESS: names. Area change handler at battle system +0xd5e0.
struct GbbAreaChangeHandler {
    // sub_1401a1600
    int Approve(int kind, int player, int area, int unknown0e, int unknown10);
    void SetResult(int player, int result);  // sub_1401a35b0: +0x1c98 table
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbAreaChangeBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xd5e0];
    GbbAreaChangeHandler m_handlerd5e0;  // +0xd5e0
};
extern GbbAreaChangeBattleSystem* g_1415681c0;

// NeGbbAreaChangeResponse : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8e750), plus Singleton<NeGbbAreaChangeResponse> at +0x40 (vtable
// dat_140f8e7c8 in the constructor; instance dat_1415819a0). Tells a
// player whether its area change (NeGbbAreaChangeApproval) was approved.
class NeGbbAreaChangeResponse : public INetworkBroadcast,
                                public XG::Singleton<NeGbbAreaChangeResponse> {
public:
    NeGbbAreaChangeResponse();
    ~NeGbbAreaChangeResponse() override {}

    // ICF body shared_vfunc_1401DAE10 (inlined into the constructor).
    void vf01() override { INetworkBroadcast::vf01(); }
    void vf04(Job::HandlePrefix* job) override;  // ICF empty 0x14001f580
    int vf06(NetPacketBase* packet) override;  // 0x140214050
    int GetPacketType() override;              // 0x140214040
    int vf10() override;                       // ICF ret_1_14001FA10

    void Request(int player, int result);  // 0x1402140d0
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
