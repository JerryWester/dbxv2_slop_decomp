#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Menu { class ButtonGuide; }

namespace Lobby {

// Shows the line with the usable buttons while the player walks through the lobby.
// RTTI: CSingleton at +0, Procedure::Single at +8; vtables 0x141084718 and 0x141084738.
// GUESS: the names of the methods, members and enumerators.
class LobbyButtonGuide : public CSingleton<LobbyButtonGuide>,
                         public Common::Procedure::Single<LobbyButtonGuide> {
public:
    enum Kind { kKindLobby = 0, kKindCount };

    LobbyButtonGuide();                                // 0x1403c3de0
    inline ~LobbyButtonGuide() override;               // expanded in ??_G 0x1403c3fd0
    virtual void vf01(float elapsed);                  // 0x1403c43c0
    virtual void vf02(Eva::EmDrawContext* context);    // 0x1403c4070

    void Show(int kind);  // 0x1403c4360
    void Hide();          // 0x1403c4090, takes some frames

private:
    void StateIdle() {}   // folded with the other empty functions (0x14001f580)
    void StateHide();     // 0x1403c4100
    void StateLoad();     // 0x1403c4290
    // 0x1403c4180 is the state behind kKindLobby. It asks the account service and stays unread.

    static const int s_guides[kKindCount];      // 0x14108461c, numbers of ButtonGuide::SetGuide
    static const State s_states[kKindCount];    // 0x1415882e0, filled at the start of the program

    int m_kind50;                  // Kind
    Menu::ButtonGuide* m_guide58;
    float m_hide_time60;
    int m_is_idle64;
};
static_assert(sizeof(LobbyButtonGuide) == 0x68, "last member at 0x64");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
