#include "Game/Battle/NeSystemCombiHud.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/Core/MainSystem.h"
#include <cstddef>

namespace XG { namespace Game { namespace Battle {

// Constructor caller ABI only; the original nominal folded method is unknown.
void sub_14001f580(void* object);
extern Core::MainSystem* g_1415681c0;

static_assert(sizeof(NeSystemCombiHud) == 0x48, "factory allocation");
static_assert(offsetof(CombiHudData, m_source0c) == 0x0c, "source slot");
static_assert(offsetof(CombiHudData, m_value18) == 0x18, "third float");
static_assert(offsetof(Core::MainSystem, m_players3a58) == 0x3a58, "player table");

NeSystemCombiHud::NeSystemCombiHud() { sub_14001f580(this); }

int NeSystemCombiHud::GetPacketType() { return 0x62; }

int NeSystemCombiHud::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const CombiHudData* data = static_cast<const CombiHudData*>(packet->GetData());
    if (!data) return 0;
    Core::MainSystem* system = g_1415681c0;
    for (int index = 0; index < 14; ++index) {
        Mob* recipient = system->GetPlayer(static_cast<unsigned int>(index));
        if (recipient && recipient->FuncD0210()) {
            Mob* source = system->GetPlayer(data->m_source0c);
            if (source) {
                recipient->GetCombiHudComponent().Func109DD0(source, data->m_value10,
                                               data->m_value14, data->m_value18);
            }
        }
    }
    return 1;
}

}}}
