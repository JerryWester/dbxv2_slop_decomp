#pragma once
#include <cstddef>
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;
struct CommandPad;

// ============================================================================
// BCM (Battle Command) binary format & input bitmasks
// ============================================================================

// Button bits stored in CommandInputFrame::m_buttons00 and BcmEntry::m_buttonMask08.
// Confirmed from Command::vf03 (SamplePadInput), Command::CheckEdge (0x1401f9610),
// Command::IsButtonHeld (0x1401fa5c0), and kHoldTrackButtons (0x140f89c10).
// 0x20 is boost, 0x40 guard and 0x200000 descend: the movement states agree
// (GuardDash/GuardRun hold vf09, Fall holds vf17) and so do XV2-Tools' BCM names.
enum BcmButtonBit : unsigned int {
    BCM_BTN_LIGHT          = 0x00000001u,  // Pad slot 0: Light Attack (Square / X)
    BCM_BTN_HEAVY          = 0x00000002u,  // Pad slot 1: Heavy Attack (Triangle / Y)
    BCM_BTN_KIBLAST        = 0x00000004u,  // Pad slot 2: Ki Blast (Circle / B)
    BCM_BTN_JUMP           = 0x00000008u,  // Pad slot 5: Jump (Cross / A)
    BCM_BTN_SKILL_MOD      = 0x00000010u,  // Pad slot 3: Super Skill modifier (R2 / RT)
    BCM_BTN_BOOST          = 0x00000020u,  // Pad slot 4: Boost
    BCM_BTN_GUARD          = 0x00000040u,  // Pad slot 7: Guard (with ASCEND held, also descends)
    BCM_BTN_SUPER1         = 0x00000100u,  // Virtual: SKILL_MOD + LIGHT
    BCM_BTN_SUPER2         = 0x00000200u,  // Virtual: SKILL_MOD + HEAVY
    BCM_BTN_SUPER3         = 0x00000400u,  // Virtual: SKILL_MOD + KIBLAST
    BCM_BTN_SUPER4         = 0x00000800u,  // Virtual: SKILL_MOD + JUMP
    BCM_BTN_ULT1           = 0x00001000u,  // Virtual: ULT_MOD(+SKILL_MOD) + LIGHT
    BCM_BTN_ULT2           = 0x00002000u,  // Virtual: ULT_MOD(+SKILL_MOD) + HEAVY
    BCM_BTN_EVASIVE        = 0x00004000u,  // Virtual: ULT_MOD(+SKILL_MOD) + KIBLAST
    BCM_BTN_AWOKEN         = 0x00008000u,  // Virtual: ULT_MOD(+SKILL_MOD) + JUMP
    BCM_BTN_ACTIVE_FACE    = 0x00010000u,  // Virtual: face button of active m_curSkillSlotDB4
    BCM_BTN_ACTIVE_SUPER   = 0x00020000u,  // Virtual: SKILL_MOD + active slot face button
    BCM_BTN_ACTIVE_ULT     = 0x00040000u,  // Virtual: ULT_MOD(+SKILL_MOD) + active slot face button
    BCM_BTN_LOCK_ON        = 0x00080000u,  // Pad slot 9: Target Lock (R1 / RB)
    BCM_BTN_SWITCH_TARGET  = 0x00100000u,  // Pad slot 10: Switch Target / Scouter
    BCM_BTN_DESCEND        = 0x00200000u,  // Pad slot 6: Descend
    BCM_BTN_DASH           = 0x00400000u,  // Pad slot 8: Dash
    BCM_BTN_ASCEND         = 0x00800000u,  // Pad slot 21: Ascend (also aliases BCM_BTN_JUMP)
    BCM_BTN_ULT_MOD        = 0x01000000u,  // Pad slot 22: Ultimate modifier (L2 / LT)
    BCM_BTN_CONSUMED_FRAME = 0x80000000u,  // Ring frame consumed by a committed BCM command
};

// Directional bits stored in CommandInputFrame::m_dirFlags04 and BcmEntry::m_dirCondition04.
// Confirmed from Command::vf03 (0x1401f8110) and Command::CheckBcmDirection (0x1401f9a60).
enum BcmDirBit : unsigned int {
    BCM_DIR_CHARA_FWD    = 0x0001u,  // Character-local Z < -0.5 (toward opponent/facing)
    BCM_DIR_CHARA_BACK   = 0x0002u,  // Character-local Z > +0.5 (away)
    BCM_DIR_CHARA_LEFT   = 0x0004u,  // Character-local X < -0.5
    BCM_DIR_CHARA_RIGHT  = 0x0008u,  // Character-local X > +0.5
    BCM_DIR_FLICK        = 0x0010u,  // Neutral-to-direction flick (Smash/Directional tap)
    BCM_DIR_CAM_UP       = 0x0020u,  // Camera-relative +Z > +0.5
    BCM_DIR_CAM_DOWN     = 0x0040u,  // Camera-relative -Z < -0.5
    BCM_DIR_CAM_LEFT     = 0x0080u,  // Camera-relative -X < -0.5
    BCM_DIR_CAM_RIGHT    = 0x0100u,  // Camera-relative +X > +0.5
};

// Trigger evaluation mode in BcmEntry::m_holdType0c (confirmed from 0x1401f8ff0).
enum BcmHoldType : unsigned short {
    BCM_HOLD_PRESS_EDGE        = 0,  // Rising edge (supports multi-button tolerance window)
    BCM_HOLD_RELEASE_AFTER     = 1,  // Released now, held prev frame, holdFrames >= m_holdFrames14
    BCM_HOLD_HELD_DURATION     = 2,  // Held now and holdFrames >= m_holdFrames14
    BCM_HOLD_RELEASE_EDGE      = 3,  // Falling edge (CheckReleaseEdgeFunc)
    BCM_HOLD_NOT_HELD_NOW      = 4,  // Only at ringHead and button not held
};

// Single 0x70-byte node in a loaded .bcm binary command tree.
// Offsets +0x30/+0x34/+0x38 are byte offsets relative to the owning BcmFile*.
// GUESS: field names.
struct BcmEntry {
    unsigned int m_unk00;             // +0x00
    unsigned int m_dirCondition04;    // +0x04 (BcmDirBit mask; 0 = any)
    unsigned int m_buttonMask08;      // +0x08 (BcmButtonBit mask)
    unsigned short m_holdType0c;      // +0x0c (BcmHoldType 0..4)
    unsigned short m_loopMode0e;      // +0x0e (vf33/vf34: 2=hold, 3=tap, 5=rapid-tap, 6=dir+hold)
    unsigned short m_activatorState10;// +0x10 (matched against pass/state in CanExecuteBcmEntry)
    unsigned char m_targetChara12;    // +0x12 (only against this one, 0 for any; GUESS: name)
    unsigned char m_level13;          // +0x13 (skill level it needs)
    short m_holdFrames14;             // +0x14 (required hold duration in 60fps frames)
    short m_maxLoopFrames16;          // +0x16 (copied to Command::m_maxLoopFramesDCC on commit)
    unsigned int m_activatorConditions18; // +0x18 (what the command needs: 1 ground, 2 air, ...; bits 13/14/15 end the vf33 hold loop)
    unsigned int m_activatorState1c;      // +0x1c (mask of states it can start from, tested by Mob::vf58)
    short m_bacId20;                  // +0x20 (BAC action index; patched by skill base offset)
    short m_chargedBacId22;           // +0x22 (one after the action of a full charge, 0 without one)
    short m_bacId24;                  // +0x24 (more action indices, 0 without one)
    short m_bacId26;                  // +0x26
    short m_bacId28;                  // +0x28
    short m_bacId2a;                  // +0x2a (these two are negative without one)
    short m_bacId2c;                  // +0x2c
    unsigned short m_value2e;         // +0x2e (2: Mob::DelayState never delays the skill)
    unsigned int m_siblingOffset30;   // +0x30 (byte offset from BcmFile* to next sibling node)
    unsigned int m_childOffset34;     // +0x34 (byte offset from BcmFile* to first child node)
    unsigned int m_loopOffset38;      // +0x38 (byte offset from BcmFile* to continuation/loop node)
    unsigned char m_pad3c[0x04];      // +0x3c
    unsigned short m_kiCost40;        // +0x40
    unsigned short m_healthCost42;    // +0x42
    float m_cost44;                   // +0x44 (GUESS: stamina)
    unsigned char m_pad48[0x04];      // +0x48
    int m_receiverType4c;             // +0x4c (1..11 switch vs m_activeCancelMaskF30; 5/12 dedup)
    short m_healthLimit50;            // +0x50 (health it needs, negative: at most)
    unsigned char m_mobCond52;        // +0x52 (passed to Mob::vf56)
    unsigned char m_exclusion53;      // +0x53
    unsigned int m_staminaCost54;     // +0x54
    unsigned char m_pad58[0x04];      // +0x58
    short m_kiLimit5c;                // +0x5c (ki it needs, negative: at most)
    unsigned char m_pad5e[0x02];      // +0x5e
    float m_healthRate60;             // +0x60 (the same as a share of the health)
    short m_formLevel64;              // +0x64
    short m_form66;                   // +0x66 (-1 for any)
    union {
        unsigned char m_extraFlags68; // +0x68 (bit 0x40 checked in vf33)
        unsigned int m_flags68;
    };
    unsigned char m_model6c;          // +0x6c (1: created characters, 2..9: models 0x64..0x6b)
    unsigned char m_pad6d[0x03];      // +0x6d
};
static_assert(sizeof(BcmEntry) == 0x70, "BcmEntry size");

// Loaded .bcm file header (#BCM).
// GUESS: field names.
struct BcmFile {
    unsigned int m_magic00;           // +0x00 ("#BCM")
    unsigned int m_unk04;             // +0x04
    int m_entryCount08;               // +0x08
    unsigned int m_entriesOffset0c;   // +0x0c (>= 0x10)

    BcmEntry* GetRootEntry() {
        if (m_entryCount08 <= 0) {
            return nullptr;
        }
        if (m_entriesOffset0c < 0x10u) {
            return nullptr;
        }
        return reinterpret_cast<BcmEntry*>(reinterpret_cast<unsigned char*>(this) + m_entriesOffset0c);
    }

    BcmEntry* ResolveOffset(unsigned int offset) {
        if (offset == 0u) {
            return nullptr;
        }
        return reinterpret_cast<BcmEntry*>(reinterpret_cast<unsigned char*>(this) + offset);
    }
};

// One 0x30-byte entry in Command's 64-frame circular input ring (+0x020..+0xc1f).
// GUESS: field names.
struct CommandInputFrame {
    unsigned int m_buttons00;         // +0x00 (BcmButtonBit mask; sign bit = consumed)
    unsigned int m_dirFlags04;        // +0x04 (BcmDirBit mask)
    unsigned int m_pad08[2];          // +0x08..+0x0f
    Eva::EmVector m_stick10;          // +0x10..+0x1f
    int m_hitstopOrGuard20;           // +0x20 (extends buffer window in GetInputBufferWindow)
    int m_unk24;                      // +0x24
    unsigned int m_pad28[2];          // +0x28..+0x2f
};
static_assert(sizeof(CommandInputFrame) == 0x30, "CommandInputFrame size");

// 0x90-byte matched BCM command output (+0xe10 current, +0xea0 buffered).
// GUESS: field names.
struct CommandResult {
    unsigned int m_flags00;           // +0x00 (bit 31 = valid; bits 8..11 = skillSlot+1 or 0)
    unsigned int m_pad04;             // +0x04
    BcmFile* m_bcmFile08;             // +0x08
    BcmEntry* m_bcmEntry10;           // +0x10
    int m_holdFrames18;               // +0x18 (recorded hold duration for holdType == 1)
    int m_mobUnk10c_1c;               // +0x1c (Mob +0x10c snapshot)
    BcmEntry m_resolvedEntry20;       // +0x20..+0x8f (copy with skill BAC offsets applied)

    int GetSkillSlot() const {
        unsigned int code = (m_flags00 >> 8) & 0xfu;
        return code == 0u ? -1 : static_cast<int>(code) - 1;
    }
};
static_assert(sizeof(CommandResult) == 0x90, "CommandResult size");

// Alignment/layout helper base class (vtable 0x140f8a008).
class CommanLayoutFixer {
public:
    virtual ~CommanLayoutFixer();     // deleting 0x1401f6090
};

// RTTI XG::Game::Battle::Command (vtable 0x140f8a078, base CommanLayoutFixer, 42 virtual slots).
// Fighter input ring buffer, directional stick transformer, and BCM cancel-tree evaluator
// owned at Mob +0x4e8.
// GUESS: non-virtual method and member names.
class Command : public CommanLayoutFixer {
public:
    // Edge-test strategy classes used by Command::CheckEdge (0x1401f9610).
    class CheckEdgeFunc {
    public:
        virtual ~CheckEdgeFunc() {}                                                           // deleting 0x1401f6050
        virtual int Check(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) = 0;  // [1]
        virtual int TestBits(unsigned int cur, unsigned int prev, unsigned int mask) = 0;         // [2]
    };

    class CheckReleaseEdgeFunc : public CheckEdgeFunc {
    public:
        int Check(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) override; // 0x1401f5fb0
        int TestBits(unsigned int cur, unsigned int prev, unsigned int mask) override;        // 0x1401f9ac0
    };

    class CheckStandEdgeFunc : public CheckEdgeFunc {
    public:
        int Check(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) override; // 0x1401f6000
        int TestBits(unsigned int cur, unsigned int prev, unsigned int mask) override;        // 0x1401f9ae0
    };

    // Virtual table slots [1..41] (slot [0] inherited deleting dtor 0x1401f6090).
    virtual void vf01();                                                                      // [1]  0x1401f7950 Initialize/ResetAll
    virtual void vf02();                                                                      // [2]  0x1401f77b0 PreUpdateInput
    virtual void vf03();                                                                      // [3]  0x1401f8110 SamplePadInput
    virtual void vf04();                                                                      // [4]  0x1401f74c0 PostUpdateInput
    virtual int vf05(unsigned int mask);                                                      // [5]  0x1401f7010 IsButtonPressedNow
    virtual int vf06(unsigned int mask);                                                      // [6]  0x1401f6fa0 IsButtonHeldNow
    virtual int vf07(unsigned int mask);                                                      // [7]  0x1401f6fd0 IsButtonReleasedNow
    virtual int vf08();                                                                       // [8]  0x1401f6c80 IsGuardPressed
    virtual int vf09();                                                                       // [9]  0x1401f6c50 IsGuardHeld
    virtual int vf10();                                                                       // [10] 0x1401f6850 IsKiBlastPressed
    virtual int vf11();                                                                       // [11] 0x1401f6800 IsKiBlastReleased
    virtual int vf12();                                                                       // [12] 0x1401f67d0 IsKiBlastHeld
    virtual int vf13();                                                                       // [13] 0x1401f7050 IsGuardPressedBuffered
    virtual int vf14();                                                                       // [14] 0x1401f6d00 IsAscendPressed
    virtual int vf15();                                                                       // [15] 0x1401f6cd0 IsAscendHeld
    virtual int vf16();                                                                       // [16] 0x1401f6a90 IsDescendTriggered
    virtual int vf17();                                                                       // [17] 0x1401f6a00 IsDescendHeld
    virtual int vf18();                                                                       // [18] 0x1401f7120 IsDoubleTapAscend
    virtual int vf19();                                                                       // [19] 0x1401f6740 IsBoostPressedBuffered
    virtual int vf20();                                                                       // [20] 0x1401f6710 IsBoostHeld
    virtual int vf21();                                                                       // [21] 0x1401f68a0 IsAnyActionPressedBuffered
    virtual int vf22();                                                                       // [22] 0x1401f69b0 IsDashReleased
    virtual int vf23();                                                                       // [23] 0x1401f6bd0 IsGuardLightTriggered
    virtual int vf24();                                                                       // [24] 0x1401f7350 IsGuardAndSwitchTargetHeld
    virtual int vf25();                                                                       // [25] 0x1401f71f0 IsLockOnTriggered
    virtual int vf26();                                                                       // [26] 0x1401f72a0 IsSwitchTargetTriggered
    virtual int vf27();                                                                       // [27] 0x1401f7270 IsLockOnHeld
    virtual int vf28();                                                                       // [28] 0x1401f7320 IsSwitchTargetHeld
    virtual int vf29(float threshold);                                                        // [29] 0x1401f6d50 IsStickTilted
    virtual int vf30(float threshold);                                                        // [30] 0x1401f6d60 IsStickTiltEdge
    virtual void vf31();                                                                      // [31] 0x1401f60d0 UpdateCommand
    virtual int vf32(int useAlt, int minFrame, int altFrame, int* outAltHit);                 // [32] 0x1401f6180 UpdateHoldReleaseCancel
    virtual int vf33(int minFrame);                                                           // [33] 0x1401f6d80 UpdateHoldLoop
    virtual int vf34();                                                                       // [34] 0x1401f6f60 IsRapidTapActive
    virtual float vf35();                                                                     // [35] 0x1401f73d0 GetMashMeter
    virtual void vf36(float value);                                                           // [36] 0x1401f80e0 SetMashMeter
    virtual int vf37(unsigned int cancelMask, int ignoreRoot);                                // [37] 0x1401f63e0 CanCancelCategory
    virtual void vf38(unsigned int buttons);                                                  // [38] 0x1401f7bc0 InjectButtons
    virtual void vf39(unsigned int buttons, unsigned int dirFlags);                           // [39] 0x1401f7c40 InjectInput
    virtual void vf40(float stickX, float stickY);                                            // [40] 0x1401f7d00 SetStickInput
    virtual void vf41(unsigned int buttons, unsigned int dirFlags, float stickX, float stickY); // [41] 0x1401f7cc0 QueueInputOverride

    // Public/helper non-virtual methods in 0x1401f5fb0..0x1401fb1bf.
    void SetControlEnabled(int enabled);                                                      // 0x1401f62a0
    void SetSkillSlotEnabled(int slotIndex, int enabled);                                     // 0x1401f6330
    void PadThunk1FBF90(int a, float b);                                                      // 0x1401f6370
    void PadThunk1FBD50(int a);                                                               // 0x1401f6380
    void PadThunk1FBDA0(int a);                                                               // 0x1401f6390
    void PadThunk1FBDF0(int a);                                                               // 0x1401f63a0
    void PadThunk1FBE50();                                                                    // 0x1401f63b0
    void PadThunk1FBF00(int a);                                                               // 0x1401f63c0
    void PadThunk1FBF80();                                                                    // 0x1401f63d0
    static int GetMultiButtonWindow();                                                        // 0x1401f73b0
    float GetStickTilt() const;                                                               // 0x1401f73c0
    int GetHoldFrames(unsigned int buttonMask);                                               // 0x1401f73e0
    int IsAnyFaceButtonTappedRecently();                                                      // 0x1401f7400
    static int IsResultTerminal(const CommandResult* result);                                 // 0x1401f7480
    void ClearHoldCancelState();                                                              // 0x1401f7840
    void ClearInputRing();                                                                    // 0x1401f7850
    void ResetBcmState();                                                                     // 0x1401f78d0
    void SetBaseBcm(BcmFile* file);                                                           // 0x1401f7ba0
    void SetForcedCommand(int index);                                                         // 0x1401f7bb0
    void ForceBcmEntry(int entryIndex, int skillSlot);                                        // 0x1401f7d90
    void ForceBcmEntryIfAllowed(int entryIndex, int skillSlot);                               // 0x1401f7f30

    void EvaluateBcm();                                                                       // 0x1401f8800
    int CheckBcmButtonTrigger(const BcmEntry* entry, int ringIdx, int allowMultiWindow, unsigned int mask); // 0x1401f8ff0
    int CanExecuteBcmEntry(BcmFile* file, BcmEntry* entry, BcmEntry* resolved, int ringIdx,
                           int pass, int isChain, unsigned int mask);                         // 0x1401f9230
    int CheckEdge(int ringIdx, unsigned int mask, int ignoreDisabled, CheckEdgeFunc* func);   // 0x1401f9610
    int CheckBcmDirection(const BcmEntry* entry, int ringIdx);                                // 0x1401f9a60
    void ExecuteForcedCommand(int delta);                                                     // 0x1401f9b00
    int SearchBcmBranch(CommandResult* outResult, BcmFile* file, BcmEntry* firstSibling,
                        int ringIdx, int pass, int isChain, unsigned int overrideMask);       // 0x1401f9d50
    unsigned int GetSkillSlotFaceButton(int slot) const;                                      // 0x1401f9fd0
    int GetTimeWindowFrames(int minFrames);                                                   // 0x1401fa040
    int GetInputBufferWindow() const;                                                         // 0x1401fa100
    int GetHoldSlotIndex(unsigned int buttonMask) const;                                      // 0x1401fa170
    int CheckButtonsTappedWithin(int frames, unsigned int mask);                              // 0x1401fa280
    int IsButtonHeld(int ringIdx, unsigned int mask, int ignoreDisabled, int skillSlot);      // 0x1401fa5c0
    void AdvanceInputRing();                                                                  // 0x1401fa9b0
    void SetActiveSkillSlotFromMask(unsigned int mask);                                       // 0x1401fab60
    int CommitForcedResult(CommandResult* outResult, BcmFile* file, BcmEntry* entry,
                           const BcmEntry* resolved, unsigned int triggerMask,
                           unsigned int skillMask, int skillSlot);                            // 0x1401fabf0
    int CommitRingResult(CommandResult* outResult, BcmFile* file, BcmEntry* entry,
                         const BcmEntry* resolved, int ringIdx, unsigned int triggerMask,
                         unsigned int skillMask, int skillSlot);                              // 0x1401faed0

    // Member layout (+0x008..+0x104f).
    Mob* m_mob08;                       // +0x008
    int m_enabled10;                    // +0x010
    int m_mode14;                       // +0x014 (1 in training/CPU mode)
    int m_inputMode18;                  // +0x018
    int m_pad1c;                        // +0x01c
    CommandInputFrame m_ring20[64];     // +0x020..+0xc1f (0xc00 bytes)
    int m_ringHeadC20;                  // +0xc20 (latest written frame 0..63)
    int m_ringNextC24;                  // +0xc24 (next write slot 0..63)
    int m_consumedRingIdxC28;           // +0xc28 (-1 or last frame to mark consumed)
    float m_ringTimesC2c[64];           // +0xc2c..+0xd2b (0x100 bytes; Timer::GetTotalTime)
    int m_padD2c;                       // +0xd2c
    Eva::EmVector m_moveStickD30;       // +0xd30..+0xd3f
    float m_stickTiltD40;               // +0xd40 (squared stick magnitude)
    float m_prevStickTiltD44;           // +0xd44
    CommandPad* m_padD48;               // +0xd48
    BcmFile* m_baseBcmD50;              // +0xd50 (character base BCM)
    BcmFile* m_skillBcmD58[9];          // +0xd58..+0xd9f (0-3=Super1-4, 4-5=Ult1-2, 6=Awoken, 7=Blast, 8=Evasive)
    BcmFile* m_curBcmFileDA0;           // +0xda0
    BcmEntry* m_curBcmNodeDA8;          // +0xda8
    unsigned int m_curTriggerMaskDB0;   // +0xdb0
    int m_curSkillSlotDB4;              // +0xdb4 (-1 or 0..6)
    float m_sinceCommitFramesDB8;       // +0xdb8 (60fps frames since last commit)
    int m_holdCancelUsedDBC;            // +0xdbc
    int m_holdCancelActiveDC0;          // +0xdc0
    int m_holdLoopEndedDC4;             // +0xdc4
    float m_holdLoopFramesDC8;          // +0xdc8
    int m_maxLoopFramesDCC;             // +0xdcc
    unsigned int m_disabledSkillMaskDD0;// +0xdd0 (bitmask of disabled skill slots)
    float m_holdDurationsDD4[8];        // +0xdd4..+0xdf3 (60fps hold counters for kHoldTrackButtons)
    float m_mashMeterDF4;               // +0xdf4 ([0.0f, 1.0f] mash/struggle gauge)
    int m_overridePendingDF8;           // +0xdf8
    unsigned int m_overrideButtonsDFC;  // +0xdfc
    unsigned int m_overrideDirE00;      // +0xe00
    float m_overrideStickXE04;          // +0xe04
    float m_overrideStickYE08;          // +0xe08
    int m_padE0c;                       // +0xe0c
    CommandResult m_resultE10;          // +0xe10..+0xe9f (0x90 bytes)
    CommandResult m_bufferedResultEA0;  // +0xea0..+0xf2f (0x90 bytes)
    unsigned int m_activeCancelMaskF30; // +0xf30 (cached cancel-group bitmask from vf37)
    int m_hasInjectedInputF34;          // +0xf34
    int m_aiInjectedF38;                // +0xf38
    unsigned int m_activeHoldBtnF3C;    // +0xf3c
    int m_activeHoldSlotF40;            // +0xf40 (-1 or skill slot)
    int m_holdLockActiveF44;            // +0xf44
    int m_holdAllowedF48;               // +0xf48
    int m_padF4c;                       // +0xf4c
    Eva::EmVector m_vecF50;             // +0xf50
    Eva::EmVector m_vecF60;             // +0xf60
    Eva::EmVector m_vecF70;             // +0xf70
    Eva::EmVector m_vecF80;             // +0xf80
    int m_extraF90[12];                 // +0xf90..+0xfbf (4 x 12-byte blocks)
    int m_forcedCmdFC0;                 // +0xfc0 (-1 when none)
    float m_lastPressTimeFC4[32];       // +0xfc4..+0x1043 (per-button Timer::GetTotalTime)
    unsigned char m_pad1044[0x0c];      // +0x1044..+0x104f (align to 0x10)
};
static_assert(offsetof(Command, m_ring20) == 0x20, "m_ring20");
static_assert(offsetof(Command, m_ringHeadC20) == 0xc20, "m_ringHeadC20");
static_assert(offsetof(Command, m_moveStickD30) == 0xd30, "m_moveStickD30");
static_assert(offsetof(Command, m_baseBcmD50) == 0xd50, "m_baseBcmD50");
static_assert(offsetof(Command, m_curBcmFileDA0) == 0xda0, "m_curBcmFileDA0");
static_assert(offsetof(Command, m_disabledSkillMaskDD0) == 0xdd0, "m_disabledSkillMaskDD0");
static_assert(offsetof(Command, m_resultE10) == 0xe10, "m_resultE10");
static_assert(offsetof(Command, m_bufferedResultEA0) == 0xea0, "m_bufferedResultEA0");
static_assert(offsetof(Command, m_activeCancelMaskF30) == 0xf30, "m_activeCancelMaskF30");
static_assert(offsetof(Command, m_forcedCmdFC0) == 0xfc0, "m_forcedCmdFC0");
static_assert(offsetof(Command, m_lastPressTimeFC4) == 0xfc4, "m_lastPressTimeFC4");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
