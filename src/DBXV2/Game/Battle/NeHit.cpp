#include "Game/Battle/NeHit.h"

namespace XG {
namespace Game {
namespace Battle {

NeHit::NeHit() {
    vf01();
}

void NeHit::ClearReceived() {
    m_received60.clear();
}

void NeHit::GetReceived(std::vector<HitData>& out) {
    out = m_received60;
}

int NeHit::GetPacketType() {
    return 0x52;
}

// Keeps a hit sent by another player until it is collected.
int NeHit::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const HitData* data = static_cast<const HitData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    m_received60.push_back(*data);
    return 1;
}

void NeHit::Request(int target, const HitData& data, int flag) {
    MonitorLock lock(m_monitor08);
    m_queue48.push_back(Entry(target, data, flag));
}

// Sends every queued hit with one sequence number, then empties the queue.
void NeHit::vf04(Job::HandlePrefix* job) {
    int session = g_14157f0b0->m_session50;
    int sequence = NextSequence();
    for (Entry entry : m_queue48) {
        entry.m_data04.m_head.m_session02 = static_cast<char>(session);
        entry.m_data04.m_head.m_sequence04 = sequence;
        HitData data(entry.m_data04);
        CPacketHit packet(&data);
        if (NeNetworkManager* manager = g_14157f0b0) {
            manager->SendTo(&packet, entry.m_target00, entry.m_flag50);
        }
    }
    m_queue48.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
