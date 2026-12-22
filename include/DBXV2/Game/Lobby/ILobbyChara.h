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
    unsigned char m_pad00[0xb0];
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

    unsigned char m_pad00[0xc0];
    float m_height;       // +0xc0
    unsigned char m_padc4[0x20];
    int m_has_water;      // +0xe4
    float m_water_height; // +0xe8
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
    int IsAirborne() const { return (m_flags3b4 & LOBBY_CHARA_AIRBORNE) != 0; }

    unsigned char m_pad008[0x394];     // +0x008
    int m_unk39c;                      // +0x39c
    unsigned char m_pad3a0[0x14];      // +0x3a0
    unsigned int m_flags3b4;           // +0x3b4 0xc = airborne
    unsigned char m_pad3b8[0x10];      // +0x3b8
    unsigned int m_flags3c8;           // +0x3c8 LobbyCharaFlags
    float m_unk3cc;                    // +0x3cc
    unsigned char m_pad3d0[0x4];       // +0x3d0
    int m_unk3d4;                      // +0x3d4
    unsigned char m_pad3d8[0x8];       // +0x3d8
    Eva::EmRandom m_random3e0;         // +0x3e0
    unsigned char m_pad3f0[0x24];      // +0x3f0
    float m_scale414;                  // +0x414
    unsigned char m_pad418[0x190];     // +0x418
    Common::IChara* m_unk5a8;          // +0x5a8, copied into every state
    LobbyGround* m_ground5b0;          // +0x5b0
    unsigned char m_pad5b8[0x8];       // +0x5b8
    LobbyCharaSound* m_unk5c0;         // +0x5c0
    unsigned char m_pad5c8[0x18];      // +0x5c8
    unsigned char m_vfxOwner5e0[0x18]; // +0x5e0 the owner given to the Vfx manager
    void* m_unk5f8;                    // +0x5f8
    LobbyCharaUnk600* m_unk600;        // +0x600
    LobbyFollow* m_follow608;          // +0x608
    CharaRide* m_ride610;              // +0x610
    unsigned char m_pad618[0x10];      // +0x618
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
    unsigned char m_pad800[0x10];      // +0x800
    Eva::EmVector m_velocity810;       // +0x810
    Eva::EmVector m_accel820;          // +0x820
    unsigned char m_pad830[0xe8];      // +0x830
    float m_angle918;                  // +0x918 radians
    float m_angle91c;                  // +0x91c radians
    unsigned char m_pad920[0x10];      // +0x920
    Eva::EmVector m_forward930;        // +0x930
    float m_unk940;                    // +0x940
    unsigned char m_pad944[0x29c];     // +0x944..+0xbdf (total base size 0xbe0)
};
static_assert(sizeof(ILobbyChara) == 0xbe0, "ILobbyChara size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
