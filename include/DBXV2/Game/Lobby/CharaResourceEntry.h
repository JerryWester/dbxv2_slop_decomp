#pragma once

namespace XG {
namespace Game {
namespace Lobby {

class LobbyCharaResourceBase;

// GUESS: name. Resources of one character, by character id. Used by
// Lobby::CResource and MatchingLobby::CResource (folded bodies).
struct CharaResourceEntry {
    CharaResourceEntry();              // 0x140416ba0
    int Release();                     // 0x140416cc0 frees the resource, or notes that for later; always 1
    void CreateResource(int kind);     // 0x140416c20 GUESS: name, creates m_resource08 for kind 1
    void sub_140416c00();              // 0x140416c00 forgets the resource, as the constructor
    void sub_140416d50();              // 0x140416d50 takes the character of the resource into use in the data pool
    void sub_140416da0();              // 0x140416da0 frees the resource

    // Orders for std::sort by priority. GUESS: names.
    static bool IsHigher(const CharaResourceEntry* a, const CharaResourceEntry* b);   // 0x140416d80
    static bool IsLower(const CharaResourceEntry* a, const CharaResourceEntry* b);  // 0x140416d90

    int m_unknown00;                     // the kind of CreateResource; only 1 has a resource
    int m_state04;                       // +0x04 1: waits, 2: loads, 3: loads but was released, 4: loaded, 5: is freed
    LobbyCharaResourceBase* m_resource08;  // +0x08
    int m_priority10;                     // +0x10 GUESS: name, rises while loaded, -10000: may go
    int m_is_dropped14;                  // +0x14 GUESS: name, has to make room
    float m_time18;                      // +0x18 GUESS: name, since it is no longer wanted
    int m_unknown1c;                     // the id that the data pool knows
    unsigned short m_unknown20;          // the level of detail: 0, 1 or 2
    short m_costume22;
};
static_assert(sizeof(CharaResourceEntry) == 0x28, "observed copy extent");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
