#include "Game/Battle/NeSystemCombiNoticeSE.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Quest/Attach/AttachChara.h"
#include <cstddef>

namespace XG { namespace Game { namespace Battle {

// Observed caller ABIs only; provider bodies and original nominal signatures are unknown.
void sub_14001f580(void* object);
Quest::Attach::AttachChara* sub_1408147f0(Mob* mob);
int sub_140815700();
extern Core::MainSystem* g_1415681c0;

static_assert(sizeof(NeSystemCombiNoticeSE) == 0x48, "factory allocation");
static_assert(offsetof(CombiNoticeSEData, m_value0a) == 0x0a, "dispatch value");
static_assert(offsetof(CombiNoticeSEData, m_value0c) == 0x0c, "comparison value");

NeSystemCombiNoticeSE::NeSystemCombiNoticeSE() { sub_14001f580(this); }
int NeSystemCombiNoticeSE::GetPacketType() { return 0x64; }

int NeSystemCombiNoticeSE::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const CombiNoticeSEData* data = static_cast<const CombiNoticeSEData*>(packet->GetData());
    if (!data) return 0;
    Core::MainSystem* system = g_1415681c0;
    for (int index = 0; index < 14; ++index) {
        Mob* recipient = system->GetPlayer(static_cast<unsigned int>(index));
        if (recipient && recipient->IsLocalPlayer()) {
            if (system->IsGbbMode()) {
                Quest::Attach::AttachChara* record = sub_1408147f0(recipient);
                if (!record) continue;
                // Existing view's slot87 name is a guess; preserve both calls and their order.
                const int value = record->GetCharaCode();
                if (value == sub_140815700()) continue;
                if (record->GetCharaCode() != data->m_value0c) continue;
            }
            recipient->GetCombiHudComponent().Func108C30(data->m_value0a);
        }
    }
    return 1;
}

}}}
