#include "Game/Battle/NeMobStateReceiveFrame.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMobStateReceive* CPacketMobStateReceive::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMobStateReceive(data, size);
}

NeMobStateReceiveFrame::NeMobStateReceiveFrame() {
    vf01();
}

void NeMobStateReceiveFrame::Reset() {
    std::memset(m_frames48, -1, sizeof(m_frames48));
}

int NeMobStateReceiveFrame::GetPacketType() {
    return 0x27;
}

// Records the frame another player reports.
int NeMobStateReceiveFrame::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MobStateReceiveData* data = static_cast<const MobStateReceiveData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    m_frames48[data->m_head.m_session02] = data->m_frame08;
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
