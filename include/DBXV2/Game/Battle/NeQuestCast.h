#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Battle {

// Stands in for the RTTI bases INetworkBroadcast : INetworkEvent. The
// constructor is INetworkEvent's (0x1401fd170: vptr, Monitor(0), zeroes).
class NeQuestCastBase {
public:
    NeQuestCastBase();
    virtual ~NeQuestCastBase() {}
    virtual void vf01();  // 0x14001f580 (shared empty body)

protected:
    int NextSequence();   // sub_1401fd1e0: ++m_sequence30

protected:
    XG::Monitor m_monitor;       // +0x08 (0x28B)
    unsigned char m_pad30[0x10]; // +0x30..+0x40
};

// Common prefix of the packet payloads vf04 stamps before each resend.
struct NePacketHead {
    unsigned char m_unknown00[2];
    unsigned char m_session02;  // low byte of the network manager's +0x50
    unsigned char m_unknown03;
    int m_sequence04;           // NextSequence()
};

// A queued packet: payload plus resend timing (vf04). The resend count is
// compared unsigned; once it reaches the limit the entry's id is passed to
// the send call and the entry is erased.
template <unsigned int BodySize>
struct NeQueued {
    int m_id;               // +0x00
    int m_target;           // +0x04
    NePacketHead m_head;    // +0x08
    unsigned char m_body[BodySize];
    float m_timer;
    float m_interval;
    unsigned int m_count;
    unsigned int m_limit;
    int m_unknown;
};

struct NeElem88 : NeQueued<0x64> {};
struct NeElem30 : NeQueued<0x0c> {};
struct NeElem38 : NeQueued<0x14> {};
struct NeElem34 : NeQueued<0x10> {};
struct NeElem3C : NeQueued<0x18> {};
static_assert(sizeof(NeElem88) == 0x88, "observed element stride");
static_assert(sizeof(NeElem30) == 0x30, "observed element stride");
static_assert(sizeof(NeElem38) == 0x38, "observed element stride");
static_assert(sizeof(NeElem34) == 0x34, "observed element stride");
static_assert(sizeof(NeElem3C) == 0x3c, "observed element stride");

// Packet wrappers built on the stack around a queued payload. Each has an
// out-of-line constructor (payload pointer) and destructor.
#define XG_NE_PACKET(name, ctor_va, dtor_va)        \
    class name {                                    \
    public:                                         \
        explicit name(const NePacketHead* payload); \
        ~name();                                    \
    private:                                        \
        void* m_storage[3];                         \
    };
XG_NE_PACKET(CPacketQuestCast, 0x14020b570, 0x14020b5a0)
XG_NE_PACKET(CPacketQuestCast_Dead, 0x14020b8d0, 0x14020b900)
XG_NE_PACKET(CPacketQuestCast_Rebirth, 0x14020bc30, 0x14020bc60)
XG_NE_PACKET(CPacketQuestCast_AreaChange, 0x14020b690, 0x14020b6c0)
XG_NE_PACKET(CPacketQuestCast_Paramater, 0x14020bb10, 0x14020bb40)
XG_NE_PACKET(CPacketQuestCast_Damage, 0x14020b7b0, 0x14020b7e0)
XG_NE_PACKET(CPacketQuestCast_Replace, 0x14020bd50, 0x14020bd80)
XG_NE_PACKET(CPacketQuestCast_Event, 0x14020b9f0, 0x14020ba20)
XG_NE_PACKET(CPacketQuestCast_RisanParentChange, 0x14020be70, 0x14020bea0)
#undef XG_NE_PACKET

// Built inline by the owner's constructor: both sequences are zeroed, the
// flag is set to one and both are cleared.
struct NeSub38 {
    NeSub38() {
        m_flag00 = 1;
        m_vec08.clear();
        m_vec20.clear();
    }
    ~NeSub38();  // sub_140209920
    int m_flag00;               // +0x00
    std::vector<int> m_vec08;   // +0x08 (element type not recovered)
    std::vector<int> m_vec20;   // +0x20 (element type not recovered)
};
static_assert(sizeof(NeSub38) == 0x38, "observed member stride");

class NeQuestCast : public NeQuestCastBase, public XG::Singleton<NeQuestCast> {
public:
    NeQuestCast();
    virtual ~NeQuestCast();
    void vf01() override;
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();

private:

private:
    std::vector<NeElem88> m_vec048;  // +0x048
    std::vector<NeElem30> m_vec060;  // +0x060
    std::vector<NeElem30> m_vec078;  // +0x078
    std::vector<NeElem38> m_vec090;  // +0x090
    std::vector<NeElem38> m_vec0a8;  // +0x0a8
    std::vector<NeElem38> m_vec0c0;  // +0x0c0
    std::vector<NeElem34> m_vec0d8;  // +0x0d8
    std::vector<NeElem3C> m_vec0f0;  // +0x0f0
    std::vector<NeElem34> m_vec108;  // +0x108
    NeSub38 m_sub120;                // +0x120
    NeSub38 m_sub158;                // +0x158
    NeSub38 m_sub190;                // +0x190
    NeSub38 m_sub1c8;                // +0x1c8
    NeSub38 m_sub200;                // +0x200
    NeSub38 m_sub238;                // +0x238
    NeSub38 m_sub270;                // +0x270
    NeSub38 m_sub2a8;                // +0x2a8
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
