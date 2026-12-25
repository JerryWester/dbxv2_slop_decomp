#pragma once
#include "Eva/EmMath.h"

// Small helpers of the lobby's characters. They have no class in the RTTI; the
// names are GUESSES. CharaStateUtil.h declares the ones the states use.
namespace XG {
namespace Game {
namespace Lobby {

// Side of a direction as seen from another one, on the level; the numbers of
// Battle::MobSide, whose BattleUtil::GetSide has the same body.
enum LobbySide {
    LOBBY_SIDE_FRONT = 0,
    LOBBY_SIDE_BACK = 1,
    LOBBY_SIDE_RIGHT = 2,
    LOBBY_SIDE_LEFT = 3
};

// What the characters of a race have in common.
enum LobbyBuild {
    LOBBY_BUILD_MALE = 0,    // HUM, SYM
    LOBBY_BUILD_FEMALE = 1,  // HUF, SYF, MAF
    LOBBY_BUILD_NMC = 2,     // also for everybody else
    LOBBY_BUILD_FRI = 3,
    LOBBY_BUILD_MAM = 4
};

int sub_1404a4bc0(const Eva::EmVector* dir, const Eva::EmVector* front);                   // 0x1404a4bc0 a LobbySide
void sub_1404a5130(const Eva::EmVector* rotation, float* pitch, float* yaw);               // 0x1404a5130
void DirToTurnedAngles(const Eva::EmVector* dir, float* pitch, float* yaw);                // 0x1404a51a0 half a turn on
void DirToAngles(const Eva::EmVector* dir, const float* offset, float* pitch, float* yaw);  // 0x1404a5270
int GetBuildOfChara(int id);                                                                // 0x1404a53c0 a LobbyBuild
void InitCharaIds();                                                                        // 0x1404a5800 fills both lists of ids
int sub_1404a58e0(int id);                                                                  // 0x1404a58e0 not in the first list
// Whether offset lies within an angle, in degrees, of forward.
int sub_1404a5920(const Eva::EmVector* forward, const Eva::EmVector* offset, float range);  // 0x1404a5920

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
