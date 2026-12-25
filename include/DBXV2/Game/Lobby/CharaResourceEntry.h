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
    void sub_140416c00();              // 0x140416c00, not reviewed
    void sub_140416d50();              // 0x140416d50, not reviewed
    void sub_140416da0();              // 0x140416da0, not reviewed

    // Orders for std::sort by priority. GUESS: names.
    static bool IsHigher(const CharaResourceEntry* a, const CharaResourceEntry* b);   // 0x140416d80
    static bool IsLower(const CharaResourceEntry* a, const CharaResourceEntry* b);  // 0x140416d90

    int m_unknown00;
    int m_state04;                       // +0x04 1: waits, 2: loads, 3: loads but was released, 4: loaded, 5: is freed
    LobbyCharaResourceBase* m_resource08;  // +0x08
    int m_priority10;                     // +0x10 GUESS: name, rises while loaded, -10000: may go
    int m_is_dropped14;                  // +0x14 GUESS: name, has to make room
    float m_time18;                      // +0x18 GUESS: name, since it is no longer wanted
    int m_unknown1c;
    unsigned short m_unknown20;          // the level of detail: 0, 1 or 2
    short m_costume22;
};
static_assert(sizeof(CharaResourceEntry) == 0x28, "observed copy extent");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
