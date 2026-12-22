#pragma once
#include <functional>
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Sound {
class Handle;
}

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
    float m_verticalAccel28;  // +0x28
    float m_unk2c;            // +0x2c the ground effect needs this speed
    float m_unk30;            // +0x30 range of the ground effect
    float m_unk34;            // +0x34 height above the ground up to which it plays
    float m_unk38;            // +0x38
    float m_unk3c;            // +0x3c
    float m_unk40;            // +0x40 seconds before it can play again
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

const size_t LOBBY_RIDE_SOUND_COUNT = 28;
const int LOBBY_RIDE_SOUND_KINDS = 6;

// GUESS: names. Steps of CharaRide::SetStep, which select the update function.
enum LobbyRideStep {
    RIDE_STEP_STOP = 0,
    RIDE_STEP_RUN = 1,
    RIDE_STEP_BOOST = 2,
    RIDE_STEP_SLOW = 3,
    RIDE_STEP_REBOOST = 4,
    RIDE_STEP_BRAKE = 5,
    RIDE_STEP_NONE = 6
};

// GUESS: names. Kinds of CharaRide::PlayEffect.
enum LobbyRideSoundKind {
    RIDE_SOUND_ENGINE = 0,  // its AISAC control follows the speed
    RIDE_SOUND_GROUND = 3,
    RIDE_SOUND_BRAKE = 4,
    RIDE_SOUND_CRASH = 5
};

// GUESS: name. A sound that plays on the ride.
struct LobbyRideSound {
    int m_kind;               // +0x00 -1 = none
    Sound::Handle* m_handle;  // +0x08
    int m_muted;              // +0x10
};
static_assert(sizeof(LobbyRideSound) == 0x18, "LobbyRideSound size");

extern const int g_lobbyRideCues[LOBBY_RIDE_COUNT][LOBBY_RIDE_SOUND_KINDS];  // 0x14109f130
extern const LobbyRideParams g_lobbyRideParams[LOBBY_RIDE_COUNT];  // 0x14109ee40
extern const int g_lobbyRideMotions[LOBBY_RIDE_COUNT];             // 0x14109f028

// The vehicle of a lobby character (ILobbyChara +0x610). It has no vtable; the
// class name comes from the std::bind types in its RTTI. The method names are
// GUESSES.
class CharaRide {
public:
    explicit CharaRide(ILobbyChara* chara);  // 0x14049f980
    ~CharaRide();                            // 0x14049fcb0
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
    void EndPet(int arg);             // 0x1404a0780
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
    void UpdateMute(LobbyRideSound* sound);  // 0x140496650
    void sub_14049fd60(int step);          // 0x14049fd60 sets the step
    void sub_1404a0080(int arg);           // 0x1404a0080 ends the ride
    void UpdateGroundEffect(float dt);     // 0x1404a0ad0
    void UpdateBoost(float dt);            // 0x1404a0f90
    void UpdateReboost(float dt);          // 0x1404a1010
    void UpdateBrake(float dt);            // 0x1404a1100
    void UpdateVertical(float dt);         // 0x1404a11d0
    void UpdateSlow(float dt);             // 0x1404a1370
    void UpdateRun(float dt);              // 0x1404a1400
    void UpdateStop(float dt);             // 0x1404a1480
    void UpdateNone(float dt);             // 0x14001f580 (folded, empty)

    const LobbyRideParams& GetParams() const {
        int row = 0;
        if (static_cast<unsigned int>(m_ride_id) <= LOBBY_RIDE_LAST) {
            row = m_ride_id;
        }
        return g_lobbyRideParams[static_cast<unsigned int>(row)];
    }
    int IsFast();
    // GUESS: name; inline helper, needed for the call boundary in PlayEffect.
    int FindFreeSound() const {
        for (int i = 0; i < LOBBY_RIDE_SOUND_COUNT; i++) {
            if (m_sounds60[i].m_handle == nullptr) {
                return i;
            }
        }
        return -1;
    }
    void StopSounds(int kind);

    ILobbyChara* m_chara;                  // +0x000
    int m_ride_id;                         // +0x008
    int m_active_id;                       // +0x00c -1 = none
    float m_speed10;                       // +0x010
    float m_vertical14;                    // +0x014 speed up or down
    int m_unk18;                           // +0x018
    Eva::EmVector m_unk20;                 // +0x020
    int m_step;                            // +0x030
    int m_fast;                            // +0x034
    int m_unk38;                           // +0x038 the ground effect hit something behind
    float m_groundEffectWait3c;            // +0x03c seconds
    int m_unk40;                           // +0x040
    int m_unk44;                           // +0x044
    Eva::EmVector m_unk50;                 // +0x050 the place the ground effect hit
    LobbyRideSound m_sounds60[LOBBY_RIDE_SOUND_COUNT];  // +0x060
    std::function<void(float)> m_update;   // +0x300
    float m_change_wait;                   // +0x340
    CharaPet* m_pet;                       // +0x348
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
