#pragma once
#include "Game/Quest/Cast/EventCastCom.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// RTTI EventCastPlayer (vtable dat_14110e600, 154 slots): the fighter of a
// player. Most of its slots work with the online session or the save data;
// they are declared by address only and were not read.
class EventCastPlayer : public EventCastCom {
public:
    EventCastPlayer();                // 0x1407da9b0
    ~EventCastPlayer() override {}    // deleting 0x1407da9e0

    void vf02(void* party) override;                                 // 0x1407daac0, not read
    void vf10(float delta) override;                                 // 0x1407daed0, not read
    int vf14(int player) override;                                   // 0x1407db260, not read
    void vf15(int unused, int code, int master, int state) override;  // 0x1407db300, not read
    // Changes the side only for a member on the player's side or with the
    // flag 0x80000; for others the place of the battle decides.
    void SetTeamSide(int side) override;                             // [35] 0x1407db200
    int vf73(int player) override;                                   // 0x1407dae30, not read
    __int64 vf86() override;                                         // 0x1407daaa0, not read
    int IsPlayerSide() override;                                     // [91] 0x1407dae50, not read
    int IsLocal() override;                                          // [93] 0x1407daec0
    void vf115(const CastData* data, EventMobSpec* spec) override;   // 0x1407daab0, not read
    void vf116(CastSetup* setup) override;                           // 0x1407daff0, not read
    void vf151(EventMobBattleParam* param) override;                 // 0x1407daa30, not read

private:
    int m_local5d0;  // the player of this machine
};

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
