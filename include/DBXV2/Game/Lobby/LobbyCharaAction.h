#pragma once
#include <vector>
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Battle {
struct BacEntry;
struct BacFile;
struct BacItemHeader;
struct BacType00Animation;
struct CancelRange;
}  // namespace Battle

namespace Lobby {

class ILobbyChara;

// The values the action mover reads when a character has no acceleration.
struct LobbyMoveParams {
    unsigned char m_pad00[0x20];
    float m_gravity;      // +0x20
    float m_jumpSpeed;    // +0x24 upward
    float m_jumpGravity;  // +0x28
};

// GUESS: name. A number of frames in 16.16 fixed point, -1: none.
struct LobbyFrame {
    LobbyFrame() {}
    LobbyFrame(int raw) : m_raw(raw) {}
    explicit LobbyFrame(float frames) : m_raw(static_cast<int>(frames * 65536.0f)) {}
    LobbyFrame& operator+=(const LobbyFrame& other) {
        m_raw += other.m_raw;
        return *this;
    }
    LobbyFrame& operator-=(const LobbyFrame& other) {
        m_raw -= other.m_raw;
        return *this;
    }
    operator int() const { return m_raw; }
    float ToSeconds() const {
        return static_cast<float>(m_raw >> 16) * (1.0f / 60.0f) +
               static_cast<float>(static_cast<unsigned short>(m_raw)) * (1.0f / (60.0f * 65536.0f));
    }

    int m_raw;
};

// GUESS: name. The action (animation) a lobby character plays, ILobbyChara
// +0x630. It is the lobby counterpart of Battle::MobAction and reads the same
// BAC files. Frames are 16.16, -1 stands for none.
struct LobbyCharaAction {
    enum { BAC_NUM = 5 };

    enum Flag {
        FLAG_REPEAT = 1,   // the animation has just started its loop again
        FLAG_CHANGED = 4   // GUESS: an animation was started
    };

    void Clear();                     // 0x140491cd0 GUESS: name
    int Update(float elapsed);        // 0x140491ea0 GUESS: name; whether this is the first frame
    void Start(int id);               // 0x1404916f0 GUESS: name
    void UpdateRepeat();              // 0x1404919b0 GUESS: name
    void CollectCancelRanges();       // 0x1404921f0 GUESS: name
    void sub_140492ff0();             // 0x140492ff0
    void ApplyTimeScale();            // 0x1404932a0 GUESS: name
    void sub_140494380();             // 0x140494380
    void sub_1404914e0();             // 0x1404914e0 goes to the last frame
    int sub_140491590();              // 0x140491590 whether the last animation has ended
    int IsFinished();                 // 0x140491600 GUESS: name
    int IsRepeating();                // 0x140491620 GUESS: name
    int sub_140491630(int id);        // 0x140491630 whether there is such an action
    void sub_1404916b0(int arg);      // 0x1404916b0 moves as if arg frames had passed
    void RunStep(void (LobbyCharaAction::*step)());  // 0x140491f90 GUESS: name

    // The steps that ILobbyChara::vf31 runs.
    void MoveEyes();                  // 0x140492ce0 GUESS: name
    void SetCollisionFlags();         // 0x140492e10 GUESS: name
    void Move();                      // 0x140493300 GUESS: name
    void SetStatusFlags();            // 0x140493590 GUESS: name
    void sub_140493ac0();             // 0x140493ac0
    void sub_140494040();             // 0x140494040

    // The steps that ILobbyChara 0x14048f8c0 runs.
    void CheckAura();                 // 0x140492000 GUESS: name; without effect
    void CheckCamera();               // 0x1404920f0 GUESS: name; without effect
    void sub_140492340();             // 0x140492340
    void ShowParts();                 // 0x140493770 GUESS: name
    void sub_1404938a0();             // 0x1404938a0
    void sub_140493da0();             // 0x140493da0

    void Reset();                     // 0x140491d10 GUESS: name
    const Battle::BacType00Animation* FindAnimation(int previous, int current);  // 0x140491aa0 GUESS: name
    float GetTimeScale(int previous, int current);                               // 0x140491bb0 GUESS: name
    int CheckCondition(int previous, int current, const Battle::BacItemHeader* item, int end);  // 0x1404912e0 GUESS: name

    // The frame, or the end of the loop while the action repeats.
    int GetFrame() const {
        int frame = m_frame64;
        if ((m_flags08 & FLAG_REPEAT) != 0) {
            frame = m_repeatEnda4;
        } else if (frame == -1) {
            frame = m_startFrame88;
        }
        return frame;
    }

    const Battle::BacEntry* FindEntry(int id, const Battle::BacFile** bac) const;
    const Battle::BacType00Animation* FindFirstAnimation() const;
    const Battle::BacType00Animation* FindLastAnimation() const;
    int GetStartFrame() const;
    int GetEndFrame() const;
    int GetAnimationFrame() const;

    ILobbyChara* m_chara;             // +0x00
    int m_flags08;                    // +0x08 Flag
    unsigned char m_pad0c[0x4];
    union {
        const LobbyMoveParams* m_params;            // +0x10 the head of the first file
        const Battle::BacFile* m_bacs10[BAC_NUM];   // +0x10
    };
    const Battle::BacFile* m_ownBac38;  // +0x38 GUESS: searched before the others
    int m_ownBacBase40;               // +0x40 the first id of m_ownBac38
    unsigned char m_pad44[0x4];
    const Battle::BacFile* m_bac48;   // +0x48 the file of the action
    int m_id;                         // +0x50
    int m_previousId54;               // +0x54
    const Battle::BacEntry* m_entry58;  // +0x58
    LobbyFrame m_previousFrame60;     // +0x60
    LobbyFrame m_frame64;             // +0x64
    int m_animationStart68;           // +0x68 whole frames
    unsigned char m_pad6c[0x4];
    const Battle::BacType00Animation* m_animation70;       // +0x70 the current one
    const Battle::BacType00Animation* m_firstAnimation78;  // +0x78
    const Battle::BacType00Animation* m_lastAnimation80;   // +0x80
    LobbyFrame m_startFrame88;        // +0x88
    LobbyFrame m_endFrame8c;          // +0x8c
    float m_speed90;                  // +0x90
    float m_riseHoldTime94;           // +0x94 seconds a jump is held before it becomes a rise, 0 = default
    int m_loopCount98;                // +0x98
    int m_unk9c;                      // +0x9c
    LobbyFrame m_repeatStarta0;       // +0xa0
    LobbyFrame m_repeatEnda4;         // +0xa4
    int m_repeatStepsa8;              // +0xa8 GUESS: the steps run for the repeated part too
    int m_unkac;                      // +0xac
    LobbyFrame m_fixedRepeatStartb0;  // +0xb0 GUESS: replaces the loop of the animation
    LobbyFrame m_fixedRepeatEndb4;    // +0xb4
    std::vector<Battle::CancelRange> m_cancelRangesb8;  // +0xb8
    std::vector<Battle::CancelRange> m_cancelRangesd0;  // +0xd0
    int m_unke8;                      // +0xe8
    int m_unkec;                      // +0xec
};
static_assert(sizeof(LobbyCharaAction) == 0xf0, "LobbyCharaAction size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
