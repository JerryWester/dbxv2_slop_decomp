#include "Game/Battle/NeSystemCombiDownRecovery.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/Core/MainSystem.h"
#include <cstddef>

namespace XG { namespace Game { namespace Battle {

extern Core::MainSystem* g_1415681c0;

static_assert(sizeof(NeSystemCombiDownRecovery) == 0x48, "no members after the bases");
static_assert(offsetof(CombiDownRecoveryData, m_player0d) == 0x0d, "player slot");

NeSystemCombiDownRecovery::NeSystemCombiDownRecovery() { vf01(); }

int NeSystemCombiDownRecovery::GetPacketType() { return 0x63; }

int NeSystemCombiDownRecovery::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const CombiDownRecoveryData* data = static_cast<const CombiDownRecoveryData*>(packet->GetData());
    if (!data) return 0;
    Core::MainSystem* system = g_1415681c0;
    for (int index = 0; index < 14; ++index) {
        Mob* player = system->GetPlayer(static_cast<unsigned int>(index));
        if (player && player->FuncD02D0() && player->GetIndex() == data->m_player0d &&
            player->Func120520() &&
            player->GetCombiHudComponent().Func108810(data->m_value08)) {
            player->GetCombiHudComponent().Func109B30(1);
        }
    }
    return 1;
}

}}}
