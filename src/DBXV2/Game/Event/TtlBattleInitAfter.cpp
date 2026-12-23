#include "Game/Event/TtlBattleInitAfter.h"
#include <cstring>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

extern NeNetworkManager* g_14157f0b0;

}  // namespace Battle

namespace Event {

IPhase* TtlBattleInitAfter::Create(int mode) {
    return XG_NEW TtlBattleInitAfter();
}

void TtlBattleInitAfter::Start() { SetState(&TtlBattleInitAfter::StateBegin); }

void TtlBattleInitAfter::StateBegin() {
    if (Battle::g_14157f0b0->IsConnected()) {
        SetState(&TtlBattleInitAfter::StateSendReady);
    } else {
        SetState(&TtlBattleInitAfter::StateEnd);
    }
}

void TtlBattleInitAfter::StateSendReady() {
    m_ready.Start();
    Battle::RawPacketTTLReady packet;
    std::memset(&packet, 0, sizeof(packet));
    packet.m_type = Battle::RawPacketTTLReady::TYPE;
    packet.m_target = Battle::RawPacketTTL::TARGET_ALL;
    packet.m_session = static_cast<unsigned char>(Battle::NeNetworkManager::GetOwnSession());
    m_ready.Send(packet);
    SetState(&TtlBattleInitAfter::StateWaitReady);
}

void TtlBattleInitAfter::StateWaitReady() {
    m_ready.Update();
    if (!m_ready.IsFinished()) return;
    m_ready.Stop();
    SetState(&TtlBattleInitAfter::StateEnd);
}

void TtlBattleInitAfter::StateEnd() { m_finished = 1; }

}  // namespace Event
}  // namespace Game
}  // namespace XG
