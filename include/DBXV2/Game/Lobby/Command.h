#pragma once
#include <functional>
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

// Bits of LobbyInputFrame::m_buttons. The actions are inferred from the states
// that ask for them.
enum LobbyButtonBit : unsigned int {
    LOBBY_BTN_BOOST = 0x1u,
    LOBBY_BTN_JUMP = 0x2u,          // held: rise
    LOBBY_BTN_FALL = 0x4u,
    LOBBY_BTN_08 = 0x8u,            // slot 13, use unknown
    LOBBY_BTN_RIDE = 0x10u,
    LOBBY_BTN_TELEPORT = 0x40u,
    LOBBY_BTN_FOLLOW_RISE = 0x80u,
    LOBBY_BTN_FOLLOW_FALL = 0x100u,
    LOBBY_BTN_CONSUMED = 0x80000000u
};

// One entry of the input ring.
struct LobbyInputFrame {
    unsigned int m_buttons;    // +0x00 LobbyButtonBit
    unsigned int m_unk04;      // +0x04
    Eva::EmVector m_stick;     // +0x10
};
static_assert(sizeof(LobbyInputFrame) == 0x20, "LobbyInputFrame size");

// GUESS: name. A button of the pad below; only slot 3 is used here.
class LobbyPadButton {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual int IsHeld();
    virtual int vf04();
    virtual int vf05();   // +0x28
    virtual int vf06();   // +0x30
    virtual int vf07();
    virtual bool vf08();  // +0x40
};

// The masks of LobbyCommandPad.
struct LobbyPadMasks {
    unsigned int m_masks[15];
};

// GUESS: name. The pad a Command samples (+0x4d8). The std::function in it is
// bound to a method of XG::Game::Lobby::KeyInput, so that is its real name.
struct LobbyCommandPad {
    enum { BUTTON_COUNT = 20 };

    ~LobbyCommandPad();  // 0x1403c1ac0

    void Init();         // 0x1403c2530
    void ClearSticks();  // 0x1403c2440
    void KeepStick();    // 0x1403c2410
    void Update();       // 0x1403c24d0
    void sub_1403c24a0(unsigned int kind, int arg2);  // 0x1403c24a0
    // Declared by address only.
    void sub_1403c1b50(int index, int arg2, int arg3, void* arg4);
    void sub_1403c2760();

    // Questions about single buttons, each to the pad or the keyboard and to
    // one entry of m_buttons.
    int sub_1403c2110();  // 0x1403c2110
    int sub_1403c2120();  // 0x1403c2120
    int sub_1403c2140();  // 0x1403c2140
    int sub_1403c2180();  // 0x1403c2180
    int sub_1403c21c0();  // 0x1403c21c0
    int sub_1403c2200();  // 0x1403c2200
    int sub_1403c2240();  // 0x1403c2240
    int sub_1403c2270();  // 0x1403c2270
    int sub_1403c22a0();  // 0x1403c22a0
    int sub_1403c22d0();  // 0x1403c22d0
    int sub_1403c2320();  // 0x1403c2320
    int sub_1403c2370();  // 0x1403c2370
    int sub_1403c23c0();  // 0x1403c23c0

    void Release();  // expanded; gives the action map and the bit back

    LobbyPadButton* m_buttons[BUTTON_COUNT];  // +0x00
    void* m_unka0[6];                         // +0xa0
    Eva::EmVector m_move_stick;               // +0xd0
    Eva::EmVector m_camera_stick;             // +0xe0
    char m_action_map[8];                     // +0xf0, name in Drv, empty: none
    int m_index;                              // +0xf8, its bit in dat_141588284, -1: none
    LobbyPadMasks m_masks;                    // +0xfc
    int m_paused;                             // +0x138, not 0: Update does nothing
    unsigned int m_kind13c;                   // +0x13c
    Eva::EmVector m_kept_stick;               // +0x140
    int m_unk150;                             // +0x150
    int m_unk154;                             // +0x154
    unsigned char m_pad158[0x08];             // +0x158
    std::function<void()> m_update;           // +0x160
};

static_assert(sizeof(LobbyCommandPad) == 0x1a0, "LobbyCommandPad size");

class CommandLayoutFixer {
public:
    virtual ~CommandLayoutFixer() {}  // deleting 0x1403c0100
};

// XG::Game::Lobby::Command, vtable 0x141083ff8 (24 slots). The input history of
// a lobby character; the states ask it before they change. It is the small
// counterpart of Battle::Command. Method and member names are GUESSES.
class Command : public CommandLayoutFixer {
public:
    enum { RING_SIZE = 32, RING_MASK = RING_SIZE - 1 };

    // Edge tests of CheckEdge, as in Battle::Command.
    class CheckEdgeFunc {
    public:
        virtual ~CheckEdgeFunc() {}  // deleting 0x1403c00c0
        virtual int Check(Command* command, int index, unsigned int mask, int ignoreConsumed) = 0;
        virtual int TestBits(unsigned int current, unsigned int previous, unsigned int mask) = 0;
    };

    class CheckStandEdgeFunc : public CheckEdgeFunc {
    public:
        virtual int Check(Command* command, int index, unsigned int mask, int ignoreConsumed);     // 0x1403c0060
        virtual int TestBits(unsigned int current, unsigned int previous, unsigned int mask);  // 0x1401f9ae0 (folded)
    };

    explicit Command(LobbyCommandPad* pad);         // 0x1403bff80
    virtual void Reset();                           // 0x1403c0ae0 slot 1
    virtual void PreUpdate();                       // 0x1403c09d0 slot 2
    virtual void SamplePad();                       // 0x1403c0da0 slot 3
    virtual void PostUpdate();                      // 0x1403c0890 slot 4
    virtual int IsJumpPressed();                    // 0x1403c0490 slot 5
    virtual int IsRiseHeld();                       // 0x1403c0470 slot 6
    virtual int IsFallPressed();                    // 0x1403c0300 slot 7
    virtual int IsFallHeld();                       // 0x1403c02d0 slot 8
    virtual int IsSuiteHeight();                    // 0x1403c0680 slot 9
    virtual int IsRideBoostPressed();               // 0x1403c0180 slot 10
    virtual int IsBoostDash();                      // 0x1403c0150 slot 11
    virtual int IsRide();                           // 0x1403c0580 slot 12
    virtual int IsButton08Pressed();                // 0x1403c0250 slot 13
    virtual int IsTeleport();                       // 0x1403c07a0 slot 14
    virtual int IsFollowRise();                     // 0x1403c0650 slot 15
    virtual int IsFollowFall();                     // 0x1403c0620 slot 16
    virtual int IsStickTilted(float threshold);     // 0x1403c0530 slot 17
    virtual int IsStickPushed(float threshold);     // 0x1403c0550 slot 18
    virtual int vf19();                             // 0x14001f590 (folded) slot 19
    virtual void InjectButtons(unsigned int buttons);                      // 0x1403c0ba0 slot 20
    virtual void InjectFrame(unsigned int buttons, unsigned int unk04);    // 0x1403c0c40 slot 21
    virtual void InjectStick(float x, float y);     // 0x1403c0ce0 slot 22
    virtual void SetStickTilt(float tilt);          // 0x1403c0d70 slot 23

    void SetOwner(ILobbyChara* chara) { m_chara = chara; }  // GUESS: name
    void SetEnabled(int enabled);                   // 0x1403c0140
    void sub_14001f580();                           // 0x14001f580 (folded, empty)
    Eva::EmVector GetMoveStick();                   // 0x1403c0820
    float GetStickTilt();                           // 0x1403c0830
    Eva::EmVector GetCameraStick();                 // 0x1403c0840
    void ClearInput();                              // 0x1403c0a30
    int CheckEdge(int index, unsigned int mask, int ignoreConsumed, CheckEdgeFunc* func);  // 0x1403c1120
    int GetTimeWindowFrames(int frames);            // 0x1403c1200
    void sub_1403c12c0(Eva::EmVector* stick, int arg);  // 0x1403c12c0

private:
    int IsHeld(int index, unsigned int mask, int ignoreConsumed);
    int CheckStandEdge(int index, unsigned int mask, int ignoreConsumed);
    void ClearRing();
    void ClearScript();
    void AdvanceRing();

    ILobbyChara* m_chara;                 // +0x008
    int m_enabled;                        // +0x010
    int m_mode;                           // +0x014
    LobbyInputFrame m_ring[RING_SIZE];    // +0x020
    int m_head;                           // +0x420 newest frame
    int m_next;                           // +0x424 frame being written
    int m_consumed;                       // +0x428 -1 = none
    float m_ring_times[RING_SIZE];        // +0x42c
    Eva::EmVector m_move_stick;           // +0x4b0
    Eva::EmVector m_prev_move_stick;      // +0x4c0
    float m_stick_tilt;                   // +0x4d0
    float m_prev_stick_tilt;              // +0x4d4
    LobbyCommandPad* m_pad;               // +0x4d8
    LobbyInputFrame m_locked;             // +0x4e0 held since before the command was enabled
    int m_unk500;                         // +0x500 the motion sensors move the stick
    Eva::EmMatrix m_motion_rest[2];       // +0x510 GUESS: how each half of the pad is held at rest
    float m_motion_power[2];              // +0x590 square of the last acceleration
    float m_motion_times[2];              // +0x598 seconds the motion still counts
    int m_unk5a0;                         // +0x5a0 frames the pad is tilted down
    int m_unk5a4;                         // +0x5a4
    int m_injected;                       // +0x5a8
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
