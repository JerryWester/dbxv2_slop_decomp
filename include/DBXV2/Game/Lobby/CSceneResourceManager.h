#pragma once
#include "Game/Common/SceneResourceManager.h"
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace Lobby {

// The lighting, environment and noise textures of the lobby.
// RTTI: XG::Game::Lobby::CSceneResourceManager, vtable 0x14108ca10. GUESS: the names of the methods and
// members.
class CSceneResourceManager : public CSingleton<CSceneResourceManager> {
public:
    enum { ENV_NUM = 16 };

    CSceneResourceManager();                    // 0x1404132d0
    virtual ~CSceneResourceManager() override;  // deleting 0x140413360

    int SetUp(Common::Scene* scene);  // 0x1404133d0 once all files are there
    // Shows the environment number 1 to 16 of the maps that have their own.
    int SetEnvironment(Common::Scene* scene, int number);           // 0x140413420
    void Update();                                                  // 0x140413490
    int IsLoadCompleted();                                          // 0x1404134a0
    void Load();                                                    // 0x1404134b0
    void Clear();                                                   // 0x140413680

private:
    Common::SceneResourceManager m_resources8;
    unsigned int m_env_slots410[ENV_NUM];
};
static_assert(sizeof(CSceneResourceManager) == 0x450, "end of the slots");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
