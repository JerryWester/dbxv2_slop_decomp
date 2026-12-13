#pragma once
#include "Game/Battle/CharacterFileTable.h"

namespace XG { namespace Game { namespace Battle {

// RTTI .?AVEventFriendShipResource, vtable dat_140f82dc8 (1 slot). Holds the
// character files of the friendship event; created by the battle system
// (0x140155b93). 0x28 bytes. GUESS: what the files are.
class EventFriendShipResource {
public:
    EventFriendShipResource();  // 0x14018b6d0
    virtual ~EventFriendShipResource() {
        ReleaseCharacterFiles(&m_files08);
    }

private:
    CharacterFileTable m_files08;
};

}}}  // namespace XG::Game::Battle
