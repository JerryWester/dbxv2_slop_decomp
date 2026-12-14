#include "Game/Quest/Cast/EventCastFigureMaster.h"

#include "XG/Heap.h"
#include "Game/Lobby/LobbyCharaEntry.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: the figure kind of a spec value (7..9 figures with a fixed skill,
// 15..18 figures that take an ultimate).
int sub_1408150d0(int value);
// GUESS: the costume a figure chara uses, or -1.
int sub_1408145c0(int chara);

namespace Cast {

extern Lobby::LobbyCharaTable* g_141568240;

EventCastFigureMaster::EventCastFigureMaster() {
    m_state358 = 4;
}

void EventCastFigureMaster::vf151(Lobby::LobbyCharaEntry* entry) {
    EventMobSpec* spec = &m_spec40;
    if (spec->GetQuestCharaId() >= 0) {
        Lobby::LobbyCharaTable* table = g_141568240;
        if (table != nullptr) {
            table->Get(entry, spec->GetQuestCharaId());
        }
        return;
    }
    entry->m_block00.m_unknown00[0] = spec->GetChara();
    entry->m_block00.m_unknown00[1] = spec->GetCostume();
    int kind = sub_1408150d0(m_value36c);
    entry->m_block00.m_unknown00[2] = kind;
    switch (kind) {
    case 7:
        entry->m_unknown9e = static_cast<short>(sub_1402c5b70(1) + 0x212);
        break;
    case 8:
        entry->m_unknown9e = static_cast<short>(sub_1402c5b70(1) + 0x215);
        break;
    case 9:
        entry->m_unknown9e = static_cast<short>(sub_1402c5b70(1) + 0x216);
        break;
    case 15:
    case 16: {
        int skill = 0x143;
        int costume = sub_1408145c0(entry->m_block00.m_unknown00[0]);
        switch (costume) {
        case 1:
            skill = 0x140;
            break;
        case 2:
            skill = 0x141;
            break;
        case 3:
            skill = 0x142;
            break;
        }
        if (costume >= 0) {
            entry->m_block00.m_unknown00[1] = costume;
        }
        entry->m_unknowna4 = static_cast<short>(sub_1402c5b70(5) + skill);
        break;
    }
    case 17:
    case 18:
        entry->m_unknowna4 = static_cast<short>(sub_1402c5b70(5) + 0x143);
        break;
    }
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
