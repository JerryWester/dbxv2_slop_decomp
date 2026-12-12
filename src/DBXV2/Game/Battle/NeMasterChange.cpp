#include "Game/Battle/NeMasterChange.h"

namespace XG {
namespace Game {
namespace Battle {

NeMasterChange::NeMasterChange() {
    vf01();
}

int NeMasterChange::GetPacketType() {
    return 4;
}

// Makes the named session slot the host.
int NeMasterChange::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MasterChangeData* data = static_cast<const MasterChangeData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    g_14157f0b0->SetHostSession(data->m_session08);
    return 1;
}

// Sends and empties the queue.
void NeMasterChange::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        MasterChangeData data = m_queue48[i];
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketMasterChange packet(&data);
        g_14157f0b0->Send(&packet, 4, 1);
    }
    m_queue48.clear();
}

CPacketMasterChange::CPacketMasterChange(const MasterChangeData* data)
    : NetPacketBase(data, sizeof(MasterChangeData)) {
}

// Out of line: vf04 calls 0x14021bd90. PARTIAL: the retail deleting
// destructor 0x14021bda0 inlines it (see CPacketGbbBattleStats).
CPacketMasterChange::~CPacketMasterChange() {
}

CPacketMasterChange* CPacketMasterChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterChange(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
