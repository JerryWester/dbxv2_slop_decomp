#include "Game/Battle/NeAvater.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include <cstring>

namespace XG { namespace Game {

namespace Lobby {

void LobbyCharaEntry::Clear() {
    for (int i = 0; i < 3; ++i) m_block00.m_unknown00[i] = -1;
    std::memset(m_block00.m_unknown0c, 0, sizeof(m_block00.m_unknown0c));
    for (int i = 0; i < 20; ++i) m_block00.m_unknown20[i] = -1;
    m_block00.m_unknown70 = -1;
    m_block74.m_unknown78 = 0;
    m_block74.m_unk7c = 0;
    m_block74.m_unk80 = 0;
    m_block74.m_unk84 = 0;
    m_block74.m_unknown88 = 0;
    m_unknown8c = 0;
    m_block74.m_unknown74 = 0;
    m_id = -1;
    m_unknown94 = -1;
    m_unknown96 = -1;
    m_unknown98 = -1;
    m_unknown9a = -1;
    m_unknown9c = -1;
    m_unknown9e = -1;
    m_unknowna0 = -1;
    m_unknowna2 = -1;
    m_unknowna4 = -1;
    m_unknowna8 = 0;
    m_name.clear();
    std::memset(&m_blockd0, 0, sizeof(m_blockd0));
}

extern LobbyCharaTable* g_lb_141568240;

}  // namespace Lobby

namespace Battle {

static_assert(sizeof(NeAvater::Entry) == 0xb0, "queue stride");
static_assert(sizeof(NeAvater) == 0x60, "queue after the bases");

NeAvater::NeAvater() { vf01(); }

int NeAvater::GetPacketType() { return 0x17; }

// Stores a received avatar in the lobby character table.
int NeAvater::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const AvaterData* data = static_cast<const AvaterData*>(packet->GetData());
        if (data != nullptr) {
            Lobby::LobbyCharaEntry entry;
            data->Decode(&entry);
            int id = entry.m_id;
            Lobby::LobbyCharaTable* table = Lobby::g_lb_141568240;
            if (table) {
                table->Register(id);
                Lobby::LobbyCharaEntry* slot = table->AddEntry();
                *slot = entry;
                slot->m_id = id;
                table->Set(slot, id);
            }
            return 1;
        }
    }
    return 0;
}

// Sends every queued update, then empties the queue.
void NeAvater::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        if (entry.m_target == -1) {
            AvaterData data = entry.m_data;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketAvater packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
        } else {
            AvaterData data = entry.m_data;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketAvater packet(&data);
            g_14157f0b0->SendTo(&packet, entry.m_target, 1);
        }
    }
    m_queue48.clear();
}

}  // namespace Battle
}}
