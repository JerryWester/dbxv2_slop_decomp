#pragma once
#include <functional>
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

class CharaPet;
class ILobbyChara;

// GUESS: names. One row of the ride table 0x14109ee40.
struct LobbyRideParams {
    float m_speed;            // +0x00
    float m_accel04;          // +0x04 while riding
    float m_unk08;            // +0x08
    float m_fast_speed;       // +0x0c IsFast compares the velocity with it
    float m_unk10;            // +0x10
    float m_accel14;          // +0x14 while starting to boost
    float m_unk18;            // +0x18
    float m_turn1c;           // +0x1c
    float m_accel20;          // +0x20 in state 0xe
    float m_accel24;          // +0x24 in state 0xf
    unsigned char m_pad28[0x1c];
    float m_speed_rate;       // +0x44
    float m_height;           // +0x48
    float m_unk4c;            // +0x4c
    float m_unk50;            // +0x50
    float m_unk54;            // +0x54
    float m_unk58;            // +0x58
    float m_unk5c;            // +0x5c
};
static_assert(sizeof(LobbyRideParams) == 0x60, "LobbyRideParams size");

const unsigned int LOBBY_RIDE_COUNT = 5;
const unsigned int LOBBY_RIDE_LAST = LOBBY_RIDE_COUNT - 1;
const int LOBBY_RIDE_PET_BASE = 0x14;  // ids from here on are CharaPet indices

extern const LobbyRideParams g_lobbyRideParams[LOBBY_RIDE_COUNT];  // 0x14109ee40
extern const int g_lobbyRideMotions[LOBBY_RIDE_COUNT];             // 0x14109f028

// The vehicle of a lobby character (ILobbyChara +0x610). It has no vtable; the
// class name comes from the std::bind types in its RTTI. The method names are
// GUESSES.
class CharaRide {
public:
    float GetVerticalSpeed();         // 0x1402cc1c0 (folded)
    int GetUnk38();                   // 0x140047790 (folded)
    void ClearUnk38();                // 0x1400474b0 (folded)
    int GetRideId();                  // 0x140043140 (folded)
    float GetUnk18();                 // 0x1404a01c0
    float GetUnk10();                 // 0x1404a01e0
    CharaPet* GetPet();               // 0x1404a0200
    Eva::EmVector GetUnk50();         // 0x1404a0210
    float GetParam58();               // 0x1404a0220
    float GetParam5c();               // 0x1404a0240
    float GetParam4c();               // 0x1404a0260
    float GetParam50();               // 0x1404a0280
    float GetParam54();               // 0x1404a02a0
    float GetHeight();                // 0x1404a02c0
    float GetCharaSpeed();            // 0x1404a02e0
    float GetParam20();               // 0x1404a0320
    float GetSpeedRate();             // 0x1404a0340
    float GetAccel();                 // 0x1404a0360
    float GetTurnRate();              // 0x1404a0470
    int GetMoveKind();                // 0x1404a04e0
    float GetFastSpeed();             // 0x1404a0520
    float GetParam08();               // 0x1404a0540
    float GetSpeed();                 // 0x1404a0560
    int IsBoostStarting();            // 0x1404a0580
    int IsBoostEnding();              // 0x1404a05e0
    int IsCrashed();                  // 0x1404a0620
    int CanChange();                  // 0x1404a06b0
    int IsStarting();                 // 0x1404a06c0
    int IsRiding();                   // 0x1404a06d0
    int IsEnding();                   // 0x1404a06e0
    int IsPetReady();                 // 0x1404a06f0
    int IsMovingFast();               // 0x1404a0700
    void EndPet();                    // 0x1404a0780
    int ToRideId(int petIndex);       // 0x1404a07a0
    void StopEffects();               // 0x1404a07c0
    void PlayCrashEffect();           // 0x1404a07f0
    void SetRideId(int id);           // 0x1404a0800
    void StartPet();                  // 0x1404a0850
    void Start();                     // 0x1404a08f0
    void Update(float dt);            // 0x1404a0970

    void PlayMotion(int motion, int arg);  // 0x1404966b0
    void PlayEffect(int kind);             // 0x1404a0e60
    void UpdateTransform();                // 0x1404a1490
    void sub_14049fd60(int arg);           // 0x14049fd60
    void sub_1404a0080(int arg);           // 0x1404a0080
    void UpdateNone(float dt);             // 0x14001f580 (folded, empty)

    int GetParamsRow() const {
        int row = 0;
        if (static_cast<unsigned int>(m_ride_id) <= LOBBY_RIDE_LAST) {
            row = m_ride_id;
        }
        return row;
    }
    const LobbyRideParams& GetParams() const {
        return g_lobbyRideParams[static_cast<unsigned int>(GetParamsRow())];
    }
    int IsFast();

    ILobbyChara* m_chara;                  // +0x000
    int m_ride_id;                         // +0x008
    int m_active_id;                       // +0x00c -1 = none
    unsigned char m_pad010[0x20];          // +0x010
    int m_step;                            // +0x030
    int m_fast;                            // +0x034
    unsigned char m_pad038[0x18];          // +0x038
    Eva::EmVector m_unk50;                 // +0x050
    unsigned char m_pad060[0x2a0];         // +0x060
    std::function<void(float)> m_update;   // +0x300
    float m_change_wait;                   // +0x340
    CharaPet* m_pet;                       // +0x348
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
