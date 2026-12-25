#pragma once

namespace XG {
namespace Game {
namespace Lobby {

class LobbyCharaResourceBase;

// GUESS: name. Resources of one character, by character id. Used by
// Lobby::CResource and MatchingLobby::CResource (folded bodies).
struct CharaResourceEntry {
    CharaResourceEntry();              // 0x140416ba0
    void Release();                    // 0x140416cc0
    void CreateResource(int arg);      // 0x140416c20 GUESS: name, creates m_resource08
    void sub_140416d50();              // 0x140416d50, not reviewed

    int m_unknown00;
    int m_state04;                       // +0x04 1: wanted, 2 and 4: loading, 3 and 5: loaded
    LobbyCharaResourceBase* m_resource08;  // +0x08
    unsigned __int64 m_unknown10;
    int m_unknown18;
    int m_unknown1c;
    short m_unknown20;
    short m_unknown22;
};
static_assert(sizeof(CharaResourceEntry) == 0x28, "observed copy extent");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
