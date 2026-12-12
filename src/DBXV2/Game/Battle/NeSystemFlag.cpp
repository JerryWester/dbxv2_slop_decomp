#include "Game/Battle/NeSystemFlag.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Object that receives the flags.
struct SystemFlagState {
    int Apply(unsigned int flags, unsigned short index, int session);  // sub_140806b90
    unsigned int GetFlags();  // ICF 0x1400433e0
    int GetIndex();           // sub_140805d00
};

// GUESS: names (dat_1415681b8).
struct SystemFlagOwner {
    unsigned char m_unknown000[0x930];
    SystemFlagState* m_state930;
};
extern SystemFlagOwner* g_1415681b8;

NeSystemFlag::NeSystemFlag() {
    vf01();
}

int NeSystemFlag::GetPacketType() {
    return 0x11;
}

int NeSystemFlag::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemFlagData* data = static_cast<const SystemFlagData*>(packet->GetData());
    if (data == nullptr || g_1415681b8 == nullptr) {
        return 0;
    }
    return g_1415681b8->m_state930->Apply(data->m_flags0c, data->m_index0a, data->m_session08);
}

// Queues a flag change of the host.
void NeSystemFlag::Request(unsigned int flags, unsigned short index, int session) {
    MonitorLock lock(m_monitor08);
    if (g_14157f0b0 != nullptr && g_14157f0b0->IsHost() && g_1415681b8 != nullptr) {
        Entry entry;
        flags |= 0x80000000;
        entry.m_data00.m_session08 = static_cast<short>(session);
        entry.m_data00.m_flags0c = flags;
        entry.m_data00.m_index0a = index;
        entry.m_target10 = 8;
        entry.m_flag14 = 0;
        m_queue48.push_back(entry);
    }
}

// Queues the flag object's own state under the own session slot.
void NeSystemFlag::RequestState(int flag) {
    MonitorLock lock(m_monitor08);
    if (g_14157f0b0 != nullptr && g_1415681b8 != nullptr) {
        SystemFlagOwner* owner = g_1415681b8;
        int session = g_14157f0b0->m_session50;
        unsigned int flags = owner->m_state930->GetFlags();
        int index = owner->m_state930->GetIndex();
        Entry entry;
        flags |= 0x40000000;
        entry.m_data00.m_session08 = static_cast<short>(session);
        entry.m_data00.m_flags0c = flags;
        entry.m_data00.m_index0a = static_cast<unsigned short>(index);
        entry.m_target10 = 6;
        entry.m_flag14 = flag;
        m_queue48.push_back(entry);
    }
}

// Sends and empties the queue.
void NeSystemFlag::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        int flag = m_queue48[i].m_flag14;
        int target = m_queue48[i].m_target10;
        SystemFlagData data = m_queue48[i].m_data00;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketSystemFlag packet(&data);
        g_14157f0b0->Send(&packet, target, flag);
    }
    m_queue48.clear();
}

CPacketSystemFlag::CPacketSystemFlag(const SystemFlagData* data)
    : NetPacketBase(data, sizeof(SystemFlagData)) {
}

// Out of line: vf04 calls 0x140213970. PARTIAL: the retail deleting
// destructor 0x140213980 inlines it (see CPacketGbbBattleStats).
CPacketSystemFlag::~CPacketSystemFlag() {
}

CPacketSystemFlag* CPacketSystemFlag::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemFlag(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
