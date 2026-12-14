#include "Game/Battle/NeAIParentConfirm.h"

#include <algorithm>

int xv2p_ProtectIsGbbMode();

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. The battle system (dat_1415681c0).
struct AIParentBattleSystem {
    int IsGbb();        // sub_140155f70
    int Func156360();   // sub_140156360
    int IsGbbMode();    // xv2p_ProtectIsGbbMode
};
extern AIParentBattleSystem* g_1415681c0;

// GUESS: names. The AI parent a quest mob reports.
struct AIParentInfo {
    unsigned char m_unknown0000[0x44];
    int m_value44;
    unsigned char m_unknown0048[0x27cc - 0x48];
    int m_parent27cc;
};

// GUESS: names. A quest mob.
class AIParentMob {
public:
    int GetParentSession();  // sub_1407de4b0
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual AIParentInfo* GetParentInfo();  // slot 37
};

// GUESS: names. Quest state object with the mode test (slot 18).
class AIParentQuestState {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual int GetMode();  // slot 18
};

// GUESS: names. Quest battle system (dat_1415681b8).
struct AIParentQuestSystem {
    AIParentMob* FindMob(int id);  // sub_14006a7a0

    unsigned char m_unknown000[0xa00];
    AIParentQuestState* m_statea00;
};
extern AIParentQuestSystem* g_1415681b8;

NeAIParentConfirm::NeAIParentConfirm() {
    vf01();
}

int NeAIParentConfirm::GetPacketType() {
    return 0x38;
}

int NeAIParentConfirm::vf07() {
    return 0x35;
}

// GUESS: name. The host announces itself as the mob's AI parent.
inline void NeAIParentConfirm::AnnounceParent(const AIParentConfirmReplyReqData* reply, int result) {
    if (g_14157f0b0->GetLocalPlayer() != g_14157f0b0->m_session50) {
        return;
    }
    AIParentQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    AIParentMob* target = quest->FindMob(reply->m_mob0a);
    if (target == nullptr) {
        return;
    }
    AIParentInfo* info = target->GetParentInfo();
    if (info == nullptr) {
        return;
    }
    int parent = info->m_parent27cc;
    AIParentChangeResultData data = {};
    data.m_mob10 = -1;
    data.m_head.m_type00 = 0x34;
    data.m_head.m_session02 = -1;
    data.m_head.SetSession(g_14157f0b0->m_session50);
    data.m_head.m_sequence04 = NextSequence();
    data.m_parent08 = parent;
    data.SetValue(info->m_value44);
    data.m_result0e = static_cast<short>(result);
    data.m_mob10 = reply->m_mob0a;
    data.m_unknown12 = 0;
    CPacketAIParentChangeResult send(&data);
    g_14157f0b0->Send(&send, result + 2, 0);
}

// Online quest battles outside GBB, and GBB in quest modes 4 and 5.
int NeAIParentConfirm::IsEnabled() {
    if (!g_14157f0b0->IsConnected()) {
        return 0;
    }
    if (g_1415681c0->Func156360()) {
        return 0;
    }
    AIParentBattleSystem* battle = g_1415681c0;
    if (!battle->IsGbb()) {
        if (!battle->IsGbbMode()) {
            return 0;
        }
        AIParentQuestSystem* quest = g_1415681b8;
        if (quest != nullptr) {
            AIParentQuestState* state = quest->m_statea00;
            if (state == nullptr) {
                return 0;
            }
            switch (state->GetMode()) {
            case 4:
            case 5:
                break;
            default:
                return 0;
            }
        }
    }
    return 1;
}

// A check notice from the host: reply whether this machine parents the mob.
int NeAIParentConfirm::vf06(NetPacketBase* packet) {
    if (packet->GetSubType() != 0x39) {
        return 1;
    }
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 1;
    }
    const AIParentConfirmCheckNtcData* data =
        static_cast<const AIParentConfirmCheckNtcData*>(packet->GetData());
    if (data == nullptr) {
        return 1;
    }
    if (!IsEnabled()) {
        return 1;
    }
    AIParentQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return 1;
    }
    AIParentMob* mob = quest->FindMob(data->m_mob0c);
    if (mob == nullptr) {
        return 1;
    }
    int session = g_14157f0b0->m_session50;
    if (session == data->m_session08) {
        if (mob->GetParentSession() == session) {
            QueueReply(data->m_session08, data->m_mob0c, 1);
        } else {
            QueueReply(-1, data->m_mob0c, 0);
        }
    }
    return 1;
}

// Host side: forwards a check request to the asked session, handles replies.
int NeAIParentConfirm::vf05(NetPacketBase* packet) {
    switch (packet->GetSubType()) {
    case 0x36: {
        if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            break;
        }
        const AIParentConfirmCheckReqData* request =
            static_cast<const AIParentConfirmCheckReqData*>(packet->GetData());
        if (request == nullptr) {
            break;
        }
        if (!IsEnabled()) {
            break;
        }
        AIParentConfirmCheckNtcData notice = MakeCheckNotice(request->m_session08, request->m_mob0a);
        SendCheckNotice(notice);
        break;
    }
    case 0x37:
        OnReplyRequest(packet);
        break;
    }
    return 1;
}

// Host side: a reply from the machine asked. If it does not parent the mob
// (any more), the host announces itself as the new parent.
int NeAIParentConfirm::OnReplyRequest(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const AIParentConfirmReplyReqData* reply =
            static_cast<const AIParentConfirmReplyReqData*>(packet->GetData());
        if (reply != nullptr) {
            if (!IsEnabled()) {
                return 1;
            }
            AIParentQuestSystem* quest = g_1415681b8;
            if (quest != nullptr) {
                AIParentMob* mob = quest->FindMob(reply->m_mob0a);
                if (mob != nullptr && g_14157f0b0->m_session50 == reply->m_session08 &&
                    reply->m_accepted0c == 1 && mob->GetParentSession() == reply->m_session08) {
                    return 1;
                }
            }
            AnnounceParent(reply, 1);
            return 1;
        }
    }
    return 0;
}

void NeAIParentConfirm::vf01() {
    INetworkBroadcast::vf01();
    std::vector<AIParentConfirmCheckReqData> checks;
    m_checks48.swap(checks);
    std::vector<AIParentConfirmReplyReqData> replies;
    m_replies60.swap(replies);
    std::vector<AIParentConfirmReplyReqData> unknown;
    m_unknown78.swap(unknown);
}

// GUESS: an inlined helper.
static inline void PushUnique(std::vector<AIParentConfirmReplyReqData>& replies,
                              AIParentConfirmReplyReqData reply) {
    if (std::find_if(replies.begin(), replies.end(),
                     [&](const AIParentConfirmReplyReqData& queued) {
                         return queued.m_mob0a == reply.m_mob0a &&
                                queued.m_session08 == reply.m_session08;
                     }) != replies.end()) {
        return;
    }
    replies.push_back(reply);
}

// Queues a reply unless the same one is already queued.
void NeAIParentConfirm::QueueReply(int session, int mob, int accepted) {
    AIParentConfirmReplyReqData data = {};
    data.m_head.m_type00 = 0x35;
    data.m_head.m_unknown01 = 0x37;
    data.m_head.m_session02 = -1;
    data.m_session08 = static_cast<short>(session);
    data.m_mob0a = static_cast<short>(mob);
    data.m_accepted0c = accepted == 1;
    MonitorLock lock(m_monitor08);
    if (!IsEnabled()) {
        return;
    }
    PushUnique(m_replies60, data);
}

// Sends the oldest queued check request and reply.
void NeAIParentConfirm::vf04(Job::HandlePrefix* job) {
    if (!m_checks48.empty()) {
        {
            AIParentConfirmCheckReqData data = m_checks48.front();
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketAIParentConfirmCheckReq send(&data);
            g_14157f0b0->Send(&send, 2, 1);
        }
        m_checks48.erase(m_checks48.begin());
    }
    if (!m_replies60.empty()) {
        {
            AIParentConfirmReplyReqData data = m_replies60.front();
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketAIParentConfirmReplyReq send(&data);
            g_14157f0b0->Send(&send, 2, 1);
        }
        m_replies60.erase(m_replies60.begin());
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
