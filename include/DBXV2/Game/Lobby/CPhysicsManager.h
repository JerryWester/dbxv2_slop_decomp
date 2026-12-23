#pragma once
#include "Game/Lobby/CDataManager.h"
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

class CPhysics;

// XG::Game::Lobby::CPhysicsManager, vtable 0x1410a20a8, which numbers the
// bodies of the lobby objects. Method names are GUESSES.
class CPhysicsManager : public CSingleton<CPhysicsManager> {
public:
    CPhysicsManager();                                // 0x1404afeb0
    ~CPhysicsManager() override { Release(); }        // deleting 0x1404affa0
    void Release() { m_bodies.Release(); }
    void Initialize(unsigned int capacity);           // 0x1404b0060
    void sub_140499720(unsigned int id);              // 0x140499720 (folded) removes a body

private:
    Utility::CDataManager<CPhysics> m_bodies;  // +0x08
};
static_assert(sizeof(CPhysicsManager) == 0x28, "CPhysicsManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
