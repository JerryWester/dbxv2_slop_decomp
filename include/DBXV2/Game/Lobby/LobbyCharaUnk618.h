#pragma once
#include <functional>

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

// GUESS: every name. The object at +0x618 of ILobbyChara: the effect and the
// sounds of a character that can only walk (flag LOBBY_CHARA_WALK_ONLY). It has
// no vtable, and no RTTI names it.
struct LobbyCharaUnk618 {
    enum { KIND_COUNT = 5 };

    explicit LobbyCharaUnk618(ILobbyChara* chara);  // 0x1404999f0
    ~LobbyCharaUnk618();         // 0x140499a20
    void sub_140499a50();        // 0x140499a50 stops the effect
    void sub_140499a80();        // 0x140499a80 finds the kind of the character
    void sub_140499ab0();        // 0x140499ab0 changes the effect when another one fits
    void sub_140499c40(float dt);  // 0x140499c40 plays the steps
    void sub_140499cf0(float dt);  // 0x140499cf0 looks for a wall in the way of a runner

    // Plays an effect with the first owner of the character, or ends it.
    void PlayMotion(int effect, int arg);  // 0x1404966b0, folded with CharaRide::PlayMotion

    inline int GetEffect(int state) const;
    inline void PlayStart(int effect);

    ILobbyChara* m_chara;               // +0x00
    int m_kind08;                       // +0x08
    int m_effect0c;                     // +0x0c the one that plays, -1: none
    float m_wall_wait10;                // +0x10 seconds until sub_140499cf0 looks again
    float m_step_wait14;                // +0x14 seconds until the next step
    std::function<void(float)> m_update18;  // +0x18 GUESS: never set in this file
};
static_assert(sizeof(LobbyCharaUnk618) == 0x58, "LobbyCharaUnk618 size, by its members");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
