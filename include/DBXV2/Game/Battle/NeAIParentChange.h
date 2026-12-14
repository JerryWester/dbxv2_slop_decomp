#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/CPacketAIParentChange.h"
#include <vector>

namespace XG { namespace Game { namespace Battle {

// GUESS: names. Observed request payload, packet type 0x33.
struct AIParentChangeData {
    NetPacketHead m_head;
    short m_parent08;
    short m_mob0a;
    short m_value0c;
    short m_result0e;
    unsigned char m_kind10;
    unsigned char m_unknown11[3];
    unsigned int m_serial14;
};
static_assert(sizeof(AIParentChangeData) == 0x18, "parent-change request extent");

struct AIParentChangeReplyEntry {
    AIParentChangeReplyEntry(int sender, int mob, const AIParentChangeResultData& data)
        : m_sender00(sender), m_mob04(mob), m_data08(data) {}
    int m_sender00;
    int m_mob04;
    AIParentChangeResultData m_data08;
};
static_assert(sizeof(AIParentChangeReplyEntry) == 0x1c, "queued parent reply stride");

// Only storage stride and trivial teardown are known for this third queue.
struct AIParentChangePendingEntry {
    unsigned int m_unknown[9];
};
static_assert(sizeof(AIParentChangePendingEntry) == 0x24, "pending parent record stride");

extern NeNetworkManager* g_14157f0b0;

// Native RTTI has INetworkEvent directly, and Singleton at +0x40.
// This recovers the required 0xd8-byte prefix, not the full allocation/API.
class NeAIParentChange : public INetworkEvent, public XG::Singleton<NeAIParentChange> {
public:
    NeAIParentChange();
    ~NeAIParentChange() override {}
    void vf01() override;
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;
    int vf06(NetPacketBase* packet) override;  // shared cast/mob contracts still pending
    int vf07() override;
    int GetPacketType() override;
    // Folded zero-return providers at 0x14001f590, outside this TU's scope.
    int vf09() override;
    int vf10() override;

    // Observed storage. Names/access are not recovered original declarations.
    std::vector<AIParentChangeData> m_requests48;
    std::vector<AIParentChangeReplyEntry> m_replies60;
    std::vector<AIParentChangePendingEntry> m_pending78;
    unsigned int m_serial90;
    unsigned int m_received94;
    unsigned int m_unknown98;
    unsigned int m_unknown9c;
    unsigned int m_serialsA0[14];

private:
    // GUESS: names/access; the first helper does not read its event receiver.
    void ApplyMode(void* actor, int mode, int local);
    int HasSamePlayerCode(int session);
};

}}}
