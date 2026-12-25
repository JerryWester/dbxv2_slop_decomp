// The resource that the lobbies keep for one character.
#include "Game/Lobby/CharaResourceEntry.h"
#include "Game/Lobby/LobbyCharaResourceBase.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: name, as in ILobbyChara.cpp. Only declared.
class LobbyCharaDataPool {
public:
    void sub_1403c3c50(int id, int isUsed);  // 0x1403c3c50
};
extern LobbyCharaDataPool* dat_141588770;

CharaResourceEntry::CharaResourceEntry() {
    m_unknown00 = 0;
    m_state04 = 0;
    m_resource08 = nullptr;
    m_priority10 = 0;
    m_is_dropped14 = 0;
    m_time18 = 0.0f;
}

void CharaResourceEntry::sub_140416c00() {
    m_unknown00 = 0;
    m_state04 = 0;
    m_resource08 = nullptr;
    m_priority10 = 0;
    m_is_dropped14 = 0;
    m_time18 = 0.0f;
}

void CharaResourceEntry::CreateResource(int kind) {
    switch (kind) {
    case 1:
        m_resource08 = XG_NEW LobbyCharaResourceBase();
        break;
    }
    m_unknown00 = kind;
}

int CharaResourceEntry::Release() {
    switch (m_state04) {
    case 1:
    case 4:
    case 5:
        sub_140416da0();
        m_priority10 = 0;
        m_is_dropped14 = 0;
        m_time18 = 0.0f;
        m_resource08 = nullptr;
        m_unknown00 = 0;
        m_state04 = 0;
        return 1;
    case 2:
        m_state04 = 5;
        return 1;
    case 3:
        m_state04 = 3;
        m_time18 = 0.0f;
        return 1;
    default:
        m_unknown00 = 0;
        m_state04 = 0;
        m_resource08 = nullptr;
        m_priority10 = 0;
        m_is_dropped14 = 0;
        m_time18 = 0.0f;
        return 1;
    }
}

void CharaResourceEntry::sub_140416d50() {
    if (m_resource08 != nullptr) {
        dat_141588770->sub_1403c3c50(m_resource08->m_unkc8, 1);
    }
}

bool CharaResourceEntry::IsHigher(const CharaResourceEntry* a, const CharaResourceEntry* b) {
    return a->m_priority10 > b->m_priority10;
}

bool CharaResourceEntry::IsLower(const CharaResourceEntry* a, const CharaResourceEntry* b) {
    return a->m_priority10 < b->m_priority10;
}

void CharaResourceEntry::sub_140416da0() {
    if (m_unknown00 != 1) return;
    if (m_resource08 == nullptr) return;
    m_resource08->Unload();
    if (m_resource08 != nullptr) {
        delete m_resource08;
        m_resource08 = nullptr;
    }
    if (dat_141588770 != nullptr) {
        dat_141588770->sub_1403c3c50(m_unknown1c, 0);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
