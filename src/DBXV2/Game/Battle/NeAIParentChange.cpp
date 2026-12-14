#include "XG/Heap.h"
#include "Game/Battle/NeAIParentChange.h"
#include <cstddef>
#include <cstring>

namespace XG { namespace Game { namespace Battle {

static_assert(offsetof(NeAIParentChange, m_requests48) == 0x48, "request queue");
static_assert(offsetof(NeAIParentChange, m_replies60) == 0x60, "reply queue");
static_assert(offsetof(NeAIParentChange, m_pending78) == 0x78, "pending queue");
static_assert(offsetof(NeAIParentChange, m_serial90) == 0x90, "request serial");
static_assert(offsetof(NeAIParentChange, m_serialsA0) == 0xa0, "peer serials");
static_assert(sizeof(NeAIParentChange) == 0xd8, "observed required prefix");

// Existing battle-system view is opaque here. Its 14 player pointers are
// observed at +0x3a58; no competing complete battle-system type is introduced.
struct AIParentBattleSystem;
extern AIParentBattleSystem* g_1415681c0;
int sub_1400c95f0(void* actor);  // opaque player-code query
void sub_1400d9930(void* actor, int mode);

// Remaining game processing helpers retain their observed caller ABI only.
void sub_140201c90(NeAIParentChange*, int sender, int mob,
                  const AIParentChangeResultData*, int flag);
void sub_140202310(NeAIParentChange*);
void sub_140202590(NeAIParentChange*);

static inline void* GetPlayer(int session) {
    void* actor;
    const unsigned char* storage = reinterpret_cast<const unsigned char*>(g_1415681c0);
    std::memcpy(&actor, storage + 0x3a58 + static_cast<std::ptrdiff_t>(session) * sizeof(void*), sizeof(actor));
    return actor;
}

NeAIParentChange::NeAIParentChange() {
    vf01();
}

int NeAIParentChange::GetPacketType() { return 0x34; }
int NeAIParentChange::vf07() { return 0x33; }

void NeAIParentChange::ApplyMode(void* actor, int mode, int local) {
    if (actor == nullptr) return;
    if (local) {
        switch (mode) {
        case 0: case 2: sub_1400d9930(actor, 0); return;
        case 1: case 3: sub_1400d9930(actor, 1); return;
        default: return;
        }
    } else {
        switch (mode) {
        case 0: case 2: sub_1400d9930(actor, 2); return;
        case 1: case 3: sub_1400d9930(actor, 3); return;
        default: return;
        }
    }
}

int NeAIParentChange::HasSamePlayerCode(int session) {
    int own = g_14157f0b0->m_session50;
    int code = -1;
    if (static_cast<unsigned int>(own) < 14u) {
        void* actor = GetPlayer(own);
        if (actor != nullptr) code = sub_1400c95f0(actor);
    }
    if (static_cast<unsigned int>(session) < 14u) {
        void* actor = GetPlayer(session);
        if (actor != nullptr) return code == sub_1400c95f0(actor);
    }
    return 0;
}

void NeAIParentChange::vf01() {
    INetworkEvent::vf01();
    std::vector<AIParentChangeData> requests;
    m_requests48.swap(requests);
    std::vector<AIParentChangeReplyEntry> replies;
    m_replies60.swap(replies);
    std::vector<AIParentChangePendingEntry> pending;
    m_pending78.swap(pending);
    m_serial90 = 0;
    m_received94 = 0;
    m_unknown98 = 0;
    m_unknown9c = 0;
    for (int i = 0; i < 14; ++i) m_serialsA0[i] = 0;
}

static inline unsigned char ReplyKind(unsigned char kind) {
    switch (kind) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    default: return 0;
    }
}

static inline AIParentChangeResultData MakeReply(int parent, short value, short result,
                                                unsigned char kind) {
    AIParentChangeResultData data = {};
    data.m_mob10 = -1;
    data.m_head.m_type00 = 0x34;
    data.m_head.m_session02 = -1;
    data.m_parent08 = parent;
    data.m_value0c = value;
    data.m_result0e = result;
    data.m_unknown12 = kind;
    return data;
}

int NeAIParentChange::vf05(NetPacketBase* packet) {
    const NetPacketHead* head = static_cast<const NetPacketHead*>(packet->m_data08);
    if (SetReceivedSequence(head->m_sequence04)) {
        const void* raw = packet->GetData();
        if (raw != nullptr) {
            const AIParentChangeData request = *static_cast<const AIParentChangeData*>(raw);
            char sender = request.m_head.m_session02;
            if (static_cast<unsigned char>(sender) <= 13u && m_serialsA0[sender] < request.m_serial14) {
                m_serialsA0[sender] = request.m_serial14;
                unsigned char kind = ReplyKind(request.m_kind10);
                int parent = request.m_parent08;
                int mob = request.m_mob0a;
                AIParentChangeResultData reply = MakeReply(parent, request.m_value0c, request.m_result0e, kind);
                MonitorLock lock(m_monitor08);
                m_replies60.push_back(AIParentChangeReplyEntry(sender, mob, reply));
            }
            return 1;
        }
    }
    return 0;
}

void NeAIParentChange::vf04(Job::HandlePrefix*) {
    if (!m_requests48.empty()) {
        AIParentChangeData request = m_requests48.front();
        request.m_head.SetSession(g_14157f0b0->m_session50);
        request.m_head.m_sequence04 = NextSequence();
        request.m_serial14 = ++m_serial90;
        {
            CPacketAIParentChange packet(&request);
            g_14157f0b0->Send(&packet, 2, 1);
        }
        m_requests48.erase(m_requests48.begin());
    }
    if (!m_replies60.empty()) {
        AIParentChangeReplyEntry reply = m_replies60.front();
        sub_140201c90(this, reply.m_sender00, reply.m_mob04, &reply.m_data08, 1);
        m_replies60.erase(m_replies60.begin());
    }
    sub_140202310(this);
    sub_140202590(this);
}

}}}
