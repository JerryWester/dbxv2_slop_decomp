#pragma once
#include <unordered_map>

#include "Game/Lobby/CDataManager.h"
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyObject;

// XG::Game::Lobby::CLobbyObjectManager, vtable 0x1410a19b0, which numbers the
// objects of the lobby. Method names are GUESSES.
class CLobbyObjectManager : public CSingleton<CLobbyObjectManager> {
public:
    CLobbyObjectManager();                      // 0x1404abdc0
    ~CLobbyObjectManager() override { Release(); }  // deleting 0x1404abfa0
    void SetIdByKey(int key, int id);           // 0x1404ac050
    void Release();                             // 0x1404ac190
    void Initialize(unsigned int capacity);     // 0x1404ac220
    void sub_140499720(unsigned int id);        // 0x140499720 (folded) removes an object
    ILobbyObject* Get(unsigned int id) const;   // 0x140498bf0 (folded)
    int sub_140497950(ILobbyObject* object);    // 0x140497950 (folded) adds an object

private:
    Utility::CDataManager<ILobbyObject> m_objects;  // +0x08
    std::unordered_map<int, int> m_ids28;           // +0x28 GUESS: the number of an object for a key
};
static_assert(sizeof(CLobbyObjectManager) == 0x68, "CLobbyObjectManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
