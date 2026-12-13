#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/CPacketAIParentChange.h"
#include "Game/Battle/CPacketAIParentConfirm.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x35 subtype 0x36 (check request), 0x0c bytes.
// GUESS: field names.
struct AIParentConfirmCheckReqData {
    NetPacketHead m_head;  // type 0x35, subtype 0x36
    short m_session08;     // session slot asking
    short m_mob0a;         // quest mob id
};
static_assert(sizeof(AIParentConfirmCheckReqData) == 0x0c, "observed payload size");

// Payload of packet type 0x38 subtype 0x39 (check notice), 0x10 bytes.
struct AIParentConfirmCheckNtcData {
    NetPacketHead m_head;  // type 0x38, subtype 0x39
    int m_session08;       // session slot the notice goes to
    short m_mob0c;
};
static_assert(sizeof(AIParentConfirmCheckNtcData) == 0x10, "observed payload size");

// GUESS: an inlined helper.
inline AIParentConfirmCheckNtcData MakeCheckNotice(int session, short mob) {
    AIParentConfirmCheckNtcData data = {};
    data.m_head.m_type00 = 0x38;
    data.m_head.m_unknown01 = 0x39;
    data.m_head.m_session02 = -1;
    data.m_session08 = session;
    data.m_mob0c = mob;
    return data;
}

// Payload of packet type 0x35 subtype 0x37 (reply request), 0x10 bytes.
struct AIParentConfirmReplyReqData {
    NetPacketHead m_head;  // type 0x35, subtype 0x37
    short m_session08;     // -1 when the parent is not this machine's
    short m_mob0a;
    short m_accepted0c;
    short m_unknown0e;
};
static_assert(sizeof(AIParentConfirmReplyReqData) == 0x10, "observed payload size");

extern NeNetworkManager* g_14157f0b0;

// NeAIParentConfirm : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8b6d0), plus Singleton<NeAIParentConfirm> at +0x40 (vtable
// dat_140f8b748 in the constructor; instance dat_141581930). Confirms with
// the host which machine controls (parents) a quest mob's AI.
class NeAIParentConfirm : public INetworkBroadcast, public XG::Singleton<NeAIParentConfirm> {
public:
    NeAIParentConfirm();  // 0x140202a70
    ~NeAIParentConfirm() override {}

    void vf01() override;                        // 0x140203080
    void vf04(Job::HandlePrefix* job) override;  // 0x140203310
    int vf05(NetPacketBase* packet) override;    // 0x140202d70 (host side)
    int vf06(NetPacketBase* packet) override;    // 0x140202cb0
    int vf07() override;                         // 0x140202c10: packet type 0x35
    int GetPacketType() override;                // 0x140202c00: 0x38

    // GUESS: names.
    int IsEnabled();                                       // 0x140202c20
    inline void AnnounceParent(const AIParentConfirmReplyReqData* reply, int result);
    int OnReplyRequest(NetPacketBase* packet);             // 0x140202eb0
    void QueueReply(int session, int mob, int accepted);   // 0x140203210

private:
    // GUESS: inlined helpers.
    void SendCheckNotice(const AIParentConfirmCheckNtcData& notice) {
        AIParentConfirmCheckNtcData data = notice;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketAIParentConfirmCheckNtc send(&data);
        g_14157f0b0->SendTo(&send, data.m_session08, 1);
    }

    std::vector<AIParentConfirmCheckReqData> m_checks48;   // +0x48
    std::vector<AIParentConfirmReplyReqData> m_replies60;  // +0x60
    std::vector<AIParentConfirmReplyReqData> m_unknown78;  // +0x78 (16-byte elements)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
