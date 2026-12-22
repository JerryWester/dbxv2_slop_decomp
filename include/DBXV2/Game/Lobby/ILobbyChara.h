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
    void sub_140491f90(void (LobbyCharaAction::*step)());  // 0x140491f90 GUESS: runs a step for each entry

    // The steps that ILobbyChara 0x14048f8c0 runs.
    void sub_140492000();             // 0x140492000
    void sub_1404920f0();             // 0x1404920f0
    void sub_140492340();             // 0x140492340
    void sub_140493770();             // 0x140493770
    void sub_1404938a0();             // 0x1404938a0
    void sub_140493da0();             // 0x140493da0

    unsigned char m_pad00[0x10];
    const LobbyMoveParams* m_params;  // +0x10
    unsigned char m_pad18[0x38];
    int m_id;                         // +0x50
    unsigned char m_pad54[0x10];
    int m_frame64;                    // +0x64 16.16
};

// GUESS: name. The sounds of a character, ILobbyChara +0x5c0. The second
// argument is a cue number.
class LobbyCharaSound {
public:
    int sub_1404a1810(int arg1, int cue);                     // 0x1404a1810 whether it plays
    void sub_1404a1870(int arg1, int cue, int arg3);          // 0x1404a1870 plays
    void sub_1404a1d70(int arg1, int cue, int releaseMs);     // 0x1404a1d70 stops
    void sub_1404a1cd0(int muted);                            // 0x1404a1cd0 GUESS: the argument
    void sub_1404a1df0();                                     // 0x1404a1df0
    void sub_1404a1e30();                                     // 0x1404a1e30
};

class LobbyGroundLayoutFixer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06(int* frameTime);     // 16.16 frames
    virtual void vf07();
};

// GUESS: name. Heights under the character, ILobbyChara +0x5b0.
struct LobbyGround : public LobbyGroundLayoutFixer {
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

    Eva::EmVector sub_1404b3940() const;   // 0x1404b3940
    void sub_1404b36f0();                  // 0x1404b36f0
    void sub_1404b4960();                  // 0x1404b4960
    void sub_1404b4a00(float value);       // 0x1404b4a00
    void sub_1404b4a50(Eva::EmVector position);  // 0x1404b4a50 GUESS: sets the position
    int sub_1400443b0();                   // 0x1400443b0 (folded)

    unsigned char m_pad08[0xb8];
    float m_height;       // +0xc0
    long long m_kind;     // +0xc8 bits, 0x10: no landing
    Eva::EmVector m_unkd0; // +0xd0 GUESS: the normal of the ground
    int m_unke0;          // +0xe0
    int m_has_water;      // +0xe4
    float m_water_height; // +0xe8
    unsigned char m_padec[0x2c];
    int m_unk118;         // +0x118
};

// GUESS: name. The water a character is in, ILobbyChara +0x974.
struct LobbyWater {
    int sub_1404a6170(int arg);  // 0x1404a6170
    float sub_1404a6160();       // 0x1404a6160 the height of the surface
    void sub_14037b250();        // 0x14037b250 (folded) resets it

    unsigned char m_data[0x10];  // GUESS: size
};

// GUESS: name. What a character follows, ILobbyChara +0x608.
struct LobbyFollow {
    Eva::EmVector sub_1401a69a0();  // 0x1401a69a0 (folded) the direction to move in
    float sub_140494860();          // 0x140494860 a factor for the speed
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

// GUESS: name. One step of the root motion of an action, given to 0x14048a490.
struct LobbyMoveStep {
    unsigned char m_pad00[0x8];
    int m_unk08;           // +0x08
    float m_move[3];       // +0x0c scaled by the speed of the state
    float m_unk18[3];      // +0x18
};

// GUESS: name. ILobbyChara +0x9d0, and a copy at +0xa10.
struct LobbyCharaUnk9d0 {
    int m_unk00;
    unsigned char m_pad04[0x4];
    float m_unk08;
    int m_unk0c;
    int m_unk10;
    int m_unk14;
    unsigned char m_pad18[0x8];
    Eva::EmVector m_unk20;
    Eva::EmVector m_unk30;
};
static_assert(sizeof(LobbyCharaUnk9d0) == 0x40, "LobbyCharaUnk9d0 size");

// GUESS: name. ILobbyChara +0xb30, the place of an effect.
struct LobbyCharaUnkb30 {
    Eva::EmVector m_rows[8];
};

// GUESS: name. ILobbyChara +0x988; its setter is folded with another class.
struct LobbyCharaUnk988 {
    void sub_14010b3a0(int arg1, int arg2, int arg3);  // 0x14010b3a0

    int m_data[3];  // GUESS: size
};

enum LobbyCharaFlags {
    LOBBY_CHARA_TELEPORT = 0x4,            // in m_flags3c8, set between the two teleport actions
    LOBBY_CHARA_NO_CAMERA_STICK = 0x10,    // in m_flags3c8
    LOBBY_CHARA_NO_INPUT = 0x40,           // in m_flags3c8
    LOBBY_CHARA_AIRBORNE = 0xc,            // in m_flags3b4
    LOBBY_CHARA_ON_RIDE = 0x8000,          // in m_flags3b4
    LOBBY_CHARA_SCRIPT = 0x4000,           // in m_flags3b4, GUESS: a script moves the character
    LOBBY_CHARA_OWN_VELOCITY = 0x80,       // in m_flags3b4, moves up or down while running
    LOBBY_CHARA_NO_RIDE_MAP = 0x2000,      // in m_flags3c8, one of the bits of NO_RIDE
    LOBBY_CHARA_NO_AIR = 0x1000,           // in m_flags3c8, as are the rest
    LOBBY_CHARA_NO_JUMP = 0x4000,
    LOBBY_CHARA_NO_DASH = 0x8000,
    LOBBY_CHARA_WALK_ONLY = 0x20000,
    LOBBY_CHARA_NO_RIDE = 0x402000,
    LOBBY_CHARA_PET_CHANGE = 0x10000000    // GUESS: set while the pet of a ride appears or leaves
};

// GUESS: name. ILobbyChara +0x5f8.
struct LobbyCharaUnk5f8 {
    void sub_140102800();  // 0x140102800 (folded)
};

// GUESS: name. What ILobbyChara 0x140487f90 returns.
struct LobbyCharaResource {
    void sub_140416cc0();  // 0x140416cc0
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
    // Slots without a comment on their use have placeholder signatures.
    virtual void vf09(int muted);                             // 0x14048b8c0 mutes the sounds
    virtual void vf10();                                      // 0x140490d10
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();                                      // 0x140491140
    virtual int vf17();                                       // 0x14048f500 whether it is ready on the current map
    virtual void vf18();                                      // 0x140488530
    virtual void vf19();                                      // 0x140487ac0
    virtual void vf20();                                      // 0x14048a620 called when the model is there
    virtual void vf21();                                      // 0x14048b290 resets the character
    virtual void vf22();                                      // 0x14048b450 resets the movement
    virtual void vf23();
    virtual void vf24();                                      // 0x140487500
    virtual void vf25();                                      // 0x1404876a0
    virtual int vf26();                                       // 0x140489240
    virtual int vf27();                                       // 0x140489240 the same body
    virtual int vf28();                                       // 0x140489280
    virtual int vf29();                                       // 0x140488b80
    virtual void vf30();                                      // 0x1404868e0
    virtual void vf31(float elapsed);                         // 0x14048b080
    virtual void vf32();                                      // 0x14048ab30 takes the position from the ground object
    virtual void vf33();                                      // 0x14048d670
    virtual int vf34(int arg);                                // 0x140488c50
    virtual void vf35();                                      // 0x1404876d0
    virtual void vf36();                                      // 0x1404877f0
    virtual void vf37();                                      // 0x140487850
    virtual void vf38();                                      // 0x1404878e0
    virtual void vf39();                                      // 0x140487790
    virtual void vf40();                                      // 0x140487730
    virtual void vf41();                                      // 0x140487a60
    virtual void vf42();                                      // 0x140487940
    virtual void vf43();                                      // 0x140487a00
    virtual void vf44();                                      // 0x1404879a0
    virtual void vf45();                                      // 0x14048ca50 records position and rotation
    virtual void vf46();                                      // 0x1404884c0 takes the input away
    virtual void vf47();                                      // 0x140486100
    virtual void vf48();
    virtual ICharaState* vf49(int stateId);                   // 0x14048f1e0 creates a state
    virtual void vf50();
    virtual void vf51();                                      // 0x14048f260
    virtual const Eva::EmVector* vf52();                      // 0x140488040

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
    int CanRise();                                            // 0x1404892f0 GUESS: the name; 0x14048b900 sets NO_DASH on the same maps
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
    Eva::EmVector GetForward() const;                         // 0x1404880a0
    Eva::EmVector GetUp() const;                              // 0x140488160
    int sub_140488220() const;                                // 0x140488220 (+0xb18)
    float GetHeightAboveGround();                             // 0x140488250
    void* sub_1404882f0() const;                              // 0x1404882f0 (+0x620)
    float sub_140488310();                                    // 0x140488310 GUESS: length of the body, kept in +0xbd8
    float GetWaterHeight();                                   // 0x140488450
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
    int sub_140489330();                                      // 0x140489330
    int sub_140489370();                                      // 0x140489370
    int sub_1404893e0() const;                                // 0x1404893e0
    int sub_1404894a0() const;                                // 0x1404894a0
    int HasMoved() const;                                     // 0x1404894b0
    int IsInWater();                                          // 0x140489510
    void sub_140489a30(int enabled);                          // 0x140489a30 an effect on or off
    void sub_140489a70(int arg1, int arg2, int arg3, int arg4, int arg5);  // 0x140489a70
    void sub_14048a490(const LobbyMoveStep* step, float elapsed);  // 0x14048a490 moves by the root motion of the action
    void sub_14048b1d0(const LobbyCharaUnkb30& place, int arg2, int arg3, int arg4);  // 0x14048b1d0
    void sub_14048b250();                                     // 0x14048b250
    void sub_14048b270();                                     // 0x14048b270
    void sub_14048b8f0(float value);                          // 0x14048b8f0
    void sub_14048b900();                                     // 0x14048b900 sets what the current map forbids
    void sub_14048ba40(int arg1, const int& arg2, const int& arg3, float arg4, const Eva::EmVector& arg5, int copy);  // 0x14048ba40
    void sub_14048bf30(int value);                            // 0x14048bf30
    void sub_14048bf40(int value);                            // 0x14048bf40
    void sub_14048bf50(int value);                            // 0x14048bf50
    void sub_14048bf60(int value);                            // 0x14048bf60
    void sub_14048c0f0(float yaw, int arg);                   // 0x14048c0f0 turns to an angle
    void sub_14048c1c0(const Eva::EmVector& position);        // 0x14048c1c0 puts it at a place
    void sub_14048c280(int id);                               // 0x14048c280
    void sub_14048c2a0();                                     // 0x14048c2a0
    void sub_14048c2c0(int enabled);                          // 0x14048c2c0 input on or off
    void sub_14048c340(int enabled);                          // 0x14048c340 input on or off
    void sub_14048c3d0(int enabled);                          // 0x14048c3d0
    void sub_14048c460(int value);                            // 0x14048c460
    void sub_14048c490(int arg1, int arg2, int arg3);         // 0x14048c490
    void sub_14048f1f0();                                     // 0x14048f1f0 creates the states
    Eva::EmVector sub_14048f360();                            // 0x14048f360 the root motion in the world
    int sub_14048f4e0();                                      // 0x14048f4e0
    void sub_14048f540(int arg1, const Eva::EmVector& position);  // 0x14048f540
    void sub_14048f660();                                     // 0x14048f660
    void sub_14048f6b0();                                     // 0x14048f6b0 resets position and movement
    void sub_14048f810();                                     // 0x14048f810 levels the pitch
    void sub_14048f8c0();                                     // 0x14048f8c0
    void sub_14048fbb0(float seconds);                        // 0x14048fbb0
    void sub_14048fbd0(float value);                          // 0x14048fbd0
    void sub_14048fbf0();                                     // 0x14048fbf0 GUESS: takes over a model that has been loaded
    int sub_140385160();                                      // 0x140385160 (folded)
    void sub_140486170();                                     // 0x140486170
    void sub_140486300();                                     // 0x140486300
    LobbyCharaResource* sub_140487f90();                      // 0x140487f90
    void sub_14048d710();                                     // 0x14048d710
    void sub_14048ed60();                                     // 0x14048ed60
    void sub_1404aa550();                                     // 0x1404aa550
    void sub_1404aae00();                                     // 0x1404aae00
    void sub_1404ab0b0(const Eva::EmVector* position);        // 0x1404ab0b0
    void sub_1404ab0c0(int arg);                              // 0x1404ab0c0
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
    void SetPosition(const Eva::EmVector& position) {
        m_position7f0 = position;
        m_position7f0.w = 1.0f;
    }
    // GUESS: name.
    void SetFlag3c8(unsigned int flag, int on) {
        if (on != 0) {
            m_flags3c8 |= flag;
        } else {
            m_flags3c8 &= ~flag;
        }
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
    float m_unk3d0;                    // +0x3d0 the value of +0x3cc before
    int m_unk3d4;                      // +0x3d4 16.16 frames
    int m_unk3d8;                      // +0x3d8 the value of +0x3d4 before
    unsigned char m_pad3dc[0x4];       // +0x3dc
    Eva::EmRandom m_random3e0;         // +0x3e0
    unsigned char m_pad3f0[0x1c];      // +0x3f0
    float m_groundSpeed40c;            // +0x40c factors for the root motion
    float m_airSpeed410;               // +0x410
    float m_scale414;                  // +0x414
    unsigned char m_pad418[0x8];       // +0x418
    float m_jumpSpeed420;              // +0x420
    float m_unk424;                    // +0x424 height added to the recorded position
    unsigned char m_pad428[0x18];      // +0x428
    // +0x440 to +0x510: what vf45 records.
    Eva::EmVector m_unk440;            // +0x440
    Eva::EmVector m_unk450;            // +0x450 +0x440 of the time before
    Eva::EmVector m_unk460;            // +0x460
    Eva::EmVector m_unk470;            // +0x470
    Eva::EmVector m_unk480;            // +0x480
    Eva::EmMatrix m_unk490;            // +0x490
    unsigned int m_unk4d0;             // +0x4d0
    int m_unk4d4;                      // +0x4d4
    int m_unk4d8;                      // +0x4d8
    float m_unk4dc;                    // +0x4dc
    unsigned char m_pad4e0[0x10];      // +0x4e0
    Eva::EmVector m_unk4f0;            // +0x4f0 the last position on the ground
    Eva::EmVector m_unk500;            // +0x500 the direction there
    ILobbyCharaData* m_data510;        // +0x510
    void* m_unk518;                    // +0x518
    int m_unk520;                      // +0x520 0x3ff: none
    unsigned char m_pad524[0x10];      // +0x524
    int m_costume534;                  // +0x534 negative: none
    unsigned char m_pad538[0x70];      // +0x538
    Common::IChara* m_unk5a8;          // +0x5a8, copied into every state
    LobbyGround* m_ground5b0;          // +0x5b0
    int m_unk5b8;                      // +0x5b8
    unsigned char m_pad5bc[0x4];       // +0x5bc
    LobbyCharaSound* m_unk5c0;         // +0x5c0
    unsigned char m_pad5c8[0x18];      // +0x5c8
    unsigned char m_vfxOwner5e0[0x18]; // +0x5e0 the owner given to the Vfx manager
    LobbyCharaUnk5f8* m_unk5f8;                    // +0x5f8
    LobbyCharaUnk600* m_unk600;        // +0x600
    LobbyFollow* m_follow608;          // +0x608
    CharaRide* m_ride610;              // +0x610
    unsigned char m_pad618[0x8];       // +0x618
    void* m_unk620;                    // +0x620
    Command* m_command628;             // +0x628
    LobbyCharaAction m_action630;      // +0x630
    unsigned char m_pad698[0x28];      // +0x698
    float m_unk6c0;                    // +0x6c0
    float m_riseHoldTime6c4;           // +0x6c4 seconds a jump is held before it becomes a rise, 0 = default
    unsigned char m_pad6c8[0x58];      // +0x6c8
    int m_state_id720;                 // +0x720 current LobbyCharaStateId
    int m_unk724;                      // +0x724 GUESS: the state before the current one
    ICharaState* m_states728[23];      // +0x728 by LobbyCharaStateId
    int m_unk7e0;                      // +0x7e0
    int m_unk7e4;                      // +0x7e4
    unsigned char m_pad7e8[0x8];       // +0x7e8
    Eva::EmVector m_position7f0;       // +0x7f0
    Eva::EmVector m_position800;       // +0x800 GUESS: the position before
    Eva::EmVector m_velocity810;       // +0x810
    Eva::EmVector m_accel820;          // +0x820
    Eva::EmVector m_unk830;            // +0x830 the step of the root motion
    Eva::EmVector m_unk840;            // +0x840 GUESS: how far the ground object moved it
    Eva::EmVector m_unk850;            // +0x850
    Eva::EmVector m_unk860;            // +0x860
    Eva::EmVector m_unk870;            // +0x870
    Eva::EmVector m_unk880;            // +0x880 follows LobbyGround +0xd0
    Eva::EmVector m_unk890;            // +0x890 y: height of the reference point
    Eva::EmVector m_unk8a0;            // +0x8a0
    int m_unk8b0;                      // +0x8b0
    int m_unk8b4;                      // +0x8b4
    unsigned char m_pad8b8[0x8];       // +0x8b8
    Eva::EmVector m_unk8c0;            // +0x8c0
    int m_unk8d0;                      // +0x8d0
    int m_unk8d4;                      // +0x8d4
    int m_unk8d8;                      // +0x8d8
    int m_unk8dc;                      // +0x8dc -1: none
    std::vector<Eva::EmVector> m_unk8e0;  // +0x8e0
    unsigned char m_pad8f8[0x18];      // +0x8f8
    float m_yaw910;                    // +0x910 radians
    float m_targetYaw914;              // +0x914 radians
    float m_angle918;                  // +0x918 radians, the pitch
    float m_angle91c;                  // +0x91c radians
    float m_roll920;                   // +0x920 radians
    float m_unk924;                    // +0x924
    float m_unk928;                    // +0x928
    unsigned char m_pad92c[0x4];       // +0x92c
    Eva::EmVector m_forward930;        // +0x930
    float m_unk940;                    // +0x940
    float m_unk944;                    // +0x944
    unsigned char m_pad948[0x8];       // +0x948
    Eva::EmVector m_unk950;            // +0x950
    Eva::EmVector m_unk960;            // +0x960
    int m_unk970;                      // +0x970
    LobbyWater m_water974;             // +0x974
    unsigned char m_pad984[0x4];       // +0x984
    LobbyCharaUnk988 m_unk988;         // +0x988
    unsigned char m_pad994[0x24];      // +0x994
    int m_unk9b8;                      // +0x9b8 -1: none
    int m_unk9bc;                      // +0x9bc
    unsigned char m_pad9c0[0x4];       // +0x9c0
    int m_unk9c4;                      // +0x9c4
    unsigned char m_pad9c8[0x8];       // +0x9c8
    LobbyCharaUnk9d0 m_unk9d0;         // +0x9d0
    LobbyCharaUnk9d0 m_unka10;         // +0xa10
    unsigned char m_pada50[0x40];      // +0xa50
    int m_unka90;                      // +0xa90
    int m_unka94;                      // +0xa94
    unsigned char m_pada98[0x18];      // +0xa98
    int m_stateChangesab0;             // +0xab0 counts the changes of state of a player
    int m_unkab4;                      // +0xab4
    int m_unkab8;                      // +0xab8 1, 2: no root motion
    unsigned char m_padabc[0x20];      // +0xabc
    int m_unkadc;                      // +0xadc
    int m_unkae0;                      // +0xae0
    int m_unkae4;                      // +0xae4
    int m_unkae8;                      // +0xae8
    unsigned char m_padaec[0x8];       // +0xaec
    float m_unkaf4;                    // +0xaf4
    float m_unkaf8;                    // +0xaf8
    float m_unkafc;                    // +0xafc
    int m_unkb00;                      // +0xb00
    float m_unkb04;                    // +0xb04
    unsigned char m_padb08[0x4];       // +0xb08
    int m_unkb0c;                      // +0xb0c
    unsigned char m_padb10[0x4];       // +0xb10
    int m_unkb14;                      // +0xb14
    int m_unkb18;                      // +0xb18
    unsigned char m_padb1c[0x4];       // +0xb1c
    int m_unkb20;                      // +0xb20
    int m_unkb24;                      // +0xb24
    unsigned char m_padb28[0x8];       // +0xb28
    LobbyCharaUnkb30 m_unkb30;         // +0xb30
    int m_unkbb0;                      // +0xbb0
    int m_unkbb4;                      // +0xbb4
    int m_unkbb8;                      // +0xbb8
    unsigned char m_padbbc[0x4];       // +0xbbc
    int m_unkbc0;                      // +0xbc0
    unsigned char m_padbc4[0x4];       // +0xbc4
    int m_muted;                       // +0xbc8
    unsigned char m_padbcc[0xc];       // +0xbcc
    float m_unkbd8;                    // +0xbd8 negative until it is measured
};
static_assert(sizeof(ILobbyChara) == 0xbe0, "ILobbyChara size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
