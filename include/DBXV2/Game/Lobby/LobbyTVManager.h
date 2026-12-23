#pragma once
#include "Eva/EmMath.h"
#include "Game/Lobby/CProc.h"
#include "Game/Lobby/CSingleton.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Menu {
class TvHud;
}

namespace Lobby {

// GUESS: name. A box in the map.
struct LobbyTVBox {
    Eva::EmVector m_min;
    Eva::EmVector m_max;
};

// The television of the lobby and the guide with its buttons, which appears for a player in front of it.
// RTTI: XG::Game::Lobby::LobbyTVManager, vtables 0x1410977a0 and 0x1410977b0. GUESS: the names of the
// methods and members. The steps 0x140447160 and 0x140446dd0 are not reviewed.
class LobbyTVManager : public CSingleton<LobbyTVManager>, public CProc<LobbyTVManager>, public Job::Helper {
public:
    LobbyTVManager();           // 0x140446900
    virtual ~LobbyTVManager();  // expanded in the deleting destructor 0x140446bb0

    void Draw(Eva::EmDrawContext* context);  // 0x140446c40
    void Release();                          // 0x140446c60
    int sub_140446d50() const;               // 0x140446d50 the guide shows mode 1
    void sub_140446d70(int value);           // 0x140446d70 a setting of the television

private:
    void UpdateJob(Job::HandlePrefix* job);  // 0x140446d90
    void ProcPrepare();                      // 0x140446f70
    void sub_140447160();                    // 0x140447160, not reviewed

    Menu::TvHud* m_hud60;
    int m_unk68;
    int m_unk6c;
    int m_unk70;
    Job::HandlePrefix* m_jobs78[1];  // UpdateJob
    Eva::EmVector m_place80;  // the place "POINT_ZOOM" of the map
    float m_angle90;
    Eva::EmVector m_positionA0;  // the same place without its w
    LobbyTVBox m_boxB0;          // in front of the television
    LobbyTVBox m_outerBoxD0;     // a little larger
};
static_assert(sizeof(LobbyTVManager) == 0xf0, "LobbyTVManager size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
