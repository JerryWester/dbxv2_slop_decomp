#pragma once
#include "Game/Lobby/CSingleton.h"
#include "Game/Lobby/ILobbyCharaManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// A character of the lobby that stands for a member of a party. RTTI:
// XG::Game::Lobby::ClosedPc. Not reviewed: only what the manager calls is
// declared. GUESS: the names of the methods.
class ClosedPc : public ILobbyNpc {
public:
    virtual ~ClosedPc();

    void Release();                      // 0x1404a68b0
    const unsigned __int64* GetOwner();  // 0x1404a68c0 the number it is found by
};

// The characters of the members of a party. RTTI:
// XG::Game::Lobby::CLobbyClosedPcManager, vtables 0x1410a0938 and 0x1410a09d0
// (+0x550). GUESS: the names of the methods.
class CLobbyClosedPcManager : public ILobbyCharaManager, public CSingleton<CLobbyClosedPcManager> {
public:
    CLobbyClosedPcManager();                                              // 0x1404a6c70
    virtual ~CLobbyClosedPcManager() { CLobbyClosedPcManager::vf03(); }  // deleting 0x1404a6cf0
    virtual void vf03() override {                                        // 0x1404a6e60 (folded)
        Clear();
        ILobbyCharaManager::vf03();
    }
    virtual void Remove(unsigned int id) override;                        // 0x1404a6f20
    virtual void Clear() override;                                        // 0x1404a6f80 (folded)

    // The number of the character of an owner, -1 if there is none.
    int FindIdByOwner(const unsigned __int64& owner);  // 0x1404a6e80
    // 0x1404a6d70 creates a character; not reviewed.
};
static_assert(sizeof(CLobbyClosedPcManager) == 0x558, "CLobbyClosedPcManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
