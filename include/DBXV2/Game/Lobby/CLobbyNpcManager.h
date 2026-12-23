#pragma once
#include "Game/Lobby/CSingleton.h"
#include "Game/Lobby/ILobbyCharaManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// The characters that stand in the lobby. RTTI: XG::Game::Lobby::CLobbyNpcManager, vtables 0x1410a1458
// and 0x1410a14f0 (+0x550).
class CLobbyNpcManager : public ILobbyCharaManager, public CSingleton<CLobbyNpcManager> {
public:
    CLobbyNpcManager();                                            // 0x1404aa0a0
    virtual ~CLobbyNpcManager() { CLobbyNpcManager::vf03(); }      // deleting 0x1404aa120
    virtual void vf03() override {                                 // 0x1404a6e60 (folded)
        Clear();
        ILobbyCharaManager::vf03();
    }
    virtual void Remove(unsigned int id) override;                 // 0x1404aa330 (folded)
    virtual void Clear() override;                                 // 0x1404a6f80 (folded), not reviewed

    // GUESS: the name and the arguments. Makes a character at a place; its number, or -1 without room.
    int Create(const int& id, const int& mapId, const Eva::EmVector& position, int arg4, int arg5, int arg6);  // 0x1404aa1a0

};
static_assert(sizeof(CLobbyNpcManager) == 0x558, "CLobbyNpcManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
