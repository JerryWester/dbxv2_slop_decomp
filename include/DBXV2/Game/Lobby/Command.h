#pragma once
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
};

// GUESS: name. The pad a Command samples (+0x4d8).
struct LobbyCommandPad {
    enum { BUTTON_COUNT = 20 };

    ~LobbyCommandPad();  // 0x1403c1ac0

    // Questions of CLobbyPlayer, not reviewed.
    int sub_1403c2120();  // 0x1403c2120
    int sub_1403c2140();  // 0x1403c2140
    int sub_1403c2180();  // 0x1403c2180
    int sub_1403c21c0();  // 0x1403c21c0
    int sub_1403c2200();  // 0x1403c2200
    int sub_1403c2240();  // 0x1403c2240
    int sub_1403c2270();  // 0x1403c2270
    int sub_1403c22a0();  // 0x1403c22a0
    int sub_1403c2370();  // 0x1403c2370
    int sub_1403c23c0();  // 0x1403c23c0

    LobbyPadButton* m_buttons[BUTTON_COUNT];  // +0x00
    unsigned char m_pada0[0x30];              // +0xa0
    Eva::EmVector m_move_stick;               // +0xd0
    Eva::EmVector m_camera_stick;             // +0xe0
};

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
    int m_unk500;                         // +0x500
    unsigned char m_pad504[0x9c];         // +0x504
    int m_unk5a0;                         // +0x5a0
    int m_unk5a4;                         // +0x5a4
    int m_injected;                       // +0x5a8
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
