#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet types 0x20 (request) and 0x21 (notice), 0x10 bytes.
// GUESS: field names.
struct StageBreakData {
    struct Body {
        short m_object00;  // breakable object, never negative
        short m_player02;  // battle slot that broke it, never negative
        int m_stage04;     // stage the object belongs to
    };

    explicit StageBreakData(unsigned char type) {
        m_head.m_unknown03 = 0;
        m_head.m_type00 = type;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_sequence04 = 0;
        m_body08.m_object00 = -1;
        m_body08.m_player02 = -1;
        m_body08.m_stage04 = -1;
    }

    NetPacketHead m_head;  // type 0x20 or 0x21
    Body m_body08;
};
static_assert(sizeof(StageBreakData) == 0x10, "observed payload size");

// CPacketStageBreakReq : NetPacketBase (vtable dat_140f937a0, type 0x20).
class CPacketStageBreakReq : public NetPacketBase {
public:
    CPacketStageBreakReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketStageBreakReq(const StageBreakData* data);
    ~CPacketStageBreakReq() override;
    int vf01() override;  // folded with CPacketStageBreakNtc::vf01
    static CPacketStageBreakReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const StageBreakData* GetBody(NetPacketBase* packet);
};

// CPacketStageBreakNtc : NetPacketBase (vtable dat_140f937d8, type 0x21).
class CPacketStageBreakNtc : public NetPacketBase {
public:
    CPacketStageBreakNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketStageBreakNtc(const StageBreakData* data);
    ~CPacketStageBreakNtc() override;
    int vf01() override;  // 0x1402272b0
    static CPacketStageBreakNtc* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeStageBreak : INetworkBroadcast : INetworkEvent (vtable dat_140f93678),
// plus Singleton<NeStageBreak> at +0x40 (vtable dat_140f936f0 in the
// constructor; instance dat_141581a60). Destruction of stage objects: a
// player reports it to the host, which applies it and announces it to the
// others on the next update.
class NeStageBreak : public INetworkBroadcast, public XG::Singleton<NeStageBreak> {
public:
    // One accepted break that still has to be announced.
    struct Entry {
        int m_object00;
        int m_player04;
        int m_stage08;
    };

    NeStageBreak();
    ~NeStageBreak() override {}

    // ICF body shared_vfunc_14020C1D0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140226ea0
    int vf05(NetPacketBase* packet) override;    // 0x140226c80
    int vf06(NetPacketBase* packet) override;    // 0x140226bf0
    int vf07() override;                         // 0x140226be0: request type
    int GetPacketType() override;                // 0x140226bd0
    int vf09() override;                         // ICF ret_1_14001FA10
    int vf10() override;                         // ICF ret_1_14001FA10

    // Reports a broken object (GUESS: name).
    void Request(int session, int object, int player, int stage);  // 0x140226dd0

private:
    std::vector<Entry> m_queue48;  // +0x48
    int m_requests60;              // requests sent so far, used as sequence
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
