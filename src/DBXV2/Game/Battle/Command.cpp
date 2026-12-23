#include "Game/Battle/Command.h"

#include <cmath>
#include <cstring>
#include "Afx/IFramework.h"
#include "Drv/Drv.h"
#include "Eva/EmCamera.h"
#include "Game/Common/FrameTiming.h"
#include "ao/System.h"

namespace XG {
namespace Drv {
namespace Pad {

// Minimal Drv::Pad::Input view for Command::vf04 D-pad trigger bits (+0x6c).
struct Input {
    unsigned char m_pad00[0x68];
    unsigned int m_buttons68;  // +0x68
    unsigned int m_trigger6c;  // +0x6c (0x1000/0x2000/0x4000/0x8000 = D-pad)
};

}  // namespace Pad
}  // namespace Drv

namespace Game {
namespace Battle {

// ============================================================================
// External views and globals used by Game/Battle/Command
// ============================================================================

struct CommandPadButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual int IsPressed();  // [3] +0x18
};

struct CommandPad {
    CommandPadButton* m_buttons00[25];  // +0x00..+0xc7
    unsigned char m_padC8[0x38];        // +0xc8..+0xff
    Eva::EmVector m_stick100;           // +0x100..+0x10f
    unsigned char m_pad110[0x20];       // +0x110..+0x12f
    unsigned int m_padPort130;          // +0x130
    unsigned int m_remapFlags134[21];   // +0x134..+0x187

    void Func1FBD50(int a);             // 0x1401fbd50
    void Func1FBDA0(int a);             // 0x1401fbda0
    void Func1FBDF0(int a);             // 0x1401fbdf0
    void Func1FBE50();                  // 0x1401fbe50
    void Func1FBF00(int a);             // 0x1401fbf00
    void Func1FBF80();                  // 0x1401fbf80
    void Func1FBF90(int a, float b);    // 0x1401fbf90
};
static_assert(offsetof(CommandPad, m_stick100) == 0x100, "m_stick100");
static_assert(offsetof(CommandPad, m_padPort130) == 0x130, "m_padPort130");
static_assert(offsetof(CommandPad, m_remapFlags134) == 0x134, "m_remapFlags134");

struct CommandControlConfig {
    int GetControlType();  // 0x1402f2460
};
extern CommandControlConfig* g_141568158;

struct CommandBattleManager {
    int IsGbbMode();       // 0x140086cb0 (xv2p_ProtectIsGbbMode)
};
extern CommandBattleManager* g_1415681c0;

struct CommandMobStatusHook {
    unsigned char m_pad00[0x214];
    int m_unk214;          // +0x214
};

struct CommandMobBody {
    virtual void vf00();
#define CMD_BODY_PAD(n) virtual void vf##n();
    CMD_BODY_PAD(01) CMD_BODY_PAD(02) CMD_BODY_PAD(03) CMD_BODY_PAD(04) CMD_BODY_PAD(05)
    CMD_BODY_PAD(06) CMD_BODY_PAD(07) CMD_BODY_PAD(08) CMD_BODY_PAD(09) CMD_BODY_PAD(10)
    CMD_BODY_PAD(11) CMD_BODY_PAD(12) CMD_BODY_PAD(13) CMD_BODY_PAD(14) CMD_BODY_PAD(15)
    CMD_BODY_PAD(16) CMD_BODY_PAD(17) CMD_BODY_PAD(18) CMD_BODY_PAD(19) CMD_BODY_PAD(20)
    CMD_BODY_PAD(21) CMD_BODY_PAD(22) CMD_BODY_PAD(23) CMD_BODY_PAD(24) CMD_BODY_PAD(25)
    CMD_BODY_PAD(26) CMD_BODY_PAD(27) CMD_BODY_PAD(28) CMD_BODY_PAD(29) CMD_BODY_PAD(30)
    CMD_BODY_PAD(31) CMD_BODY_PAD(32) CMD_BODY_PAD(33) CMD_BODY_PAD(34) CMD_BODY_PAD(35)
    CMD_BODY_PAD(36) CMD_BODY_PAD(37) CMD_BODY_PAD(38) CMD_BODY_PAD(39) CMD_BODY_PAD(40)
    CMD_BODY_PAD(41) CMD_BODY_PAD(42) CMD_BODY_PAD(43) CMD_BODY_PAD(44) CMD_BODY_PAD(45)
    CMD_BODY_PAD(46) CMD_BODY_PAD(47) CMD_BODY_PAD(48) CMD_BODY_PAD(49) CMD_BODY_PAD(50)
    CMD_BODY_PAD(51) CMD_BODY_PAD(52) CMD_BODY_PAD(53) CMD_BODY_PAD(54) CMD_BODY_PAD(55)
    CMD_BODY_PAD(56) CMD_BODY_PAD(57) CMD_BODY_PAD(58) CMD_BODY_PAD(59) CMD_BODY_PAD(60)
    CMD_BODY_PAD(61) CMD_BODY_PAD(62) CMD_BODY_PAD(63) CMD_BODY_PAD(64) CMD_BODY_PAD(65)
    CMD_BODY_PAD(66) CMD_BODY_PAD(67) CMD_BODY_PAD(68) CMD_BODY_PAD(69) CMD_BODY_PAD(70)
    CMD_BODY_PAD(71)
#undef CMD_BODY_PAD
    virtual void GetTransform(Eva::EmMatrix& out, unsigned int arg);  // [72] +0x240
};

struct CommandMobActionView {
    unsigned char m_pad00[0xb8];
    int m_actionIdB8;      // +0x0b8 (Mob +0x1288)
    unsigned char m_padBc[0x14];
    unsigned int m_frameD0;// +0x0d0 (Mob +0x12a0)
    unsigned char m_padD4[0x31c];
    int m_state3f0;        // +0x3f0 (Mob +0x15c0)

    unsigned int GetCurrentFrame();                        // 0x1400f4b80
    int HasCancelMask(unsigned int mask);                  // 0x1400f4db0
    int CheckCancelFlag(unsigned int mask, int frame);     // 0x1400f5730
};

class CommandMobView {
public:
    virtual ~CommandMobView();
#define CMD_MOB_PAD(n) virtual void vf##n();
    CMD_MOB_PAD(01) CMD_MOB_PAD(02) CMD_MOB_PAD(03) CMD_MOB_PAD(04) CMD_MOB_PAD(05)
    CMD_MOB_PAD(06) CMD_MOB_PAD(07) CMD_MOB_PAD(08) CMD_MOB_PAD(09) CMD_MOB_PAD(10)
    CMD_MOB_PAD(11) CMD_MOB_PAD(12) CMD_MOB_PAD(13) CMD_MOB_PAD(14) CMD_MOB_PAD(15)
    CMD_MOB_PAD(16) CMD_MOB_PAD(17) CMD_MOB_PAD(18) CMD_MOB_PAD(19) CMD_MOB_PAD(20)
    CMD_MOB_PAD(21) CMD_MOB_PAD(22) CMD_MOB_PAD(23) CMD_MOB_PAD(24) CMD_MOB_PAD(25)
    CMD_MOB_PAD(26) CMD_MOB_PAD(27) CMD_MOB_PAD(28) CMD_MOB_PAD(29) CMD_MOB_PAD(30)
    CMD_MOB_PAD(31)
    virtual int vf32(int arg);                             // [32] +0x100
    virtual int vf33(int arg);                             // [33] +0x108
    CMD_MOB_PAD(34) CMD_MOB_PAD(35) CMD_MOB_PAD(36) CMD_MOB_PAD(37) CMD_MOB_PAD(38)
    CMD_MOB_PAD(39) CMD_MOB_PAD(40) CMD_MOB_PAD(41) CMD_MOB_PAD(42) CMD_MOB_PAD(43)
    CMD_MOB_PAD(44) CMD_MOB_PAD(45) CMD_MOB_PAD(46) CMD_MOB_PAD(47) CMD_MOB_PAD(48)
    CMD_MOB_PAD(49) CMD_MOB_PAD(50) CMD_MOB_PAD(51) CMD_MOB_PAD(52) CMD_MOB_PAD(53)
    virtual Eva::EmCamera* GetCamera();                    // [54] +0x1b0
    CMD_MOB_PAD(55)
    virtual int CheckBcmMobCond(unsigned char cond);       // [56] +0x1c0
    virtual int CheckBcmResources(BcmFile* file, BcmEntry* resolved, int arg3, int arg4, int arg5);  // [57] +0x1c8
    virtual int CheckBcmActivatorState(unsigned int activatorState, BcmEntry* entry);  // [58] +0x1d0
#undef CMD_MOB_PAD

    int GetSkillType();           // 0x1400c87a0
    int GetControlKind();          // 0x1400c9340
    int IsSkillSealed(int slot);   // 0x1400cfa10
    int Func0CFFC0();              // 0x1400cffc0
    int Func0CFFD0();              // 0x1400cffd0
    int IsFlag0D02D0();            // 0x1400d02d0
    int CanUseUltSlot(int slot);   // 0x1400d0430
    int CanUseSkill(int slot);     // 0x1400d0990
    int Func120030();              // 0x140120030

    unsigned char m_pad08[0x38];
    int m_mode40;                         // +0x0040
    unsigned char m_pad44[0x10];
    unsigned int m_flags54;               // +0x0054
    unsigned int m_flags58;               // +0x0058
    unsigned char m_pad5c[0x04];
    unsigned int m_flags60;               // +0x0060
    unsigned char m_pad64[0x04];
    unsigned int m_flags68;               // +0x0068
    unsigned char m_pad6c[0x0c];
    unsigned int m_flags78;               // +0x0078
    unsigned char m_pad7c[0x40];
    int m_charaIdBC;                      // +0x00bc
    unsigned char m_padC0[0x4c];
    int m_unk10c;                         // +0x010c
    unsigned char m_pad110[0x3c8];
    CommandMobBody* m_body4d8;            // +0x04d8
    unsigned char m_pad4e0[0xcc0];
    CommandMobStatusHook* m_status11a0;   // +0x11a0
    unsigned char m_pad11a8[0x28];
    CommandMobActionView m_action11d0;    // +0x11d0..+0x15c3
    unsigned char m_pad15c4[0x834];
    unsigned int m_flags1df8;             // +0x1df8
    unsigned char m_pad1dfc[0x224];
    void* m_target2020;                   // +0x2020
    unsigned char m_pad2028[0x10c];
    unsigned int m_targetMode2134;        // +0x2134
};
static_assert(offsetof(CommandMobView, m_flags54) == 0x54, "m_flags54");
static_assert(offsetof(CommandMobView, m_flags78) == 0x78, "m_flags78");
static_assert(offsetof(CommandMobView, m_charaIdBC) == 0xbc, "m_charaIdBC");
static_assert(offsetof(CommandMobView, m_unk10c) == 0x10c, "m_unk10c");
static_assert(offsetof(CommandMobView, m_body4d8) == 0x4d8, "m_body4d8");
static_assert(offsetof(CommandMobView, m_status11a0) == 0x11a0, "m_status11a0");
static_assert(offsetof(CommandMobView, m_action11d0) == 0x11d0, "m_action11d0");
static_assert(offsetof(CommandMobView, m_flags1df8) == 0x1df8, "m_flags1df8");
static_assert(offsetof(CommandMobView, m_target2020) == 0x2020, "m_target2020");
static_assert(offsetof(CommandMobView, m_targetMode2134) == 0x2134, "m_targetMode2134");

// External helper functions.
int IsState120650(int state);                          // 0x140120650
void PatchBcmSkillOffsets(BcmEntry* entry, int base);  // 0x140195db0
int CharCodeToId(const char* code);                    // 0x140290000

// Global BCM timing/window configuration parameters.
extern int g_141581800;       // base input buffer window frames
extern int g_141581804;       // multi-button press tolerance window frames
extern int g_141581808;       // recent tap window frames
extern int g_14158180c;       // neutral-hold frames for directional flick
extern int g_141581810;       // double-tap ascend window frames
extern int g_141581814;       // max flick scan frames
extern int g_14157f99c[9];    // BAC base offset per equipped skill slot (0..8)

// Static lookup tables matching retail .rdata (0x140f89c10, 0x140f89c30, 0x140f89c58, 0x140f8a1d0).
static const unsigned int kHoldTrackButtons[8] = {
    0x00000000u, 0x00000001u, 0x00000002u, 0x00000004u,
    0x00000008u, 0x00000010u, 0x00000020u, 0x00400000u
};

static const int kSkillSlotPriority[9] = {
    4, 5, 6, 8, -1, 0, 1, 2, 3
};

static const unsigned int kSkillInputMasks[9] = {
    0x00000100u, 0x00000200u, 0x00000400u, 0x00000800u,
    0x00001000u, 0x00002000u, 0x00008000u, 0x00000004u,
    0x00004000u
};

struct PadBlockEntry {
    int m_padSlot;
    int m_buttonBit;
};

static const PadBlockEntry kPadBlockTable[21] = {
    {  0, 0x00000001 }, {  1, 0x00000002 }, {  2, 0x00000004 }, {  3, 0x00000010 },
    {  4, 0x00000020 }, {  5, 0x00000008 }, {  6, 0x00200000 }, {  7, 0x00000040 },
    {  8, 0x00400000 }, {  9, 0x00080000 }, { 10, 0x00100000 }, { 11, -1 },
    { 12, -1 },         { 13, -1 },         { 14, -1 },         { 15, -1 },
    { 20, -1 },         { -1, -1 },         { -1, -1 },         { 21, 0x00800000 },
    { 22, 0x01000000 }
};

static inline CommandMobView* AsMob(Mob* mob) {
    return reinterpret_cast<CommandMobView*>(mob);
}

static inline int CheckStandEdge(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) {
    Command::CheckStandEdgeFunc func;
    return cmd->CheckEdge(ringIdx, mask, ignoreDisabled, &func);
}

static inline int CheckReleaseEdge(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) {
    Command::CheckReleaseEdgeFunc func;
    return cmd->CheckEdge(ringIdx, mask, ignoreDisabled, &func);
}

// ============================================================================
// CheckEdgeFunc subclasses
// ============================================================================

int Command::CheckReleaseEdgeFunc::Check(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) {
    CheckReleaseEdgeFunc func;
    return cmd->CheckEdge(ringIdx, mask, ignoreDisabled, &func);
}

int Command::CheckStandEdgeFunc::Check(Command* cmd, int ringIdx, unsigned int mask, int ignoreDisabled) {
    CheckStandEdgeFunc func;
    return cmd->CheckEdge(ringIdx, mask, ignoreDisabled, &func);
}

int Command::CheckReleaseEdgeFunc::TestBits(unsigned int cur, unsigned int prev, unsigned int mask) {
    if ((cur & mask) == 0u && (prev & mask) == mask) {
        return 1;
    }
    return 0;
}

int Command::CheckStandEdgeFunc::TestBits(unsigned int cur, unsigned int prev, unsigned int mask) {
    if ((cur & mask) == mask && (prev & mask) == 0u) {
        return 1;
    }
    return 0;
}

// ============================================================================
// Command virtual methods & helpers
// ============================================================================

void Command::vf31() {
    EvaluateBcm();
    if (m_resultE10.m_bcmEntry10 != nullptr && static_cast<int>(m_resultE10.m_flags00) < 0) {
        m_bufferedResultEA0 = m_resultE10;
    }
}

int Command::vf32(int useAlt, int minFrame, int altFrame, int* outAltHit) {
    if (outAltHit != nullptr) {
        *outAltHit = 0;
    }
    if (m_holdCancelActiveDC0 != 0 || m_holdCancelUsedDBC == 0) {
        CommandMobView* mob = AsMob(m_mob08);
        if (mob != nullptr && minFrame != -1) {
            if (!mob->IsFlag0D02D0()) {
                if (m_curBcmNodeDA8 == nullptr || m_curTriggerMaskDB0 == 0u) {
                    goto fail;
                }
                if (!IsButtonHeld(m_ringHeadC20, m_curTriggerMaskDB0, m_mode14, -1)) {
                    m_holdCancelUsedDBC = 1;
                    goto fail;
                }
            }
            unsigned int curFrame = AsMob(m_mob08)->m_action11d0.m_frameD0;
            if (curFrame >= static_cast<unsigned int>(minFrame)) {
                if (useAlt != 0 && m_holdCancelUsedDBC != 0 && curFrame >= static_cast<unsigned int>(altFrame)) {
                    if (outAltHit != nullptr) {
                        *outAltHit = 1;
                    }
                    goto fail;
                }
                m_holdCancelUsedDBC = 1;
                m_holdCancelActiveDC0 = 1;
                return 1;
            }
        }
    }
fail:
    int active = m_holdCancelActiveDC0;
    if (active != 0) {
        m_holdCancelActiveDC0 = 0;
        active = 0;
    }
    return active;
}

void Command::SetControlEnabled(int enabled) {
    m_enabled10 = enabled;
    if (enabled == 0) {
        unsigned int savedDisabled = m_disabledSkillMaskDD0;
        ClearInputRing();
        m_disabledSkillMaskDD0 = savedDisabled;
    }
}

void Command::SetSkillSlotEnabled(int slotIndex, int enabled) {
    unsigned int mask = (slotIndex == -1) ? 0xffffffffu : (1u << slotIndex);
    if (enabled != 0) {
        m_disabledSkillMaskDD0 &= ~mask;
    } else {
        m_disabledSkillMaskDD0 |= mask;
    }
}

void Command::PadThunk1FBF90(int a, float b) { m_padD48->Func1FBF90(a, b); }
void Command::PadThunk1FBD50(int a) { m_padD48->Func1FBD50(a); }
void Command::PadThunk1FBDA0(int a) { m_padD48->Func1FBDA0(a); }
void Command::PadThunk1FBDF0(int a) { m_padD48->Func1FBDF0(a); }
void Command::PadThunk1FBE50() { m_padD48->Func1FBE50(); }
void Command::PadThunk1FBF00(int a) { m_padD48->Func1FBF00(a); }
void Command::PadThunk1FBF80() { m_padD48->Func1FBF80(); }

int Command::vf37(unsigned int cancelMask, int ignoreRoot) {
    CommandMobView* mob = AsMob(m_mob08);
    if (mob == nullptr || m_curBcmNodeDA8 == nullptr) {
        return 0;
    }
    int st = mob->m_action11d0.m_state3f0;
    if (static_cast<unsigned int>(st - 0x2b) <= 2u) {
        return 0;
    }
    int tr = mob->GetControlKind();
    if (tr == 1 || tr == 3) {
        CommandMobStatusHook* hook = AsMob(m_mob08)->m_status11a0;
        if (hook != nullptr && hook->m_unk214 != 0) {
            int state = AsMob(m_mob08)->m_action11d0.m_state3f0;
            bool skip = false;
            switch (state) {
                case 0x2e:
                case 0x34:
                case 0x41:
                case 0x4f:
                    skip = true;
                    break;
                default:
                    break;
            }
            if (!skip) {
                if (state == 0x12) {
                    int v = AsMob(m_mob08)->Func120030();
                    if (v == 0x1b8 || v == 0x1b9 || v == 0x1bd || v == 0x1be) {
                        skip = true;
                    }
                }
                if (!skip && (cancelMask & 0xc0004u) == 0u) {
                    return 1;
                }
            }
        }
    }

    int frame = static_cast<short>(AsMob(m_mob08)->m_action11d0.GetCurrentFrame() >> 16);
    if (!AsMob(m_mob08)->m_action11d0.CheckCancelFlag(8u, frame) &&
        ignoreRoot == 0 && (cancelMask & 0x781u) != 0u) {
        if (m_baseBcmD50->GetRootEntry() == m_curBcmNodeDA8) {
            return 1;
        }
    }

    CommandMobView* mob2 = AsMob(m_mob08);
    if ((mob2->m_flags54 & 0x100u) != 0u) {
        if (mob2->m_action11d0.m_state3f0 == 9) {
            return 0;
        }
        const unsigned int allCategories[16] = {
            0x00000001u, 0x00000002u, 0x00000008u, 0x00000080u,
            0x00000100u, 0x00000200u, 0x00000400u, 0x00000800u,
            0x00001000u, 0x00002000u, 0x00004000u, 0x00008000u,
            0x00010000u, 0x00020000u, 0x00100000u, 0x00200000u
        };
        if (cancelMask == 1u) {
            if (!mob2->m_action11d0.CheckCancelFlag(4u, frame)) {
                return 0;
            }
            if (AsMob(m_mob08)->m_action11d0.CheckCancelFlag(0x40000u, frame)) {
                return 0;
            }
            for (unsigned int i = 0; i < 16u; ++i) {
                if (AsMob(m_mob08)->m_action11d0.CheckCancelFlag(allCategories[i], frame)) {
                    return 1;
                }
            }
            return 0;
        } else if (cancelMask == 4u) {
            for (unsigned int i = 0; i < 16u; ++i) {
                if (AsMob(m_mob08)->m_action11d0.CheckCancelFlag(allCategories[i], frame)) {
                    return 1;
                }
            }
            return 0;
        } else if (cancelMask == 0x4000u) {
            if (mob2->m_action11d0.CheckCancelFlag(0x80000u, frame)) {
                return 0;
            }
            for (unsigned int i = 0; i < 16u; ++i) {
                if (AsMob(m_mob08)->m_action11d0.CheckCancelFlag(allCategories[i], frame)) {
                    return 1;
                }
            }
            return 0;
        }
        return 0;
    }

    if ((mob2->m_flags60 & 0x100000u) != 0u) {
        if (mob2->m_action11d0.CheckCancelFlag(0x40000u, frame)) {
            return 0;
        }
    }
    if (AsMob(m_mob08)->m_action11d0.HasCancelMask(cancelMask) > 0) {
        if (AsMob(m_mob08)->m_action11d0.CheckCancelFlag(cancelMask, frame)) {
            return 1;
        }
    }
    return 0;
}

int Command::vf20() { return IsButtonHeld(m_ringHeadC20, BCM_BTN_BOOST, 0, -1); }

int Command::vf19() {
    int idx = m_ringHeadC20;
    int win = GetInputBufferWindow();
    for (int i = 0; i < win; ++i) {
        if (CheckStandEdge(this, idx, BCM_BTN_BOOST, 0)) {
            return 1;
        }
        idx = (idx - 1) & 0x3f;
    }
    return 0;
}

int Command::vf12() { return IsButtonHeld(m_ringHeadC20, BCM_BTN_KIBLAST, 0, -1); }

int Command::vf11() {
    return CheckReleaseEdge(this, m_ringHeadC20, BCM_BTN_KIBLAST, 0) != 0;
}

int Command::vf10() {
    return CheckStandEdge(this, m_ringHeadC20, BCM_BTN_KIBLAST, 0) != 0;
}

int Command::vf21() {
    int idx = m_ringHeadC20;
    int win = GetInputBufferWindow();
    for (int i = 0; i < win; ++i) {
        if (CheckStandEdge(this, idx, BCM_BTN_ASCEND, 0)) return 1;
        if (CheckStandEdge(this, idx, BCM_BTN_KIBLAST, 0)) return 1;
        if (CheckStandEdge(this, idx, BCM_BTN_LIGHT, 0)) return 1;
        if (CheckStandEdge(this, idx, BCM_BTN_HEAVY, 0)) return 1;
        idx = (idx - 1) & 0x3f;
    }
    return 0;
}

int Command::vf22() {
    return CheckReleaseEdge(this, m_ringHeadC20, BCM_BTN_DASH, 0) != 0;
}

int Command::vf17() {
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_DESCEND, 1, -1)) {
        return 1;
    }
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_GUARD, 1, -1) &&
        IsButtonHeld(m_ringHeadC20, BCM_BTN_ASCEND, 1, -1)) {
        return 1;
    }
    return 0;
}

int Command::vf16() {
    if (CheckStandEdge(this, m_ringHeadC20, BCM_BTN_DESCEND, 0)) {
        return 1;
    }
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_GUARD, 1, -1) &&
        IsButtonHeld(m_ringHeadC20, BCM_BTN_ASCEND, 1, -1)) {
        return 1;
    }
    int idx = m_ringHeadC20;
    if (!CheckStandEdge(this, idx, BCM_BTN_ASCEND, 0)) {
        return 0;
    }
    idx = (idx - 1) & 0x3f;
    int win = GetTimeWindowFrames(g_141581810);
    for (int i = 0; i < win; ++i) {
        if (CheckStandEdge(this, idx, BCM_BTN_ASCEND, 1)) {
            return 1;
        }
        idx = (idx - 1) & 0x3f;
    }
    return 0;
}

int Command::vf23() {
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_GUARD, 1, -1)) {
        if (CheckStandEdge(this, m_ringHeadC20, BCM_BTN_LIGHT, 1)) {
            return 1;
        }
    }
    return 0;
}

int Command::vf09() { return IsButtonHeld(m_ringHeadC20, BCM_BTN_GUARD, 0, -1); }

int Command::vf08() {
    return CheckStandEdge(this, m_ringHeadC20, BCM_BTN_GUARD, 0) != 0;
}

int Command::vf15() { return IsButtonHeld(m_ringHeadC20, BCM_BTN_ASCEND, 1, -1); }

int Command::vf14() {
    return CheckStandEdge(this, m_ringHeadC20, BCM_BTN_ASCEND, 0) != 0;
}

int Command::vf29(float threshold) {
    return threshold <= m_stickTiltD40;
}

int Command::vf30(float threshold) {
    if (threshold <= m_stickTiltD40 && threshold > m_prevStickTiltD44) {
        return 1;
    }
    return 0;
}

int Command::vf33(int minFrame) {
    if (m_curBcmNodeDA8 == nullptr || m_holdLoopEndedDC4 != 0) {
        return 0;
    }
    if (AsMob(m_mob08)->IsFlag0D02D0()) {
        return 1;
    }
    if (minFrame == -1) {
        return 0;
    }
    if (AsMob(m_mob08)->m_action11d0.GetCurrentFrame() < static_cast<unsigned int>(minFrame)) {
        return 1;
    }
    int mode = static_cast<short>(m_curBcmNodeDA8->m_loopMode0e);
    if (mode == 2) {
        if (!IsButtonHeld(m_ringHeadC20, m_curTriggerMaskDB0, 0, -1)) {
            m_holdLoopEndedDC4 = 1;
        }
    } else if (mode == 3) {
        if (!CheckButtonsTappedWithin(g_141581808, m_curTriggerMaskDB0)) {
            m_holdLoopEndedDC4 = 1;
        }
    } else if (mode == 6) {
        if (!CheckBcmDirection(m_curBcmNodeDA8, m_ringHeadC20)) {
            m_holdLoopEndedDC4 = 1;
        }
        if (!IsButtonHeld(m_ringHeadC20, m_curTriggerMaskDB0, 0, -1)) {
            m_holdLoopEndedDC4 = 1;
        }
    }
    if (m_holdLoopEndedDC4 != 0) {
        return 0;
    }
    m_holdLoopFramesDC8 += Common::GetFrameDelta() * Common::GetNominalFrameRate();
    if (m_maxLoopFramesDCC > 0 && m_holdLoopFramesDC8 > static_cast<float>(m_maxLoopFramesDCC)) {
        m_holdLoopEndedDC4 = 1;
    } else {
        BcmEntry* node = m_curBcmNodeDA8;
        unsigned int flags = node->m_activatorConditions18;
        if ((flags & (1u << 13)) != 0u) {
            if (AsMob(m_mob08)->vf32(-1)) {
                m_holdLoopEndedDC4 = 1;
            }
        } else if ((flags & (1u << 15)) != 0u) {
            if (AsMob(m_mob08)->Func0CFFC0()) {
                m_holdLoopEndedDC4 = 1;
            }
        } else if ((flags & (1u << 14)) != 0u) {
            if (AsMob(m_mob08)->Func0CFFD0()) {
                m_holdLoopEndedDC4 = 1;
            }
        } else if ((node->m_extraFlags68 & 0x40u) != 0u) {
            if (AsMob(m_mob08)->Func0CFFD0() && AsMob(m_mob08)->vf33(-1)) {
                m_holdLoopEndedDC4 = 1;
            }
        }
    }
    return (m_holdLoopEndedDC4 == 0) ? 1 : 0;
}

int Command::vf34() {
    if (m_curBcmNodeDA8 != nullptr && m_curBcmNodeDA8->m_loopMode0e == 5u) {
        if (CheckButtonsTappedWithin(g_141581808, m_curTriggerMaskDB0)) {
            return 1;
        }
    }
    return 0;
}

int Command::vf06(unsigned int mask) {
    return IsButtonHeld(m_ringHeadC20, mask, 0, -1);
}

int Command::vf07(unsigned int mask) {
    CheckReleaseEdgeFunc func;
    return CheckEdge(m_ringHeadC20, mask, 0, &func);
}

int Command::vf05(unsigned int mask) {
    CheckStandEdgeFunc func;
    return CheckEdge(m_ringHeadC20, mask, 0, &func);
}

int Command::vf13() {
    int idx = m_ringHeadC20;
    int mode = AsMob(m_mob08)->m_mode40;
    if (mode != 0 && mode != 3) {
        if (CheckStandEdge(this, idx, BCM_BTN_GUARD, 0)) {
            return 1;
        }
        return 0;
    }
    int win = GetInputBufferWindow();
    for (int i = 0; i < win; ++i) {
        if (CheckStandEdge(this, idx, BCM_BTN_GUARD, 0)) {
            return 1;
        }
        idx = (idx - 1) & 0x3f;
    }
    return 0;
}

int Command::vf18() {
    int idx = m_ringHeadC20;
    if (!CheckStandEdge(this, idx, BCM_BTN_ASCEND, 0)) {
        return 0;
    }
    idx = (idx - 1) & 0x3f;
    int win = GetTimeWindowFrames(g_141581810);
    for (int i = 0; i < win; ++i) {
        if (CheckStandEdge(this, idx, BCM_BTN_ASCEND, 1)) {
            return 1;
        }
        idx = (idx - 1) & 0x3f;
    }
    return 0;
}

int Command::vf25() {
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_SWITCH_TARGET, 0, -1)) {
        return 0;
    }
    return CheckStandEdge(this, m_ringHeadC20, BCM_BTN_LOCK_ON, 0) != 0;
}

int Command::vf27() { return IsButtonHeld(m_ringHeadC20, BCM_BTN_LOCK_ON, 0, -1); }

int Command::vf26() {
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_LOCK_ON, 0, -1)) {
        return 0;
    }
    return CheckStandEdge(this, m_ringHeadC20, BCM_BTN_SWITCH_TARGET, 0) != 0;
}

int Command::vf28() { return IsButtonHeld(m_ringHeadC20, BCM_BTN_SWITCH_TARGET, 0, -1); }

int Command::vf24() {
    if (IsButtonHeld(m_ringHeadC20, BCM_BTN_GUARD, 0, -1) &&
        IsButtonHeld(m_ringHeadC20, BCM_BTN_SWITCH_TARGET, 0, -1)) {
        return 1;
    }
    return 0;
}

int Command::GetMultiButtonWindow() { return g_141581804; }
float Command::GetStickTilt() const { return m_stickTiltD40; }
float Command::vf35() { return m_mashMeterDF4; }

int Command::GetHoldFrames(unsigned int buttonMask) {
    return static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(buttonMask)]);
}

int Command::IsAnyFaceButtonTappedRecently() {
    if (CheckButtonsTappedWithin(g_141581808, BCM_BTN_LIGHT) ||
        CheckButtonsTappedWithin(g_141581808, BCM_BTN_HEAVY) ||
        CheckButtonsTappedWithin(g_141581808, BCM_BTN_KIBLAST) ||
        CheckButtonsTappedWithin(g_141581808, BCM_BTN_JUMP)) {
        return 1;
    }
    return 0;
}

int Command::IsResultTerminal(const CommandResult* result) {
    BcmEntry* entry = result->m_bcmEntry10;
    if (entry == nullptr) {
        return 0;
    }
    BcmFile* file = result->m_bcmFile08;
    BcmEntry* loop = (file != nullptr) ? file->ResolveOffset(entry->m_loopOffset38) : nullptr;
    return loop == nullptr;
}

void Command::vf04() {
    unsigned int bit = 1u;
    for (int i = 0; i < 32; ++i) {
        if (CheckStandEdge(this, m_ringHeadC20, bit, 0)) {
            m_lastPressTimeFC4[i] = Afx::IFramework::GetInstance()->DoGetTimer()->GetTotalTime();
        }
        bit <<= 1;
    }

    AdvanceInputRing();

    m_mashMeterDF4 = 0.0f;
    if (m_overridePendingDF8 != 0) {
        vf39(m_overrideButtonsDFC, m_overrideDirE00);
        vf40(m_overrideStickXE04, m_overrideStickYE08);
        m_overridePendingDF8 = 0;
    }

    if (m_mode14 == 0) {
        if (CheckStandEdge(this, m_ringHeadC20, BCM_BTN_LIGHT, 0)) {
            m_mashMeterDF4 += 1.0f;
        }
        if (CheckStandEdge(this, m_ringHeadC20, BCM_BTN_HEAVY, 0)) {
            m_mashMeterDF4 += 1.0f;
        }
        if (CheckStandEdge(this, m_ringHeadC20, BCM_BTN_KIBLAST, 0)) {
            m_mashMeterDF4 += 1.0f;
        }
        if (CheckStandEdge(this, m_ringHeadC20, BCM_BTN_JUMP, 0)) {
            m_mashMeterDF4 += 1.0f;
        }

        if (m_inputMode18 != 0 || m_enabled10 != 0) {
            CommandPad* pad = m_padD48;
            if ((Drv::Pad::GetInput(pad->m_padPort130).m_trigger6c & 0x1000u) != 0u) {
                m_mashMeterDF4 += 1.0f;
            }
            if ((Drv::Pad::GetInput(pad->m_padPort130).m_trigger6c & 0x2000u) != 0u) {
                m_mashMeterDF4 += 1.0f;
            }
            if ((Drv::Pad::GetInput(pad->m_padPort130).m_trigger6c & 0x4000u) != 0u) {
                m_mashMeterDF4 += 1.0f;
            }
            if ((Drv::Pad::GetInput(pad->m_padPort130).m_trigger6c & 0x8000u) != 0u) {
                m_mashMeterDF4 += 1.0f;
            }
        }

        float scaled = m_mashMeterDF4 * (1.0f / 7.0f);
        if (scaled < 0.0f) {
            scaled = 0.0f;
        } else if (scaled > 1.0f) {
            scaled = 1.0f;
        }
        m_mashMeterDF4 = scaled;
    }
}

void Command::vf02() {
    if (m_inputMode18 == 0 && m_enabled10 == 0) {
        return;
    }
    m_moveStickD30 = m_padD48->m_stick100;
    m_prevStickTiltD44 = m_stickTiltD40;
    if (m_inputMode18 != 0) {
        return;
    }
    int tr = AsMob(m_mob08)->GetControlKind();
    if ((tr == 1 || tr == 3) && m_mode14 == 0) {
        m_mode14 = 1;
        return;
    }
    int tr2 = AsMob(m_mob08)->GetControlKind();
    if ((tr2 == 0 || tr2 == 2) && m_mode14 != 0) {
        m_mode14 = 0;
    }
}

void Command::ClearHoldCancelState() {
    m_holdCancelUsedDBC = 0;
    m_holdCancelActiveDC0 = 0;
}

void Command::ClearInputRing() {
    std::memset(m_ring20, 0, sizeof(m_ring20));
    m_ringHeadC20 = 0;
    m_ringNextC24 = 0;
    m_consumedRingIdxC28 = -1;
    std::memset(m_ringTimesC2c, 0, sizeof(m_ringTimesC2c));
    m_moveStickD30 = Eva::EmMathConst::vZero;
    m_stickTiltD40 = 0.0f;
    m_prevStickTiltD44 = 0.0f;
    m_hasInjectedInputF34 = 0;
    m_aiInjectedF38 = 0;
}

void Command::ResetBcmState() {
    BcmFile* base = m_baseBcmD50;
    if (base != nullptr) {
        m_curBcmFileDA0 = base;
        m_curBcmNodeDA8 = base->GetRootEntry();
    } else {
        m_curBcmFileDA0 = nullptr;
        m_curBcmNodeDA8 = nullptr;
    }
    m_curTriggerMaskDB0 = 0u;
    m_curSkillSlotDB4 = -1;
    m_sinceCommitFramesDB8 = 0.0f;
    m_holdCancelUsedDBC = 0;
    m_holdCancelActiveDC0 = 0;
    m_holdLoopEndedDC4 = 0;
    std::memset(&m_resultE10, 0, sizeof(m_resultE10) + sizeof(m_bufferedResultEA0));
}

void Command::vf01() {
    m_enabled10 = 0;
    ClearInputRing();
    ResetBcmState();
    m_holdLoopFramesDC8 = 0.0f;
    m_maxLoopFramesDCC = 0;
    m_disabledSkillMaskDD0 = 0u;
    for (int i = 0; i < 8; ++i) {
        m_holdDurationsDD4[i] = 0.0f;
    }
    m_mashMeterDF4 = 0.0f;
    m_activeCancelMaskF30 = 0u;
    m_hasInjectedInputF34 = 0;
    m_aiInjectedF38 = 0;
    m_activeHoldBtnF3C = 0u;
    m_activeHoldSlotF40 = -1;
    m_holdLockActiveF44 = 0;
    m_holdAllowedF48 = 0;
    m_overridePendingDF8 = 0;
    m_overrideButtonsDFC = 0u;
    m_overrideDirE00 = 0u;
    m_overrideStickXE04 = 0.0f;
    m_overrideStickYE08 = 0.0f;
    m_vecF50 = Eva::EmMathConst::vZero;
    m_vecF70 = Eva::EmMathConst::vZero;
    m_vecF60 = Eva::EmMathConst::vZero;
    m_vecF80 = Eva::EmMathConst::vZero;
    for (int i = 0; i < 12; ++i) {
        m_extraF90[i] = 0;
    }
    m_forcedCmdFC0 = -1;
    for (int i = 0; i < 32; ++i) {
        m_lastPressTimeFC4[i] = 0.0f;
    }
}

void Command::SetBaseBcm(BcmFile* file) { m_baseBcmD50 = file; }
void Command::SetForcedCommand(int index) { m_forcedCmdFC0 = index; }

void Command::vf38(unsigned int buttons) {
    CommandInputFrame frame;
    frame.m_buttons00 = buttons;
    frame.m_dirFlags04 = 0u;
    frame.m_stick10 = Eva::EmMathConst::vZero;
    frame.m_hitstopOrGuard20 = 0;
    frame.m_unk24 = 0;
    m_ring20[m_ringNextC24] = frame;
    m_ringHeadC20 = m_ringNextC24;
    m_ringNextC24 = (m_ringNextC24 + 1) & 0x3f;
    m_hasInjectedInputF34 = 1;
    m_aiInjectedF38 = 1;
}

void Command::vf39(unsigned int buttons, unsigned int dirFlags) {
    CommandInputFrame frame;
    frame.m_buttons00 = buttons;
    frame.m_dirFlags04 = dirFlags;
    frame.m_stick10 = Eva::EmMathConst::vZero;
    frame.m_hitstopOrGuard20 = 0;
    frame.m_unk24 = 0;
    m_ring20[m_ringNextC24] = frame;
    m_ringHeadC20 = m_ringNextC24;
    m_ringNextC24 = (m_ringNextC24 + 1) & 0x3f;
    m_hasInjectedInputF34 = 1;
    m_aiInjectedF38 = 1;
}

void Command::vf41(unsigned int buttons, unsigned int dirFlags, float stickX, float stickY) {
    if (m_overridePendingDF8 == 0) {
        m_overrideStickYE08 = stickY;
        m_overrideStickXE04 = stickX;
        m_overridePendingDF8 = 1;
        m_overrideButtonsDFC = buttons;
        m_overrideDirE00 = dirFlags;
    }
}

void Command::vf40(float stickX, float stickY) {
    Eva::EmVector v;
    v.x = stickX;
    v.y = 0.0f;
    v.z = stickY;
    v.w = 0.0f;
    m_padD48->m_stick100 = v;
    Eva::EmVector& stick = m_padD48->m_stick100;
    float lenSq = stick.y * stick.y + stick.x * stick.x + stick.z * stick.z;
    if (lenSq > 1.0f) {
        float len = std::sqrt(lenSq);
        if (len != 0.0f) {
            float inv = 1.0f / len;
            stick.v = _mm_mul_ps(_mm_set1_ps(inv), stick.v);
        }
    }
}

void Command::ForceBcmEntry(int entryIndex, int skillSlot) {
    BcmFile* file = (skillSlot == -1) ? m_baseBcmD50 : m_skillBcmD58[skillSlot];
    if (file == nullptr) {
        return;
    }
    if (entryIndex >= 0 && entryIndex < file->m_entryCount08 && file->GetRootEntry() != nullptr) {
        std::memset(&m_bufferedResultEA0, 0, sizeof(m_bufferedResultEA0));
        m_bufferedResultEA0.m_flags00 = 0x80000000u;
        m_bufferedResultEA0.m_bcmFile08 = file;
        BcmEntry* entry = file->GetRootEntry() + entryIndex;
        m_bufferedResultEA0.m_bcmEntry10 = entry;
        m_bufferedResultEA0.m_resolvedEntry20 = *entry;
    }
    if (skillSlot != -1) {
        PatchBcmSkillOffsets(&m_bufferedResultEA0.m_resolvedEntry20, g_14157f99c[skillSlot]);
        m_bufferedResultEA0.m_resolvedEntry20.m_buttonMask08 = kSkillInputMasks[skillSlot];
        m_bufferedResultEA0.m_flags00 |= static_cast<unsigned int>((skillSlot + 1) << 8);
        m_curBcmFileDA0 = m_bufferedResultEA0.m_bcmFile08;
        m_curBcmNodeDA8 = m_bufferedResultEA0.m_bcmEntry10;
        m_curTriggerMaskDB0 = m_bufferedResultEA0.m_resolvedEntry20.m_buttonMask08;
    }
}

void Command::ForceBcmEntryIfAllowed(int entryIndex, int skillSlot) {
    if (!AsMob(m_mob08)->IsFlag0D02D0()) {
        return;
    }
    ForceBcmEntry(entryIndex, skillSlot);
}

void Command::vf36(float value) {
    if (value < 0.0f) {
        m_mashMeterDF4 = 0.0f;
    } else {
        m_mashMeterDF4 = (value < 1.0f) ? value : 1.0f;
    }
}

void Command::vf03() {
    if (ao::System::GetInstance()->IsSystemUiActive()) {
        if (m_inputMode18 != 0 || m_enabled10 != 0) {
            CommandInputFrame& cur = m_ring20[m_ringNextC24];
            cur.m_buttons00 = 0u;
            cur.m_dirFlags04 = 0u;
            cur.m_stick10 = Eva::EmMathConst::vZero;
            cur.m_hitstopOrGuard20 = 0;
            cur.m_unk24 = 0;
            m_stickTiltD40 = 0.0f;
        }
        return;
    }
    if (m_inputMode18 == 0 && m_enabled10 == 0) {
        return;
    }

    CommandInputFrame& cur = m_ring20[m_ringNextC24];
    cur.m_buttons00 = 0u;
    cur.m_dirFlags04 = 0u;
    cur.m_stick10 = Eva::EmMathConst::vZero;
    cur.m_hitstopOrGuard20 = 0;
    cur.m_unk24 = 0;

    CommandPad* pad = m_padD48;
    if (m_mode14 != 0) {
        const Eva::EmVector& st = pad->m_stick100;
        m_stickTiltD40 = st.y * st.y + st.x * st.x + st.z * st.z;
        return;
    }

    cur.m_stick10 = pad->m_stick100;
    {
        const Eva::EmVector& st = pad->m_stick100;
        m_stickTiltD40 = st.y * st.y + st.x * st.x + st.z * st.z;
    }

    for (int i = 0; i < 25; ++i) {
        if (pad->m_buttons00[i] == nullptr) {
            return;
        }
    }

    if (pad->m_buttons00[0]->IsPressed())  cur.m_buttons00 |= BCM_BTN_LIGHT;
    if (pad->m_buttons00[1]->IsPressed())  cur.m_buttons00 |= BCM_BTN_HEAVY;
    if (pad->m_buttons00[2]->IsPressed())  cur.m_buttons00 |= BCM_BTN_KIBLAST;
    if (pad->m_buttons00[3]->IsPressed())  cur.m_buttons00 |= BCM_BTN_SKILL_MOD;
    if (pad->m_buttons00[4]->IsPressed())  cur.m_buttons00 |= BCM_BTN_BOOST;
    if (pad->m_buttons00[5]->IsPressed())  cur.m_buttons00 |= BCM_BTN_JUMP;
    if (pad->m_buttons00[6]->IsPressed())  cur.m_buttons00 |= BCM_BTN_DESCEND;
    if (pad->m_buttons00[7]->IsPressed())  cur.m_buttons00 |= BCM_BTN_GUARD;
    if (pad->m_buttons00[8]->IsPressed())  cur.m_buttons00 |= BCM_BTN_DASH;
    if (pad->m_buttons00[9]->IsPressed())  cur.m_buttons00 |= BCM_BTN_LOCK_ON;
    if (pad->m_buttons00[10]->IsPressed()) cur.m_buttons00 |= BCM_BTN_SWITCH_TARGET;
    if (pad->m_buttons00[21]->IsPressed()) cur.m_buttons00 |= BCM_BTN_ASCEND;
    if (pad->m_buttons00[22]->IsPressed()) cur.m_buttons00 |= BCM_BTN_ULT_MOD;

    if (m_stickTiltD40 > 0.6f) {
        float dirZ = 0.0f;
        float dirX = 0.0f;
        if (pad->m_buttons00[16]->IsPressed()) dirZ = 1.0f;
        if (pad->m_buttons00[17]->IsPressed()) dirZ = -1.0f;
        if (pad->m_buttons00[18]->IsPressed()) dirX = 1.0f;
        if (pad->m_buttons00[19]->IsPressed()) dirX = -1.0f;

        Eva::EmVector stickDir;
        stickDir.x = dirX;
        stickDir.y = 0.0f;
        stickDir.z = dirZ;
        stickDir.w = 0.0f;
        float len = std::sqrt(dirZ * dirZ + dirX * dirX);
        if (len != 0.0f) {
            float inv = 1.0f / len;
            stickDir.v = _mm_mul_ps(stickDir.v, _mm_set1_ps(inv));
            dirX = stickDir.x;
            dirZ = stickDir.z;
        }

        if (dirZ > 0.5f)  cur.m_dirFlags04 |= BCM_DIR_CAM_UP;
        if (dirZ < -0.5f) cur.m_dirFlags04 |= BCM_DIR_CAM_DOWN;
        if (dirX < -0.5f) cur.m_dirFlags04 |= BCM_DIR_CAM_LEFT;
        if (dirX > 0.5f)  cur.m_dirFlags04 |= BCM_DIR_CAM_RIGHT;

        Eva::EmCamera* cam = AsMob(m_mob08)->GetCamera();
        if (cam != nullptr) {
            const Eva::EmMatrix& view = cam->GetViewMatrix();
            __m128 worldDir = _mm_add_ps(
                _mm_add_ps(
                    _mm_add_ps(_mm_mul_ps(_mm_set1_ps(stickDir.y), view.Row(1).v),
                               _mm_mul_ps(_mm_set1_ps(dirX), view.Row(0).v)),
                    _mm_mul_ps(_mm_set1_ps(dirZ), view.Row(2).v)),
                Eva::EmMathConst::vW.v);

            Eva::EmMatrix charaMat;
            AsMob(m_mob08)->m_body4d8->GetTransform(charaMat, 0u);
            __m128 wx = _mm_shuffle_ps(worldDir, worldDir, 0x00);
            __m128 wz = _mm_shuffle_ps(worldDir, worldDir, 0xaa);
            __m128 localDir = _mm_add_ps(
                _mm_add_ps(
                    _mm_add_ps(_mm_mul_ps(wx, charaMat.Row(0).v),
                               _mm_mul_ps(_mm_setzero_ps(), charaMat.Row(1).v)),
                    _mm_mul_ps(_mm_shuffle_ps(wz, wz, 0x00), charaMat.Row(2).v)),
                Eva::EmMathConst::vW.v);

            Eva::EmVector lv;
            lv.v = localDir;
            float llen = std::sqrt(lv.y * lv.y + lv.x * lv.x + lv.z * lv.z);
            if (llen != 0.0f) {
                float inv = 1.0f / llen;
                lv.v = _mm_mul_ps(_mm_set1_ps(inv), localDir);
                dirX = lv.x;
                dirZ = lv.z;
            }
        }

        if (dirZ < -0.5f) cur.m_dirFlags04 |= BCM_DIR_CHARA_FWD;
        if (dirZ > 0.5f)  cur.m_dirFlags04 |= BCM_DIR_CHARA_BACK;
        if (dirX < -0.5f) cur.m_dirFlags04 |= BCM_DIR_CHARA_LEFT;
        if (dirX > 0.5f)  cur.m_dirFlags04 |= BCM_DIR_CHARA_RIGHT;

        if ((cur.m_dirFlags04 & 0x0fu) != 0u) {
            int scanIdx = (m_ringNextC24 - 1) & 0x3f;
            for (int i = 0; i < g_141581814; ++i) {
                if ((m_ring20[scanIdx].m_dirFlags04 & 0x0fu) == 0u) {
                    break;
                }
                scanIdx = (scanIdx - 1) & 0x3f;
            }
            bool hadNeutral = true;
            for (int i = 0; i < g_14158180c; ++i) {
                if ((m_ring20[scanIdx].m_dirFlags04 & 0x0fu) != 0u) {
                    hadNeutral = false;
                    break;
                }
                scanIdx = (scanIdx - 1) & 0x3f;
            }
            if (hadNeutral) {
                cur.m_dirFlags04 |= BCM_DIR_FLICK;
            }
        }
    }

    CommandMobView* mob = AsMob(m_mob08);
    cur.m_hitstopOrGuard20 = (mob->m_flags54 >> 13) & 1;
    if (mob->m_action11d0.m_actionIdB8 == 0xcc) {
        cur.m_hitstopOrGuard20 = 1;
    }

    if ((AsMob(m_mob08)->m_flags78 & 0x80u) != 0u) {
        for (int i = 0; i < 21; ++i) {
            unsigned int rf = pad->m_remapFlags134[i];
            if (rf == 0x10000u || rf == 0x20000u || rf == 0x40000u || rf == 0x80000u) {
                if (pad->m_buttons00[kPadBlockTable[i].m_padSlot]->IsPressed()) {
                    if (kPadBlockTable[i].m_buttonBit > 0) {
                        cur.m_buttons00 &= ~static_cast<unsigned int>(kPadBlockTable[i].m_buttonBit);
                    }
                }
            }
        }
    }

    cur.m_unk24 = 0;
}

// ============================================================================
// Core BCM tree evaluator & matching helpers (0x1401f8800..0x1401fb1bf)
// ============================================================================

void Command::EvaluateBcm() {
    std::memset(&m_resultE10, 0, sizeof(m_resultE10));
    if ((AsMob(m_mob08)->m_flags78 & 0x20u) != 0u || m_curBcmFileDA0 == nullptr || m_curBcmNodeDA8 == nullptr) {
        return;
    }

    for (int i = 0; i < 8; ++i) {
        unsigned int btn = kHoldTrackButtons[i];
        if (CheckStandEdge(this, m_ringHeadC20, btn, 0)) {
            m_holdDurationsDD4[i] = 1.0f;
        } else if (m_holdDurationsDD4[i] > 0.0f) {
            if (IsButtonHeld(m_ringHeadC20, btn, 0, -1)) {
                m_holdDurationsDD4[i] += Common::GetFrameDelta() * Common::GetNominalFrameRate();
            }
        }
    }

    if (m_activeHoldBtnF3C != 0u) {
        if (!IsButtonHeld(m_ringHeadC20, m_activeHoldBtnF3C, m_aiInjectedF38, m_activeHoldSlotF40)) {
            m_holdDurationsDD4[GetHoldSlotIndex(m_activeHoldBtnF3C)] = 0.0f;
            m_activeHoldBtnF3C = 0u;
            m_activeHoldSlotF40 = -1;
            m_holdLockActiveF44 = 0;
            m_holdAllowedF48 = 0;
            ClearInputRing();
            return;
        }
    }

    unsigned int activeMask = 0u;
    if (vf37(0x00000001u, 0)) activeMask |= 0x00000001u;
    if (vf37(0x00000004u, 0)) activeMask |= 0x00000004u;
    if (vf37(0x00000080u, 0)) activeMask |= 0x00000080u;
    if (vf37(0x00000100u, 0)) activeMask |= 0x00000100u;
    if (vf37(0x00000200u, 0)) activeMask |= 0x00000200u;
    if (vf37(0x00000400u, 0)) activeMask |= 0x00000400u;
    if (vf37(0x00000800u, 0)) activeMask |= 0x00000800u;
    if (vf37(0x00001000u, 0)) activeMask |= 0x00001000u;
    if (vf37(0x00010000u, 0)) activeMask |= 0x00010000u;
    if (vf37(0x00020000u, 0)) activeMask |= 0x00020000u;
    if (vf37(0x00200000u, 0)) activeMask |= 0x00200000u;
    m_activeCancelMaskF30 = activeMask;

    bool chainOnly = (activeMask & 0x4u) != 0u;

    // Pass 1: priority chain/continuation search at current frame.
    for (int pass = 0; pass < 2; ++pass) {
        if (m_curBcmFileDA0 != nullptr) {
            BcmEntry* loopNode = m_curBcmFileDA0->ResolveOffset(m_curBcmNodeDA8->m_loopOffset38);
            if (loopNode != nullptr) {
                BcmEntry* firstChild = m_curBcmFileDA0->ResolveOffset(loopNode->m_childOffset34);
                if (SearchBcmBranch(&m_resultE10, m_curBcmFileDA0, firstChild, m_ringHeadC20, pass, 1, 0u)) {
                    return;
                }
            }
        }
        if (!chainOnly) {
            BcmEntry* root = m_baseBcmD50->GetRootEntry();
            if (root != nullptr) {
                BcmEntry* firstChild = (m_curBcmFileDA0 != nullptr) ? m_curBcmFileDA0->ResolveOffset(root->m_childOffset34) : nullptr;
                if (SearchBcmBranch(&m_resultE10, m_curBcmFileDA0, firstChild, m_ringHeadC20, pass, 1, 0u)) {
                    return;
                }
            }
        }
    }

    // Pass 2: scripted / forced command trigger.
    if (m_forcedCmdFC0 >= 0) {
        ExecuteForcedCommand(m_forcedCmdFC0);
        m_forcedCmdFC0 = -1;
        return;
    }

    int ringIdx = m_ringHeadC20;
    if (chainOnly) {
        if (m_activeCancelMaskF30 == 0u) {
            return;
        }
        int win = GetInputBufferWindow();
        for (int f = 0; f < win; ++f) {
            for (int pass = 0; pass < 2; ++pass) {
                if (m_curBcmFileDA0->GetRootEntry() != m_curBcmNodeDA8) {
                    BcmEntry* child = m_curBcmFileDA0->ResolveOffset(m_curBcmNodeDA8->m_childOffset34);
                    if (SearchBcmBranch(&m_resultE10, m_curBcmFileDA0, child, ringIdx, pass, 0, 0u)) {
                        return;
                    }
                }
            }
            ringIdx = (ringIdx - 1) & 0x3f;
        }
        return;
    }

    if (m_activeCancelMaskF30 == 0u) {
        return;
    }

    int win = GetInputBufferWindow();
    for (int f = 0; f < win; ++f) {
        for (int pass = 0; pass < 2; ++pass) {
            // 1) Current combo node's children.
            if (m_curBcmFileDA0->GetRootEntry() != m_curBcmNodeDA8) {
                BcmEntry* child = m_curBcmFileDA0->ResolveOffset(m_curBcmNodeDA8->m_childOffset34);
                if (SearchBcmBranch(&m_resultE10, m_curBcmFileDA0, child, ringIdx, pass, 0, 0u)) {
                    return;
                }
            }

            // 2) Equipped skill BCMs in priority order (Ult1, Ult2, Awoken, Evasive, Super1..4).
            for (int si = 0; si < 9; ++si) {
                int slot = kSkillSlotPriority[si];
                if (slot < 0) {
                    continue;
                }
                if ((m_disabledSkillMaskDD0 & (1u << slot)) != 0u) {
                    continue;
                }
                BcmFile* sfile = m_skillBcmD58[slot];
                if (sfile != nullptr) {
                    BcmEntry* sroot = sfile->GetRootEntry();
                    if (sroot != nullptr) {
                        BcmEntry* schild = sfile->ResolveOffset(sroot->m_childOffset34);
                        if (SearchBcmBranch(&m_resultE10, sfile, schild, ringIdx, pass, 0, kSkillInputMasks[slot])) {
                            return;
                        }
                        if (IsButtonHeld(ringIdx, kSkillInputMasks[slot], 0, -1)) {
                            goto next_pass;
                        }
                    }
                } else {
                    if (IsButtonHeld(ringIdx, kSkillInputMasks[slot], 0, -1)) {
                        goto next_pass;
                    }
                }
            }

            // 3) Base character BCM root.
            {
                BcmEntry* broot = m_baseBcmD50->GetRootEntry();
                if (broot != nullptr) {
                    BcmEntry* bchild = m_baseBcmD50->ResolveOffset(broot->m_childOffset34);
                    if (SearchBcmBranch(&m_resultE10, m_baseBcmD50, bchild, ringIdx, pass, 0, 0u)) {
                        return;
                    }
                }
            }

            // 4) Blast / Ki-Blast skill BCM (slot 7) when skill modifier is not held.
            if (!IsButtonHeld(ringIdx, BCM_BTN_SKILL_MOD, 0, -1) &&
                (m_disabledSkillMaskDD0 & 0x80u) == 0u) {
                BcmFile* bfile = m_skillBcmD58[7];
                if (bfile != nullptr) {
                    BcmEntry* broot = bfile->GetRootEntry();
                    if (broot != nullptr) {
                        BcmEntry* bchild = bfile->ResolveOffset(broot->m_childOffset34);
                        if (SearchBcmBranch(&m_resultE10, bfile, bchild, ringIdx, pass, 0, BCM_BTN_KIBLAST)) {
                            return;
                        }
                    }
                }
            }

        next_pass:
            ;
        }
        ringIdx = (ringIdx - 1) & 0x3f;
    }
}

int Command::CheckBcmButtonTrigger(const BcmEntry* entry, int ringIdx, int allowMultiWindow, unsigned int mask) {
    if (entry == nullptr) {
        return 0;
    }
    unsigned short holdType = entry->m_holdType0c;
    if (holdType == BCM_HOLD_RELEASE_AFTER) {
        if (IsButtonHeld(ringIdx, mask, 0, -1)) {
            return 0;
        }
        if (!IsButtonHeld((ringIdx - 1) & 0x3f, mask, 0, -1)) {
            return 0;
        }
        int holdFrames = static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(mask)]);
        return (holdFrames >= entry->m_holdFrames14) ? 1 : 0;
    }
    if (holdType == BCM_HOLD_HELD_DURATION) {
        if (!IsButtonHeld(ringIdx, mask, 0, -1)) {
            return 0;
        }
        int holdFrames = static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(mask)]);
        return (holdFrames >= entry->m_holdFrames14) ? 1 : 0;
    }
    if (holdType == BCM_HOLD_RELEASE_EDGE) {
        if (CheckReleaseEdge(this, ringIdx, mask, 0)) {
            return 1;
        }
        return 0;
    }
    if (holdType == BCM_HOLD_NOT_HELD_NOW) {
        if (ringIdx != m_ringHeadC20) {
            return 0;
        }
        if (IsButtonHeld(ringIdx, mask, 0, -1)) {
            return 0;
        }
        return 1;
    }
    // Default (BCM_HOLD_PRESS_EDGE): multi-button tolerance if >1 bit set.
    if (allowMultiWindow != 0 && mask != 0u && (mask & (mask - 1u)) != 0u) {
        unsigned int matched = 0u;
        int curIdx = ringIdx;
        for (int f = 0; f < g_141581804; ++f) {
            unsigned int bit = 1u;
            for (int b = 0; b < 32; ++b) {
                if ((mask & bit) != 0u) {
                    if (CheckStandEdge(this, curIdx, bit, 1)) {
                        matched |= bit;
                    }
                }
                bit = (bit << 1) | (bit >> 31);
            }
            curIdx = (curIdx - 1) & 0x3f;
        }
        if (matched == mask) {
            return 1;
        }
        return 0;
    }
    if (CheckStandEdge(this, ringIdx, mask, 0)) {
        return 1;
    }
    return 0;
}

int Command::CanExecuteBcmEntry(BcmFile* file, BcmEntry* entry, BcmEntry* resolved, int ringIdx,
                                int pass, int isChain, unsigned int mask) {
    if (entry == nullptr) {
        return 0;
    }
    if (pass >= 0 && static_cast<int>(entry->m_activatorState10) != pass) {
        return 0;
    }
    if ((mask & BCM_BTN_JUMP) != 0u) {
        mask = (mask & ~BCM_BTN_JUMP) | BCM_BTN_ASCEND;
    }
    unsigned int activatorState = entry->m_activatorState1c;
    if (isChain != 0) {
        if (m_curBcmNodeDA8 == entry) {
            return 0;
        }
        if (mask == 0u || (mask & (mask - 1u)) == 0u) {
            return 0;
        }
        if (file != nullptr && file->ResolveOffset(entry->m_loopOffset38) != nullptr) {
            if ((m_curTriggerMaskDB0 & mask) == 0u) {
                return 0;
            }
        }
        if (file == nullptr || file->ResolveOffset(entry->m_loopOffset38) == nullptr) {
            if (entry->m_receiverType4c == 5 && m_curBcmNodeDA8->m_receiverType4c == 5) {
                return 0;
            }
            if (entry->m_receiverType4c == 12 && m_curBcmNodeDA8->m_receiverType4c == 12) {
                return 0;
            }
        }
    }

    if (!AsMob(m_mob08)->CheckBcmMobCond(entry->m_mobCond52)) {
        return 0;
    }

    bool cancelOk = false;
    if (isChain != 0 && static_cast<float>(g_141581804) >= m_sinceCommitFramesDB8) {
        unsigned int slotCode = (m_bufferedResultEA0.m_flags00 >> 8) & 0xfu;
        if (slotCode == 0u && m_bufferedResultEA0.m_bcmEntry10 != nullptr &&
            m_bufferedResultEA0.m_bcmEntry10->m_receiverType4c == 1) {
            unsigned int prevMask = m_bufferedResultEA0.m_bcmEntry10->m_buttonMask08;
            if ((prevMask == 1u || prevMask == 2u) && (entry->m_buttonMask08 & prevMask) != 0u) {
                cancelOk = true;
            }
        }
    }

    if (!cancelOk) {
        unsigned int cm = m_activeCancelMaskF30;
        if ((cm & 1u) != 0u) {
            cancelOk = true;
        } else {
            switch (entry->m_receiverType4c) {
                case 1:
                case 10:
                    cancelOk = (cm & 0x100u) != 0u;
                    break;
                case 2:
                    if ((cm & 0x200u) != 0u) {
                        cancelOk = true;
                    } else if (file != nullptr && (cm & 0x10000u) != 0u && m_bufferedResultEA0.m_bcmFile08 == file) {
                        cancelOk = true;
                    }
                    break;
                case 3:
                case 4:
                case 11:
                    if ((cm & 0x400u) != 0u) {
                        cancelOk = true;
                    } else if (file != nullptr) {
                        if ((cm & 0x20000u) != 0u && m_bufferedResultEA0.m_bcmFile08 == file) {
                            cancelOk = true;
                        } else if ((cm & 0x200000u) != 0u && mask == 0x4000u) {
                            cancelOk = true;
                        }
                    }
                    break;
                case 5:
                case 6:
                    cancelOk = true;
                    break;
                case 7:
                    cancelOk = (cm & 0x800u) != 0u;
                    break;
                case 8:
                    cancelOk = (cm & 0x1000u) != 0u;
                    break;
                case 9:
                    cancelOk = (cm & 0x80u) != 0u;
                    break;
                default:
                    cancelOk = true;
                    break;
            }
        }
    }

    if (!cancelOk) {
        return 0;
    }

    if ((AsMob(m_mob08)->m_flags54 & 0x100u) != 0u) {
        if (entry->m_buttonMask08 != 0u || entry->m_dirCondition04 != 0u) {
            return 0;
        }
    }

    if (ringIdx >= 0) {
        if (!CheckBcmDirection(entry, ringIdx)) {
            return 0;
        }
        if (!CheckBcmButtonTrigger(entry, ringIdx, isChain, mask)) {
            return 0;
        }
        int allowed = 0;
        if (entry->m_holdType0c == BCM_HOLD_HELD_DURATION) {
            if (IsButtonHeld(ringIdx, mask, 0, -1) &&
                static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(mask)]) >= entry->m_holdFrames14) {
                if (m_holdLockActiveF44 == 0 &&
                    static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(mask)]) > 0) {
                    m_activeHoldBtnF3C = mask;
                    m_holdLockActiveF44 = 1;
                    if (entry->m_loopOffset38 == 0u &&
                        static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(mask)]) > 1) {
                        allowed = 0;
                    } else {
                        allowed = 1;
                    }
                }
            } else {
                allowed = 1;
            }
        } else {
            allowed = (m_holdLockActiveF44 == 0) ? 1 : 0;
        }
        m_holdAllowedF48 = allowed;
        if (allowed == 0) {
            return 0;
        }
    }

    int holdFlag = (m_holdAllowedF48 != 0 && m_holdLockActiveF44 != 0) ? 1 : 0;
    if (!AsMob(m_mob08)->CheckBcmResources(file, resolved, -1, holdFlag, 1)) {
        return 0;
    }
    if (!AsMob(m_mob08)->CheckBcmActivatorState(activatorState, entry)) {
        return 0;
    }
    return 1;
}

int Command::CheckEdge(int ringIdx, unsigned int mask, int ignoreDisabled, CheckEdgeFunc* func) {
    unsigned int activeFace = GetSkillSlotFaceButton(-1);
    if ((mask & BCM_BTN_ACTIVE_FACE) != 0u) {
        if (func->Check(this, ringIdx, activeFace, ignoreDisabled)) {
            return 1;
        }
    }
    if ((mask & BCM_BTN_ACTIVE_SUPER) != 0u) {
        if (IsButtonHeld(ringIdx, BCM_BTN_SKILL_MOD, ignoreDisabled, -1) &&
            func->Check(this, ringIdx, activeFace, ignoreDisabled)) {
            return 1;
        }
    }
    if ((mask & BCM_BTN_ACTIVE_ULT) != 0u) {
        bool ultMod = (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD | BCM_BTN_SKILL_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() != 2) ||
                      (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() == 2);
        if (ultMod && func->Check(this, ringIdx, activeFace, ignoreDisabled)) {
            return 1;
        }
    }
    if ((mask & 0xf00u) != 0u && IsButtonHeld(ringIdx, BCM_BTN_SKILL_MOD, ignoreDisabled, -1)) {
        if ((mask & BCM_BTN_SUPER1) != 0u && func->Check(this, ringIdx, BCM_BTN_LIGHT, ignoreDisabled)) return 1;
        if ((mask & BCM_BTN_SUPER2) != 0u && func->Check(this, ringIdx, BCM_BTN_HEAVY, ignoreDisabled)) return 1;
        if ((mask & BCM_BTN_SUPER3) != 0u && func->Check(this, ringIdx, BCM_BTN_KIBLAST, ignoreDisabled)) return 1;
        if ((mask & BCM_BTN_SUPER4) != 0u && func->Check(this, ringIdx, BCM_BTN_JUMP, ignoreDisabled) &&
            (m_ring20[ringIdx].m_buttons00 & BCM_BTN_JUMP) != 0u) {
            return 1;
        }
    } else if ((mask & 0xf000u) != 0u) {
        bool ultMod = (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD | BCM_BTN_SKILL_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() != 2) ||
                      (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() == 2);
        if (ultMod) {
            if ((mask & BCM_BTN_ULT1) != 0u && func->Check(this, ringIdx, BCM_BTN_LIGHT, ignoreDisabled)) return 1;
            if ((mask & BCM_BTN_ULT2) != 0u && func->Check(this, ringIdx, BCM_BTN_HEAVY, ignoreDisabled)) return 1;
            if ((mask & BCM_BTN_EVASIVE) != 0u && func->Check(this, ringIdx, BCM_BTN_KIBLAST, ignoreDisabled)) return 1;
            if ((mask & BCM_BTN_AWOKEN) != 0u && func->Check(this, ringIdx, BCM_BTN_JUMP, ignoreDisabled) &&
                (m_ring20[ringIdx].m_buttons00 & BCM_BTN_JUMP) != 0u) {
                return 1;
            }
        }
    }

    if (mask != 0u && (mask & (mask - 1u)) != 0u) {
        for (int b = 0; b < 32; ++b) {
            unsigned int bit = 1u << b;
            if ((mask & bit) != 0u) {
                if (!func->Check(this, ringIdx, bit, ignoreDisabled)) {
                    return 0;
                }
            }
        }
        return 1;
    }

    unsigned int cur = m_ring20[ringIdx].m_buttons00;
    if (ignoreDisabled == 0 && static_cast<int>(cur) < 0) {
        return 0;
    }
    unsigned int prev = m_ring20[(ringIdx - 1) & 0x3f].m_buttons00;
    if (ignoreDisabled == 0 && static_cast<int>(prev) < 0) {
        return 0;
    }
    unsigned int curEff = ((cur & BCM_BTN_ASCEND) != 0u) ? (cur | BCM_BTN_JUMP) : cur;
    return func->TestBits(curEff, prev, mask);
}

int Command::CheckBcmDirection(const BcmEntry* entry, int ringIdx) {
    if (entry == nullptr) {
        return 0;
    }
    unsigned int cond = entry->m_dirCondition04;
    if (cond == 0u) {
        return 1;
    }
    CommandMobView* mob = AsMob(m_mob08);
    if (mob->m_targetMode2134 > 1u || mob->m_target2020 == nullptr) {
        if ((cond & 0x0fu) != 0u && cond != 0x0fu) {
            return 0;
        }
    }
    unsigned int dir = m_ring20[ringIdx].m_dirFlags04;
    if ((cond & BCM_DIR_FLICK) != 0u) {
        if ((dir & BCM_DIR_FLICK) == 0u) {
            return 0;
        }
        if ((dir & (cond ^ BCM_DIR_FLICK)) != 0u) {
            return 1;
        }
        return 0;
    }
    if ((dir & cond) != 0u) {
        return 1;
    }
    return 0;
}

void Command::ExecuteForcedCommand(int delta) {
    BcmFile* file = m_bufferedResultEA0.m_bcmFile08;
    if (file == nullptr) {
        return;
    }
    BcmEntry* node = file->ResolveOffset(m_bufferedResultEA0.m_resolvedEntry20.m_childOffset34);
    if (node == nullptr) {
        return;
    }
    int targetBac = static_cast<short>(m_bufferedResultEA0.m_resolvedEntry20.m_bacId20) + delta + 1;
    unsigned int trigMask = (m_curTriggerMaskDB0 != 0u) ? m_curTriggerMaskDB0 : node->m_buttonMask08;
    BcmEntry resolved = *node;
    int bacBase = 0;
    int skillSlot = 0;
    if (file != m_baseBcmD50) {
        for (int i = 0; i < 9; ++i) {
            if (file == m_skillBcmD58[i]) {
                skillSlot = i;
                bacBase = g_14157f99c[i];
                resolved.m_buttonMask08 = trigMask;
                PatchBcmSkillOffsets(&resolved, bacBase);
                break;
            }
        }
    }

    while (static_cast<short>(node->m_bacId20) + bacBase != targetBac) {
        node = (m_bufferedResultEA0.m_bcmFile08 != nullptr)
                   ? m_bufferedResultEA0.m_bcmFile08->ResolveOffset(node->m_siblingOffset30)
                   : nullptr;
        if (node == nullptr) {
            return;
        }
        trigMask = (m_curTriggerMaskDB0 != 0u) ? m_curTriggerMaskDB0 : node->m_buttonMask08;
        resolved = *node;
        resolved.m_buttonMask08 = trigMask;
        PatchBcmSkillOffsets(&resolved, bacBase);
    }

    if (node != nullptr) {
        CommitForcedResult(&m_resultE10, m_bufferedResultEA0.m_bcmFile08, node, &resolved,
                           trigMask, m_curTriggerMaskDB0, skillSlot);
    }
}

int Command::SearchBcmBranch(CommandResult* outResult, BcmFile* file, BcmEntry* firstSibling,
                             int ringIdx, int pass, int isChain, unsigned int overrideMask) {
    if (firstSibling == nullptr) {
        return 0;
    }
    BcmEntry* node = firstSibling;
    unsigned int mask = (overrideMask != 0u) ? overrideMask : node->m_buttonMask08;
    BcmEntry resolved = *node;
    int bacBase = 0;
    int skillSlot = 0;
    if (file != m_baseBcmD50) {
        for (int i = 0; i < 9; ++i) {
            if (file == m_skillBcmD58[i]) {
                skillSlot = i;
                bacBase = g_14157f99c[i];
                resolved.m_buttonMask08 = mask;
                PatchBcmSkillOffsets(&resolved, bacBase);
                break;
            }
        }
    }

    if (!CanExecuteBcmEntry(file, node, &resolved, ringIdx, pass, isChain, mask)) {
        for (;;) {
            if (file == nullptr) {
                return 0;
            }
            node = file->ResolveOffset(node->m_siblingOffset30);
            if (node == nullptr) {
                return 0;
            }
            mask = (overrideMask != 0u) ? overrideMask : node->m_buttonMask08;
            resolved = *node;
            resolved.m_buttonMask08 = mask;
            PatchBcmSkillOffsets(&resolved, bacBase);
            if (CanExecuteBcmEntry(file, node, &resolved, ringIdx, pass, isChain, mask)) {
                break;
            }
        }
    }

    BcmEntry committed = resolved;
    if (node == nullptr) {
        return 0;
    }
    return CommitRingResult(outResult, file, node, &committed, ringIdx, mask, overrideMask, skillSlot);
}

unsigned int Command::GetSkillSlotFaceButton(int slot) const {
    unsigned int mask = 0u;
    if (slot == -1) {
        slot = m_curSkillSlotDB4;
    }
    switch (slot) {
        case 0:
        case 4:
            mask = BCM_BTN_LIGHT;
            break;
        case 1:
        case 5:
            mask = BCM_BTN_HEAVY;
            break;
        case 2:
            mask = BCM_BTN_KIBLAST;
            break;
        case 3:
        case 6:
            mask = BCM_BTN_JUMP;
            break;
        default:
            break;
    }
    return mask;
}

int Command::GetTimeWindowFrames(int minFrames) {
    int idx = m_ringHeadC20;
    float now = Afx::IFramework::GetInstance()->DoGetTimer()->GetTotalTime();
    float limitSec = static_cast<float>(minFrames) / Common::GetNominalFrameRate();
    int count = 0;
    while (count < 64) {
        if (now - m_ringTimesC2c[idx] > limitSec) {
            break;
        }
        ++count;
        idx = (idx - 1) & 0x3f;
    }
    int res = (count < 64) ? (count + 1) : count;
    return (res < minFrames) ? minFrames : res;
}

int Command::GetInputBufferWindow() const {
    int win = g_141581800;
    int idx = (m_ringHeadC20 - win) & 0x3f;
    if (m_ring20[idx].m_hitstopOrGuard20 != 0) {
        int extra = win + 1;
        int remain = 64 - win;
        for (int i = 0; i < remain; ++i) {
            idx = (idx - 1) & 0x3f;
            if (m_ring20[idx].m_hitstopOrGuard20 == 0) {
                break;
            }
            ++extra;
        }
        return extra;
    }
    return win;
}

int Command::GetHoldSlotIndex(unsigned int buttonMask) const {
    if ((buttonMask & 0x70000u) != 0u) {
        buttonMask = GetSkillSlotFaceButton(-1);
    }
    if ((buttonMask & 0xf00u) != 0u) {
        if ((buttonMask & 0x100u) != 0u)      buttonMask = 1u;
        else if ((buttonMask & 0x200u) != 0u) buttonMask = 2u;
        else if ((buttonMask & 0x400u) != 0u) buttonMask = 4u;
        else if ((buttonMask & 0x800u) != 0u) buttonMask = 8u;
    } else if ((buttonMask & 0xf000u) != 0u) {
        if ((buttonMask & 0x100u) != 0u)       buttonMask = 1u;  // retail bug: tests bit 8 instead of 12
        else if ((buttonMask & 0x2000u) != 0u) buttonMask = 2u;
        else if ((buttonMask & 0x4000u) != 0u) buttonMask = 4u;
        else if ((buttonMask & 0x8000u) != 0u) buttonMask = 8u;
    }
    for (int i = 0; i < 8; ++i) {
        if (buttonMask == kHoldTrackButtons[i]) {
            return i;
        }
    }
    return 0;
}

int Command::CheckButtonsTappedWithin(int frames, unsigned int mask) {
    bool ok = true;
    float now = Afx::IFramework::GetInstance()->DoGetTimer()->GetTotalTime();
    unsigned int bit = 1u;
    for (int i = 0; i < 32; ++i) {
        if ((mask & bit) != 0u) {
            ok = ok && ((now - m_lastPressTimeFC4[i]) <= static_cast<float>(frames) * (1.0f / 60.0f));
        }
        bit <<= 1;
    }
    return ok ? 1 : 0;
}

int Command::IsButtonHeld(int ringIdx, unsigned int mask, int ignoreDisabled, int skillSlot) {
    if (mask != 0u && (mask & (mask - 1u)) != 0u) {
        for (int b = 0; b < 32; ++b) {
            unsigned int bit = 1u << b;
            if ((mask & bit) != 0u) {
                if (!IsButtonHeld(ringIdx, bit, ignoreDisabled, -1)) {
                    return 0;
                }
            }
        }
        return 1;
    }

    if (ignoreDisabled == 0 && static_cast<int>(m_ring20[ringIdx].m_buttons00) < 0) {
        return 0;
    }
    unsigned int raw = m_ring20[ringIdx].m_buttons00;
    unsigned int eff = ((raw & BCM_BTN_ASCEND) != 0u) ? (raw | BCM_BTN_JUMP) : raw;
    if ((eff & mask) == mask) {
        return 1;
    }

    unsigned int face = GetSkillSlotFaceButton(skillSlot);
    if ((mask & BCM_BTN_ACTIVE_FACE) != 0u) {
        if (IsButtonHeld(ringIdx, face, ignoreDisabled, -1)) {
            return 1;
        }
    }
    if ((mask & BCM_BTN_ACTIVE_SUPER) != 0u) {
        if (IsButtonHeld(ringIdx, BCM_BTN_SKILL_MOD, ignoreDisabled, -1) &&
            IsButtonHeld(ringIdx, face, ignoreDisabled, -1)) {
            return 1;
        }
    }
    if ((mask & BCM_BTN_ACTIVE_ULT) != 0u) {
        bool ultMod = (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD | BCM_BTN_SKILL_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() != 2) ||
                      (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() == 2);
        if (ultMod && IsButtonHeld(ringIdx, face, ignoreDisabled, -1)) {
            return 1;
        }
    }
    if ((mask & 0xf00u) != 0u && IsButtonHeld(ringIdx, BCM_BTN_SKILL_MOD, ignoreDisabled, -1)) {
        if ((mask & BCM_BTN_SUPER1) != 0u && IsButtonHeld(ringIdx, BCM_BTN_LIGHT, ignoreDisabled, -1)) return 1;
        if ((mask & BCM_BTN_SUPER2) != 0u && IsButtonHeld(ringIdx, BCM_BTN_HEAVY, ignoreDisabled, -1)) return 1;
        if ((mask & BCM_BTN_SUPER3) != 0u && IsButtonHeld(ringIdx, BCM_BTN_KIBLAST, ignoreDisabled, -1)) return 1;
        if ((mask & BCM_BTN_SUPER4) != 0u && IsButtonHeld(ringIdx, BCM_BTN_JUMP, ignoreDisabled, -1) &&
            (m_ring20[ringIdx].m_buttons00 & BCM_BTN_JUMP) != 0u) {
            return 1;
        }
    } else if ((mask & 0xf000u) != 0u) {
        bool ultMod = (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD | BCM_BTN_SKILL_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() != 2) ||
                      (IsButtonHeld(ringIdx, BCM_BTN_ULT_MOD, ignoreDisabled, -1) &&
                       g_141568158->GetControlType() == 2);
        if (ultMod) {
            if ((mask & BCM_BTN_ULT1) != 0u && IsButtonHeld(ringIdx, BCM_BTN_LIGHT, ignoreDisabled, -1)) return 1;
            if ((mask & BCM_BTN_ULT2) != 0u && IsButtonHeld(ringIdx, BCM_BTN_HEAVY, ignoreDisabled, -1)) return 1;
            if ((mask & BCM_BTN_EVASIVE) != 0u && IsButtonHeld(ringIdx, BCM_BTN_KIBLAST, ignoreDisabled, -1)) return 1;
            if ((mask & BCM_BTN_AWOKEN) != 0u && IsButtonHeld(ringIdx, BCM_BTN_JUMP, ignoreDisabled, -1) &&
                (m_ring20[ringIdx].m_buttons00 & BCM_BTN_JUMP) != 0u) {
                return 1;
            }
        }
    }
    return 0;
}

void Command::AdvanceInputRing() {
    m_sinceCommitFramesDB8 += Common::GetFrameDelta() * Common::GetNominalFrameRate();
    if (m_consumedRingIdxC28 >= 0) {
        int idx = m_ringHeadC20;
        for (int i = 0; i < 64; ++i) {
            m_ring20[idx].m_buttons00 |= BCM_BTN_CONSUMED_FRAME;
            if (m_consumedRingIdxC28 == idx) {
                break;
            }
            idx = (idx - 1) & 0x3f;
        }
        int tr = AsMob(m_mob08)->GetControlKind();
        if (tr == 1 || tr == 3) {
            if (AsMob(m_mob08)->m_charaIdBC == CharCodeToId("GFR") &&
                AsMob(m_mob08)->GetSkillType() == 1) {
                m_hasInjectedInputF34 = 0;
            }
        }
    }

    m_consumedRingIdxC28 = -1;
    if ((AsMob(m_mob08)->m_flags78 & 0x40u) != 0u) {
        m_ring20[m_ringNextC24].m_buttons00 = 0u;
    }
    if (m_hasInjectedInputF34 == 0) {
        m_ringTimesC2c[m_ringNextC24] = Afx::IFramework::GetInstance()->DoGetTimer()->GetTotalTime();
        m_ringHeadC20 = m_ringNextC24;
        m_ringNextC24 = (m_ringNextC24 + 1) & 0x3f;
    }
    m_hasInjectedInputF34 = 0;
}

void Command::SetActiveSkillSlotFromMask(unsigned int mask) {
    switch (mask) {
        case BCM_BTN_SUPER1: m_curSkillSlotDB4 = 0; break;
        case BCM_BTN_SUPER2: m_curSkillSlotDB4 = 1; break;
        case BCM_BTN_SUPER3: m_curSkillSlotDB4 = 2; break;
        case BCM_BTN_SUPER4: m_curSkillSlotDB4 = 3; break;
        case BCM_BTN_ULT1:   m_curSkillSlotDB4 = 4; break;
        case BCM_BTN_ULT2:   m_curSkillSlotDB4 = 5; break;
        case BCM_BTN_AWOKEN: m_curSkillSlotDB4 = 6; break;
        default: break;
    }
}

int Command::CommitForcedResult(CommandResult* outResult, BcmFile* file, BcmEntry* entry,
                                const BcmEntry* resolved, unsigned int triggerMask,
                                unsigned int skillMask, int skillSlot) {
    if (file == nullptr || entry == nullptr) {
        return 0;
    }
    if (file != m_baseBcmD50) {
        switch (skillSlot) {
            case 0: case 1: case 2: case 3:
                if ((AsMob(m_mob08)->m_flags58 & 0x1000u) != 0u) return 1;
                break;
            case 4: case 5:
                if ((AsMob(m_mob08)->m_flags58 & 0x2000u) != 0u) return 1;
                if (!AsMob(m_mob08)->CanUseUltSlot(skillSlot)) return 1;
                break;
            case 6:
                if ((AsMob(m_mob08)->m_flags58 & 0x4000u) != 0u) return 1;
                if (IsState120650(AsMob(m_mob08)->m_action11d0.m_state3f0) &&
                    (AsMob(m_mob08)->m_flags1df8 & 0x1000000u) != 0u) {
                    return 1;
                }
                break;
            case 7:
                if ((AsMob(m_mob08)->m_flags58 & 0x8000u) != 0u) return 1;
                if (static_cast<int>(AsMob(m_mob08)->m_flags58) < 0) return 0;
                break;
            case 8:
                if ((AsMob(m_mob08)->m_flags58 & 0x08000000u) != 0u) return 1;
                if ((AsMob(m_mob08)->m_flags58 & 0x00010000u) != 0u) return 1;
                if (g_1415681c0 != nullptr && !g_1415681c0->IsGbbMode()) {
                    if ((AsMob(m_mob08)->m_flags68 & 0x20u) != 0u) return 0;
                }
                break;
            default:
                break;
        }
        if (!AsMob(m_mob08)->CanUseSkill(skillSlot)) return 0;
        if (AsMob(m_mob08)->IsSkillSealed(skillSlot)) return 0;
    }

    outResult->m_holdFrames18 = 0;
    outResult->m_flags00 = 0x80000000u;
    outResult->m_bcmFile08 = file;
    outResult->m_bcmEntry10 = entry;
    if (entry->m_holdType0c == BCM_HOLD_RELEASE_AFTER) {
        outResult->m_holdFrames18 = static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(entry->m_buttonMask08)]);
    }
    outResult->m_mobUnk10c_1c = AsMob(m_mob08)->m_unk10c;
    outResult->m_resolvedEntry20 = *entry;
    if (file != m_baseBcmD50) {
        outResult->m_resolvedEntry20 = *resolved;
        outResult->m_flags00 = static_cast<unsigned int>(((skillSlot + 1) << 8)) | 0x80000000u;
    }
    SetActiveSkillSlotFromMask(skillMask);
    if (m_holdLockActiveF44 != 0) {
        m_activeHoldSlotF40 = m_curSkillSlotDB4;
    }
    m_curTriggerMaskDB0 = triggerMask;
    m_curBcmFileDA0 = file;
    m_curBcmNodeDA8 = entry;
    m_sinceCommitFramesDB8 = 0.0f;
    m_holdCancelUsedDBC = 0;
    m_holdCancelActiveDC0 = 0;
    m_holdLoopEndedDC4 = 0;
    m_holdLoopFramesDC8 = 0.0f;
    m_maxLoopFramesDCC = entry->m_maxLoopFrames16;
    if (entry->m_holdType0c == BCM_HOLD_RELEASE_AFTER || entry->m_holdType0c == BCM_HOLD_HELD_DURATION) {
        m_holdDurationsDD4[GetHoldSlotIndex(entry->m_buttonMask08)] = 0.0f;
    }
    return 1;
}

int Command::CommitRingResult(CommandResult* outResult, BcmFile* file, BcmEntry* entry,
                              const BcmEntry* resolved, int ringIdx, unsigned int triggerMask,
                              unsigned int skillMask, int skillSlot) {
    if (file == nullptr || entry == nullptr) {
        return 0;
    }
    if (file != m_baseBcmD50) {
        switch (skillSlot) {
            case 0: case 1: case 2: case 3:
                if ((AsMob(m_mob08)->m_flags58 & 0x1000u) != 0u) return 1;
                break;
            case 4: case 5:
                if ((AsMob(m_mob08)->m_flags58 & 0x2000u) != 0u) return 1;
                if (!AsMob(m_mob08)->CanUseUltSlot(skillSlot)) return 1;
                break;
            case 6:
                if ((AsMob(m_mob08)->m_flags58 & 0x4000u) != 0u) return 1;
                if (IsState120650(AsMob(m_mob08)->m_action11d0.m_state3f0) &&
                    (AsMob(m_mob08)->m_flags1df8 & 0x1000000u) != 0u) {
                    return 1;
                }
                break;
            case 7:
                if ((AsMob(m_mob08)->m_flags58 & 0x8000u) != 0u) return 1;
                if (static_cast<int>(AsMob(m_mob08)->m_flags58) < 0) return 0;
                break;
            case 8:
                if ((AsMob(m_mob08)->m_flags58 & 0x08000000u) != 0u) return 1;
                if ((AsMob(m_mob08)->m_flags58 & 0x00010000u) != 0u) return 1;
                if (g_1415681c0 != nullptr && !g_1415681c0->IsGbbMode()) {
                    if ((AsMob(m_mob08)->m_flags68 & 0x20u) != 0u) return 0;
                }
                break;
            default:
                break;
        }
        if (!AsMob(m_mob08)->CanUseSkill(skillSlot)) return 0;
        if (AsMob(m_mob08)->IsSkillSealed(skillSlot)) return 0;
    }

    outResult->m_holdFrames18 = 0;
    outResult->m_flags00 = 0x80000000u;
    outResult->m_bcmFile08 = file;
    outResult->m_bcmEntry10 = entry;
    if (entry->m_holdType0c == BCM_HOLD_RELEASE_AFTER) {
        outResult->m_holdFrames18 = static_cast<int>(m_holdDurationsDD4[GetHoldSlotIndex(entry->m_buttonMask08)]);
    }
    outResult->m_mobUnk10c_1c = AsMob(m_mob08)->m_unk10c;
    outResult->m_resolvedEntry20 = *entry;
    if (file != m_baseBcmD50) {
        outResult->m_resolvedEntry20 = *resolved;
        outResult->m_flags00 = static_cast<unsigned int>(((skillSlot + 1) << 8)) | 0x80000000u;
    }
    SetActiveSkillSlotFromMask(skillMask);
    if (m_holdLockActiveF44 != 0) {
        m_activeHoldSlotF40 = m_curSkillSlotDB4;
    }
    m_curTriggerMaskDB0 = triggerMask;
    m_curBcmFileDA0 = file;
    m_curBcmNodeDA8 = entry;
    m_sinceCommitFramesDB8 = 0.0f;
    m_holdCancelUsedDBC = 0;
    m_holdCancelActiveDC0 = 0;
    m_holdLoopEndedDC4 = 0;
    m_holdLoopFramesDC8 = 0.0f;
    m_maxLoopFramesDCC = entry->m_maxLoopFrames16;
    if (entry->m_holdType0c == BCM_HOLD_RELEASE_AFTER || entry->m_holdType0c == BCM_HOLD_HELD_DURATION) {
        m_holdDurationsDD4[GetHoldSlotIndex(entry->m_buttonMask08)] = 0.0f;
    }
    m_consumedRingIdxC28 = (ringIdx - 1) & 0x3f;
    return 1;
}

CommanLayoutFixer::~CommanLayoutFixer() {}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
