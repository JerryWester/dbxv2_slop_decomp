#pragma once
#include <vector>

namespace XG {
namespace Game {
namespace Battle {
class CharacterFileHandle;
}

// Keeps files loaded for the lobby; UserApp makes it and removes it.
// RTTI: XG::Game::LobbyPreload, vtable 0x1410a3388. GUESS: the names of the members.
class LobbyPreload {
public:
    LobbyPreload() {}
    virtual ~LobbyPreload() { ReleaseFiles(); }  // 0x1404bdae0 (deleting)

    static void Create();                // 0x1404bdb30 a new one, also if there is one
    static void Destroy();               // 0x1404bdba0
    static LobbyPreload* GetInstance();  // 0x1404bdbd0
    void ReleaseFiles();                 // 0x1404bdbe0
    void FuncBDCB0();                    // 0x1404bdcb0, not read

private:
    std::vector<Battle::CharacterFileHandle*> m_files;  // +0x08

    static LobbyPreload* s_instance;  // 0x14158ba00
};
static_assert(sizeof(LobbyPreload) == 0x20, "LobbyPreload size");

}  // namespace Game
}  // namespace XG
