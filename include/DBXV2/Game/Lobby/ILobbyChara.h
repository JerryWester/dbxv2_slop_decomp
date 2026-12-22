#pragma once
#include <string>
#include <vector>
#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"

namespace XG {
namespace Game {
namespace Common {
class IChara;
}

namespace Lobby {

class CharaRide;
class Command;
class ICharaState;

// GUESS: object returned by ILobbyChara::GetData(); only the name string is known.
struct ILobbyCharaData {
    int m_id;              // +0x00
    unsigned char m_pad04[0xac];
    std::string m_name;  // +0xb0
};

// The values the action mover reads when a character has no acceleration.
struct LobbyMoveParams {
    unsigned char m_pad00[0x20];
    float m_gravity;      // +0x20
    float m_jumpSpeed;    // +0x24 upward
    float m_jumpGravity;  // +0x28
};

// GUESS: name. The action (animation) a lobby character plays, ILobbyChara +0x630.
struct LobbyCharaAction {
    void sub_1404914e0();             // 0x1404914e0
    int sub_140491590();              // 0x140491590
    int IsFinished();                 // 0x140491600 GUESS: name
    int sub_140491630(int id);        // 0x140491630
    void sub_1404916b0(int arg);      // 0x1404916b0

    unsigned char m_pad00[0x10];
    const LobbyMoveParams* m_params;  // +0x10
    unsigned char m_pad18[0x38];
    int m_id;                         // +0x50
};

// GUESS: name. The sounds of a character, ILobbyChara +0x5c0. The second
// argument is a cue number.
class LobbyCharaSound {
public:
    int sub_1404a1810(int arg1, int cue);                     // 0x1404a1810 whether it plays
    void sub_1404a1870(int arg1, int cue, int arg3);          // 0x1404a1870 plays
    void sub_1404a1d70(int arg1, int cue, int releaseMs);     // 0x1404a1d70 stops
};

// GUESS: name. Heights under the character, ILobbyChara +0x5b0.
struct LobbyGround {
    float GetFloorHeight() const {
        float height = m_height;
        if (m_has_water != 0) {
            if (height >= m_water_height) {
                return height;
            }
            return m_water_height;
        }
        return height;
    }

    Eva::EmVector sub_1404b3940() const;  // 0x1404b3940

    unsigned char m_pad00[0xc0];
    float m_height;       // +0xc0
    long long m_kind;     // +0xc8 bits, 0x10: no landing
    unsigned char m_padd0[0x10];
    int m_unke0;          // +0xe0
    int m_has_water;      // +0xe4
    float m_water_height; // +0xe8
};

// GUESS: name. The water a character is in, ILobbyChara +0x974.
struct LobbyWater {
    int sub_1404a6170(int arg);  // 0x1404a6170
    float sub_1404a6160();       // 0x1404a6160 the height of the surface

    unsigned char m_data[0x10];  // GUESS: size
};

// GUESS: name. What a character follows, ILobbyChara +0x608.
struct LobbyFollow {
    Eva::EmVector sub_1401a69a0();  // 0x1401a69a0 (folded) the direction to move in
};

// GUESS: name. What ILobbyChara +0x600 points to; only this chain is known.
struct LobbyCharaUnk600 {
    struct Item {
        unsigned char m_pad000[0x254];
        int m_unk254;  // +0x254 set to 1 on every frame of a ride boost
    };

    void* m_unk00;
    Item** m_unk08;  // +0x08
};

enum LobbyCharaFlags {
    LOBBY_CHARA_TELEPORT = 0x4,            // in m_flags3c8, set between the two teleport actions
    LOBBY_CHARA_NO_CAMERA_STICK = 0x10,    // in m_flags3c8
    LOBBY_CHARA_NO_INPUT = 0x40,           // in m_flags3c8
    LOBBY_CHARA_AIRBORNE = 0xc,            // in m_flags3b4
    LOBBY_CHARA_ON_RIDE = 0x8000,          // in m_flags3b4
    LOBBY_CHARA_SCRIPT = 0x4000,           // in m_flags3b4, GUESS: a script moves the character
    LOBBY_CHARA_OWN_VELOCITY = 0x80,       // in m_flags3b4, moves up or down while running
    LOBBY_CHARA_NO_AIR = 0x1000,           // in m_flags3c8, as are the rest
    LOBBY_CHARA_NO_JUMP = 0x4000,
    LOBBY_CHARA_NO_DASH = 0x8000,
    LOBBY_CHARA_WALK_ONLY = 0x20000,
    LOBBY_CHARA_NO_RIDE = 0x402000,
    LOBBY_CHARA_PET_CHANGE = 0x10000000    // GUESS: set while the pet of a ride appears or leaves
};

class ILobbyObjectLayoutFixer {
public:
    virtual ~ILobbyObjectLayoutFixer() {}
};

// Retail puts Job::Helper and ILobbyObject between these two classes.
class ILobbyChara : public ILobbyObjectLayoutFixer {
public:
    ILobbyChara();
    virtual ~ILobbyChara();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual int vf08();  // slot 8 (+0x40), polled by ILobbyCharaManager::RemoveFinished

    void vf19();
    // Out-of-line getters; their retail bodies are ICF-folded with other classes'
    // identical one-instruction accessors.
    int GetState() const;               // +0x14 (folded into 0x1400431e0)
    int GetUnk18() const;               // +0x18 (folded into 0x14017aae0)
    int* GetUnk1c();                    // &+0x1c (0x1404aaa60)
    ILobbyCharaData* GetData() const;   // +0x510 (0x140488010)

    // GUESS: names of the calls below.
    int CheckGroundContact();                                 // 0x140486ba0
    void PlayAction(int id, int arg1, int arg2);              // 0x140486c90
    Eva::EmVector GetPosition();                              // 0x1404883b0
    int IsTalking();                                          // 0x140488e00
    int IsNearGround(float height);                           // 0x140488fe0
    int HasFollowTarget();                                    // 0x1404890e0
    int CanRise();                                            // 0x1404892f0
    void SetDirection(const Eva::EmVector* forward, const Eva::EmVector* up);  // 0x14048c470

    long long GetGroundKind();                                // 0x140488230
    float GetGroundHeight();                                  // 0x1404882d0
    const Eva::EmVector& GetVelocity();                       // 0x140488300
    int sub_1404890f0();                                      // 0x1404890f0
    void sub_1404871e0(int arg);                              // 0x1404871e0
    void sub_140487330(int arg);                              // 0x140487330
    Eva::EmVector sub_140487df0();                            // 0x140487df0
    const std::vector<Eva::EmVector>& sub_140488030() const;  // 0x140488030 places, +0x8e0
    Eva::EmVector sub_140488430();                            // 0x140488430
    Eva::EmVector sub_140488440();                            // 0x140488440
    int sub_140488f70();                                      // 0x140488f70
    int sub_140488f80(float height);                          // 0x140488f80 whether it is at least this high above the ground
    int sub_140489080();                                      // 0x140489080
    int sub_140489100();                                      // 0x140489100
    int IsMuted();                                            // 0x1404892e0 (+0xbc8)
    int sub_1404893a0();                                      // 0x1404893a0
    int sub_140489560();                                      // 0x140489560
    void sub_1404899e0();                                     // 0x1404899e0 lands: clears LOBBY_CHARA_AIRBORNE
    void sub_140489ad0(int arg1, const Eva::EmVector* position, const Eva::EmVector* arg3, float elapsed);  // 0x140489ad0
    void sub_14048b260();                                     // 0x14048b260
    void sub_14048bf00(int arg);                              // 0x14048bf00
    void sub_14048bf70(const Eva::EmVector& direction, int arg);  // 0x14048bf70
    void sub_14048c4a0();                                     // 0x14048c4a0 takes off: sets LOBBY_CHARA_AIRBORNE
    void sub_14048f820(float value);                          // 0x14048f820
    const Eva::EmVector& sub_1404aaad0();                     // 0x1404aaad0 GUESS: the velocity set by a script
    void sub_1404aae80();                                     // 0x1404aae80
    const Eva::EmVector* vf52();                              // 0x140488040 slot 52
    Eva::EmVector GetForward() const;                         // 0x1404880a0
    Eva::EmVector GetUp() const;                              // 0x140488160
    int sub_140488220() const;                                // 0x140488220 (+0xb18)
    float GetHeightAboveGround();                             // 0x140488250
    void* sub_1404882f0() const;                              // 0x1404882f0 (+0x620)
    float sub_140488310();                                    // 0x140488310 GUESS: length of the body, kept in +0xbd8
    float GetWaterHeight();                                   // 0x140488450
    void vf46();                                              // 0x1404884c0 slot 46, takes the input away
    int vf29();                                               // 0x140488b80 slot 29
    int sub_140488bc0();                                      // 0x140488bc0
    int sub_140488c40() const;                                // 0x140488c40
    int sub_140488d80() const;                                // 0x140488d80 (+0xb14)
    int sub_140488d90();                                      // 0x140488d90
    int CanFly() const;                                       // 0x140488e20
    int sub_140488e30() const;                                // 0x140488e30
    int IsOnCurrentMap();                                     // 0x140488e50
    int sub_140488f00();                                      // 0x140488f00
    int IsLandAction(int action) const;                       // 0x140488f30
    int IsLanding() const;                                    // 0x140488f50
    int sub_140489040() const;                                // 0x140489040
    int IsJumpAction(int action) const;                       // 0x140489050
    int IsJumping() const;                                    // 0x140489060
    int IsWalkOnlyAction(int action) const;                   // 0x140489090
    int sub_1404890a0();                                      // 0x1404890a0
    int IsRideAction() const;                                 // 0x140489220
    int vf26();                                               // 0x140489240 slots 26 and 27
    int vf28();                                               // 0x140489280 slot 28
    int sub_140489330();                                      // 0x140489330
    int sub_140489370();                                      // 0x140489370
    int sub_1404893e0() const;                                // 0x1404893e0
    int sub_1404894a0() const;                                // 0x1404894a0
    int HasMoved() const;                                     // 0x1404894b0
    int IsInWater();                                          // 0x140489510
    int GetActionId();                                        // 0x1404a53b0
    void* sub_1404ac880();                                    // 0x1404ac880

    CharaRide* GetRide() const { return m_ride610; }
    const LobbyGround* GetGround() const { return m_ground5b0; }
    void SetVelocity(const Eva::EmVector& velocity) {
        m_velocity810 = velocity;
        m_velocity810.w = 1.0f;
    }
    void SetAccel(const Eva::EmVector& accel) {
        m_accel820 = accel;
        m_accel820.w = 1.0f;
    }
    int CanMoveCamera() const { return ~(m_flags3c8 >> 4) & 1; }
    bool IsFlag1() const { return (m_flags3c8 & 1) != 0; }  // GUESS: the position is not taken from the ground object
    int IsAirborne() const { return (m_flags3b4 & LOBBY_CHARA_AIRBORNE) != 0; }

    unsigned char m_pad008[0x394];     // +0x008
    int m_unk39c;                      // +0x39c
    int m_unk3a0;                      // +0x3a0 0..4
    unsigned char m_pad3a4[0xc];       // +0x3a4
    int m_unk3b0;                      // +0x3b0
    unsigned int m_flags3b4;           // +0x3b4 0xc = airborne
    unsigned char m_pad3b8[0xc];       // +0x3b8
    unsigned int m_flags3c4;           // +0x3c4
    unsigned int m_flags3c8;           // +0x3c8 LobbyCharaFlags
    float m_unk3cc;                    // +0x3cc
    unsigned char m_pad3d0[0x4];       // +0x3d0
    int m_unk3d4;                      // +0x3d4
    unsigned char m_pad3d8[0x8];       // +0x3d8
    Eva::EmRandom m_random3e0;         // +0x3e0
    unsigned char m_pad3f0[0x24];      // +0x3f0
    float m_scale414;                  // +0x414
    unsigned char m_pad418[0xf8];      // +0x418
    ILobbyCharaData* m_data510;        // +0x510
    unsigned char m_pad518[0x90];      // +0x518
    Common::IChara* m_unk5a8;          // +0x5a8, copied into every state
    LobbyGround* m_ground5b0;          // +0x5b0
    int m_unk5b8;                      // +0x5b8
    unsigned char m_pad5bc[0x4];       // +0x5bc
    LobbyCharaSound* m_unk5c0;         // +0x5c0
    unsigned char m_pad5c8[0x18];      // +0x5c8
    unsigned char m_vfxOwner5e0[0x18]; // +0x5e0 the owner given to the Vfx manager
    void* m_unk5f8;                    // +0x5f8
    LobbyCharaUnk600* m_unk600;        // +0x600
    LobbyFollow* m_follow608;          // +0x608
    CharaRide* m_ride610;              // +0x610
    unsigned char m_pad618[0x8];       // +0x618
    void* m_unk620;                    // +0x620
    Command* m_command628;             // +0x628
    LobbyCharaAction m_action630;      // +0x630
    unsigned char m_pad688[0x38];      // +0x688
    float m_unk6c0;                    // +0x6c0
    float m_riseHoldTime6c4;           // +0x6c4 seconds a jump is held before it becomes a rise, 0 = default
    unsigned char m_pad6c8[0x58];      // +0x6c8
    int m_state_id720;                 // +0x720 current LobbyCharaStateId
    int m_unk724;                      // +0x724 GUESS: the state before the current one
    unsigned char m_pad728[0xc8];      // +0x728
    Eva::EmVector m_position7f0;       // +0x7f0
    Eva::EmVector m_position800;       // +0x800 GUESS: the position before
    Eva::EmVector m_velocity810;       // +0x810
    Eva::EmVector m_accel820;          // +0x820
    unsigned char m_pad830[0x20];      // +0x830
    Eva::EmVector m_unk850;            // +0x850
    unsigned char m_pad860[0x34];      // +0x860
    float m_unk894;                    // +0x894 height of the reference point
    unsigned char m_pad898[0x48];      // +0x898
    std::vector<Eva::EmVector> m_unk8e0;  // +0x8e0
    unsigned char m_pad8f8[0x18];      // +0x8f8
    float m_yaw910;                    // +0x910 radians
    unsigned char m_pad914[0x4];       // +0x914
    float m_angle918;                  // +0x918 radians, the pitch
    float m_angle91c;                  // +0x91c radians
    float m_roll920;                   // +0x920 radians
    unsigned char m_pad924[0xc];       // +0x924
    Eva::EmVector m_forward930;        // +0x930
    float m_unk940;                    // +0x940
    unsigned char m_pad944[0xc];       // +0x944
    Eva::EmVector m_unk950;            // +0x950
    Eva::EmVector m_unk960;            // +0x960
    unsigned char m_pad970[0x4];       // +0x970
    LobbyWater m_water974;             // +0x974
    unsigned char m_pad984[0x40];      // +0x984
    int m_unk9c4;                      // +0x9c4
    unsigned char m_pad9c8[0x14c];     // +0x9c8
    int m_unkb14;                      // +0xb14
    int m_unkb18;                      // +0xb18
    unsigned char m_padb1c[0xac];      // +0xb1c
    int m_muted;                       // +0xbc8
    unsigned char m_padbcc[0xc];       // +0xbcc
    float m_unkbd8;                    // +0xbd8 negative until it is measured
};
static_assert(sizeof(ILobbyChara) == 0xbe0, "ILobbyChara size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
