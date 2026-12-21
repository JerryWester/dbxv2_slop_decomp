#include "Game/Battle/MobShareStateSkill.h"
#include <cmath>
#include <cstring>
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateTuning.h"
#include "Game/Battle/Shot/Manager.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

struct SkillBcmEntryView {
    uint8_t m_pad00[0x08];
    uint32_t m_unk08;      // +0x08 (0x8000 skips stamina scale)
    uint8_t m_pad0c[0x0c];
    uint32_t m_flags18;    // +0x18 (bit 0=revertTransform, bit 9=special4ff0, bit 24=skipStat)
    uint32_t m_flags1c;    // +0x1c (bits 5..6 = 0x60 jump carry-over)
    int16_t m_bacId20;     // +0x20 action
    uint8_t m_pad22[0x1e];
    uint16_t m_kiCost40;   // +0x40 flat Ki cost
    uint16_t m_hpCost42;   // +0x42 flat HP cost
    float m_kiRatio44;     // +0x44 ratio of max Ki (Mob+0x10c)
    float m_hpRatio48;     // +0x48 ratio of cur HP (Mob+0x100)
    int m_category4c;      // +0x4c (0x0a=dash attack, 0x0b/0x0c=special/throw/awoken)
    uint8_t m_pad50[0x03];
    uint8_t m_rejectId53;  // +0x53 non-zero registers CbReject lock
    uint32_t m_staminaCost54;   // +0x54 flat Stamina cost
    float m_staminaRatio58;// +0x58 ratio of cur Stamina (Mob+0x16c)
};

namespace {

struct SkillActionMapper {
    int ResolveDirSwitchBac(Mob* mob, int bacId) {
        typedef int (__fastcall *Fn)(SkillActionMapper*, Mob*, int);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x20 / 8])(this, mob, bacId);
    }
    int TryCustomSkillAction(Mob* mob) {
        typedef int (__fastcall *Fn)(SkillActionMapper*, Mob*);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x38 / 8])(this, mob);
    }
};

struct SkillBody4D8 {
    void* GetMotionObj(int idx) {
        typedef void* (__fastcall *Fn)(SkillBody4D8*, int);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x340 / 8])(this, idx);
    }
    void UpdateMotion(float dt) {
        typedef void (__fastcall *Fn)(SkillBody4D8*, float);
        void** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vtbl[0x10 / 8])(this, dt);
    }
};

struct SkillGbbObjA00 {
    int GetMode() {
        typedef int (__fastcall *Fn)(SkillGbbObjA00*);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x90 / 8])(this);
    }
};

struct SkillGbbMgr {
    uint8_t m_pad00[0xa00];
    SkillGbbObjA00* m_objA00;  // +0xa00
};

struct SkillAuraObj {
    uint8_t m_pad00[0x08];
    int m_active08;  // +0x08
    int m_value0c;   // +0x0c
};

struct SkillJumpStateView {
    uint8_t m_pad00[0x14];
    int m_timer14;    // +0x14
    uint8_t m_pad18[0x14];
    int m_phase2c;    // +0x2c
    int m_mode30;     // +0x30
    float m_param34;  // +0x34
};

struct SkillCostTable {
    uint16_t m_typeB0;
    int16_t m_costB0;
    uint16_t m_typeC0;
    int16_t m_costC0;
};

struct SkillBacType7Item {
    uint16_t m_start00;
    uint16_t m_dur02;
    uint32_t m_unk04;
    uint32_t m_flags08;  // 0x204 enables mid-combo direction switch
};

extern "C" {
extern void* g_vfxMgr141568368;                                                 // 0x141568368
extern float g_skillDashMaxPitch141487e10;                                      // 0x141487e10
extern const float g_skillMoveMinSq140f666d4;                                   // 0x140f666d4 (0.001)

void MobStopSubEffects(void* vfxMgr, void* owner, unsigned int mask, int arg);  // 0x140963930
void MobStopSkill(Mob* mob, int mode);                                          // 0x1400c4570
Eva::EmVector* MobGetForward(Mob* mob, Eva::EmVector* out);                     // 0x1400c8890
float MobGetGroundHeight(Mob* mob);                                             // 0x1400c8b40
Eva::EmVector* MobGetFrameMove(Mob* mob, Eva::EmVector* out);                   // 0x1400c9290
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);                   // 0x1400c96a0
Eva::EmVector* MobMoveToVelocity(Mob* mob, Eva::EmVector* out, const Eva::EmVector* move);  // 0x1400d25b0
void MobSetAirborne(Mob* mob);                                                  // 0x1400da800
int MobHasLockOn(void* lockComp400, Mob* target);                               // 0x14010b2a0
int MobSwitchLinkedBac(Mob* mob, int bacId);                                    // 0x140120120
int MobSwitchNeutralBac(Mob* mob, int bacId);                                   // 0x140120140
int MobIsLinkedMoveBac(Mob* mob, int bacId);                                    // 0x140120d30
int MoveBacToDirSwitchBac(int bacId);                                           // 0x140121120 (-1 = none)
float WrapAngleRad(float angle);                                                // 0x140278b00
extern Shot::Manager* g_shotManager14157f960;                                    // 0x14157f960
extern void* g_skillRejectMgr14157f970;                                          // 0x14157f970
extern void* g_guardEvent14157f0b8;                                              // 0x14157f0b8
extern SkillGbbMgr* g_gbbMgr1415681b8;                                           // 0x1415681b8
extern void* g_battleMgr1415681c0;                                               // 0x1415681c0
extern void* g_fileLoader141568238;                                              // 0x141568238
extern uint16_t g_skillSeqCounter1415804f4;                                      // 0x1415804f4
extern uint16_t g_skillTermSeqCounter1415804f8;                                  // 0x1415804f8
extern uint16_t g_dirSwitchBacNeutral1415804e2;                                  // 0x1415804e2
extern uint16_t g_dirSwitchBacFwd1415804e6;                                      // 0x1415804e6
extern uint16_t g_dirSwitchBacBack1415804ea;                                     // 0x1415804ea
extern uint16_t g_dirSwitchBacLeft1415804ee;                                     // 0x1415804ee
extern uint16_t g_dirSwitchBacRight1415804f2;                                    // 0x1415804f2

int MobGetSkillCategory(Mob* mob);                                               // 0x1400c87a0
const char* MobGetSkillShortName(Mob* mob);                                      // 0x1400c86f0
void RegisterSkillRejectLock(void* mgr, int lockId, int mobIdx, int add, ICbReject* cb);  // 0x140212dc0
void MobAuraStop(SkillAuraObj* aura);                                            // 0x1401023a0
void MobAuraUpdate810(SkillAuraObj* aura);                                       // 0x140102810
void MobResetSub1880(void* sub1880);                                             // 0x14010b2e0
void MobOnSkillEnterInit(Mob* mob);                                              // 0x1400d55d0
int IsMobLocal(Mob* mob);                                                        // 0x1400d0210
int IsMobRemote(Mob* mob);                                                       // 0x1400d02d0
void MobPlayAction(Mob* mob, int bacId);                                         // 0x1400c3be0
int MobGetBattleRuleMode(Mob* mob);                                              // 0x1400c9340
void MobStatusHookNotify70000(void* hook11a0);                                   // 0x140070000
int MobCheckSkillTransition(Mob* mob, const SkillBcmEntryView* entry, void* res);// 0x1400d8550
int MobSubB10Check8630(void* subB10);                                            // 0x140108630
SkillActionMapper* MobGetActionMapper(Mob* mob);                                 // 0x1400c8a70
int MobResolveBcmBac(Mob* mob, const SkillBcmEntryView* entry);                  // 0x1400c1160
void* MobGetSub1FD0A(void* sub1fd0);                                             // 0x14010f260
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);              // 0x14011f340
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);                // 0x1400d8e90
void MobRevertTransform(Mob* mob);                                               // 0x1400d0ed0
void* FileLoaderGetData(void* loader, int idx);                                  // 0x140113d60
int BattleMgrIsInfiniteKi(void* mgr);                                            // 0x140155e80
void MobConsumeKi(Mob* mob, float amount, int flag);                             // 0x1400df0c0
void MobConsumeHp(Mob* mob, float amount, float minHp, int flag);                // 0x1400c7500
void* GetBattleVoiceMgr();                                                       // 0x140064940
float GetSkillStaminaCostScale(void* mgr, Mob* mob);                             // 0x140064fe0
void NotifySkillEventCF0(void* mgr, int mobIdx);                                 // 0x140179cf0
void NotifySkillEvent5F0(void* mgr, int mobIdx);                                 // 0x1401775f0
void NotifySkillEventC30(void* mgr, int mobIdx);                                 // 0x140179c30
int MobCheckSkillTelemetry(Mob* mob);                                            // 0x1400cf9f0
int MobGetSkillStatA(Mob* mob);                                                  // 0x1400c8670
int MobGetSkillStatB(Mob* mob);                                                  // 0x1400c86b0
int MobGetSkillStatC(Mob* mob);                                                  // 0x1400c8690
int GetBcmEntryStatTag(const SkillBcmEntryView* entry);                          // 0x1401771d0
int MobGetSkillStatD(Mob* mob);                                                  // 0x1400c8740
void MobRecordSkillUsage(Mob* mob, int mobIdx, int statC, int statB, int slot);  // 0x1400d26b0
void MobClearBadStatus(Mob* mob, int statusId);                                  // 0x1400c3b90
int MobStateShouldTickTimer(MobStateShareBase* state);                           // 0x14011c190
int MobCheckDirSwitchEligible(Mob* mob, int bacId);                              // 0x140120ce0
void* BacFindTypeList(void* bacFile, void* bacEntry, int typeId);                // 0x1400bdfe0
SkillBacType7Item* BacGetTypeListItems(void* typeList, void* bacFile);           // 0x140195cf0
int BacCheckItemCondition(const SkillBacType7Item* item);                        // 0x14001fa10
int ClassifyRelativeDir4(const Eva::EmVector* dir, const Eva::EmVector* ref);    // 0x140278bd0
void ComputeMotionBlendParams(float* outA, float* outB);                         // 0x1400bdc80
void MobSetPitch(Mob* mob, float pitch, int flag);                               // 0x1400e7950
int MobStateCheckJumpLanding(MobStateShareBase* state, int phase, float param);  // 0x14011c120
int MobCheckGroundContact(Mob* mob, int arg);                                    // 0x1400c3b30
}

inline int MobCharaKind40(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x40);
}
inline uint32_t& MobFlags54(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x54);
}
inline uint32_t& MobFlags58(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x58);
}
inline uint32_t& MobFlags5C(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x5c);
}
inline uint32_t& MobFlags64(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x64);
}
inline uint32_t& MobFlags78(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x78);
}
inline uint8_t MobFlagsB0Byte(const Mob* mob) {
    return *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(mob) + 0xb0);
}
inline float MobCurHp100(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x100);
}
inline float MobMaxKi10C(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x10c);
}
inline float MobCurStamina16C(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x16c);
}
inline SkillBody4D8* MobBody4D8(Mob* mob) {
    return *reinterpret_cast<SkillBody4D8**>(reinterpret_cast<uint8_t*>(mob) + 0x4d8);
}
inline Command* MobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}
inline SkillAuraObj* MobAuraA00(Mob* mob) {
    return *reinterpret_cast<SkillAuraObj**>(reinterpret_cast<uint8_t*>(mob) + 0xa00);
}
inline void* MobStatusHook11A0(Mob* mob) {
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(mob) + 0x11a0);
}
inline MobAction* MobActionPtr(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<uint8_t*>(mob) + 0x11d0);
}
inline int MobCurBacId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x1288);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline SkillJumpStateView* MobJumpState15E8(Mob* mob) {
    return *reinterpret_cast<SkillJumpStateView**>(reinterpret_cast<uint8_t*>(mob) + 0x15e8);
}
inline int& MobJumpCarryFlag1880(Mob* mob) {
    return *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(mob) + 0x1880);
}
inline Eva::EmVector MobForward1CD0(const Mob* mob) {
    return *reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<const uint8_t*>(mob) + 0x1cd0);
}
inline float& MobTurnRate1CE0(Mob* mob) {
    return *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(mob) + 0x1ce0);
}
inline Mob* MobLockTarget(Mob* mob) {
    return *reinterpret_cast<Mob**>(reinterpret_cast<uint8_t*>(mob) + 0x2020);
}
inline int MobLockMode(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x2134);
}
inline int MobForcedBacId22DC(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x22dc);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}
inline uint8_t MobNetFlags2774(const Mob* mob) {
    return *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x2774);
}
inline uint16_t& MobSkillSeq6674(Mob* mob) {
    return *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(mob) + 0x6674);
}
inline uint16_t& MobSkillTermSeq6676(Mob* mob) {
    return *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(mob) + 0x6676);
}

inline void MobVCallDrainStamina(Mob* mob, float amount) {
    typedef void (__fastcall *Fn)(Mob*, float, Mob*, int, int, int);
    void** vtbl = *reinterpret_cast<void***>(mob);
    reinterpret_cast<Fn>(vtbl[0x278 / 8])(mob, amount, mob, -1, -1, -1);
}

inline int MobVCallIsBossGuardBroken(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*);
    void** vtbl = *reinterpret_cast<void***>(mob);
    return reinterpret_cast<Fn>(vtbl[0x1f0 / 8])(mob);
}

// Flags of the command result at Command+0xea0.
struct CommandResultFlags {
    uint32_t m_low00 : 8;
    uint32_t m_slot08 : 4;
    uint32_t m_high0c : 20;
};
inline int CommandSkillSlot(Command* cmd) {
    return reinterpret_cast<const CommandResultFlags*>(reinterpret_cast<const uint8_t*>(cmd) + 0xea0)->m_slot08;
}
// Super slots (1..6) and slots above the ultimate ones (7..9) play action 0x108 first.
inline int PlaysPreAction(int slot) {
    if (slot > 6 && slot <= 9) {
        return 0;
    }
    return 1;
}
inline int JumpTableId(int mode) {
    switch (mode) {
    case 1:
        return 9;
    case 2:
        return 0x0e;
    }
    return 4;
}
inline bool IsRestBac(int bacId) {
    switch (bacId) {
    case 0x00:
    case 0x01:
    case 0xbe:
    case 0xbf:
    case 0xd3:
    case 0xd4:
    case 0xe0:
    case 0xe1:
    case 0x1c2:
    case 0x1c3:
        return true;
    }
    return false;
}
inline bool IsItemActive(const SkillBacType7Item* item) {
    return item != nullptr && item->m_dur02 != 0 && BacCheckItemCondition(item) != 0;
}
inline int ResolveDirSwitch(SkillActionMapper* mapper, Mob* const& mob, int bacId) {
    return mapper->ResolveDirSwitchBac(mob, bacId);
}
inline bool IsShockState(int state) {
    return state == MOB_STATE_SHOCK_DAMAGE || state == MOB_STATE_SHOCK_DAMAGE + 1 || state == MOB_STATE_SHOCK_DAMAGE + 2;
}
inline int TryCustomAction(SkillActionMapper* mapper, Mob* const& mob) { return mapper->TryCustomSkillAction(mob); }
inline bool IsReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && MobVal273C(mob) == 1; }
template <typename T>
inline int IsGrabPhase6(T* gbb) {
    if (gbb->m_objA00 == nullptr) {
        return 0;
    }
    return gbb->m_objA00->GetMode() == 6;
}
inline bool IsGuardEventBac(int bacId) {
    return bacId == 0x19a || bacId == 0x19f || bacId == 0x1a5 || bacId == 0x1aa;
}
inline bool IsUltimateEventBac(int bacId) {
    return bacId == 0x258 || bacId == 0x25d || bacId == 0x262 || bacId == 0x26c || bacId == 0x276;
}
inline int CmdVCallCheckDirSwitch(Command* cmd, int frameA, int frameB) {
    typedef int (__fastcall *Fn)(Command*, int, int);
    void** vtbl = *reinterpret_cast<void***>(cmd);
    return reinterpret_cast<Fn>(vtbl[0x108 / 8])(cmd, frameA, frameB);
}

template <typename T>
inline T& MobAt(Mob* mob, int offset) { return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset); }
inline Mob* LockTarget(Mob* mob) {
    int mode = MobLockMode(mob);
    if (mode >= 2) {
        return nullptr;
    }
    if (mode < 0) {
        return nullptr;
    }
    return MobLockTarget(mob);
}
inline float LengthSq(const Eva::EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
__forceinline float MobHeight(Mob* mob) {
    Eva::EmVector center;
    MobGetCenterPos(mob, &center);
    return center.y - MobGetGroundHeight(mob);
}
inline float FastFabs(float x) {
    union {
        float f;
        uint32_t u;
    } v;
    v.f = x;
    v.u &= 0x7fffffffu;
    return v.f;
}
inline float Clamp01(float x) {
    if (x < 0.0f) {
        return 0.0f;
    }
    return x > 1.0f ? 1.0f : x;
}

}  // namespace

// 0x140133ff0
void MobShareStateSkill::OnExit() {
    if (MobGetSkillCategory(m_mob08) == 1) {
        const char* shortName = MobGetSkillShortName(m_mob08);
        if (shortName != nullptr && std::strncmp(shortName, "FSA", 3) == 0) {
            g_shotManager14157f960->SetTimeScale(6, 0xaa, m_mob08, 0.0f, 0.0f);
        }
    }

    MobFlags64(m_mob08) &= ~0x40u;
    if (m_rejectFlag44 != 0) {
        RegisterSkillRejectLock(g_skillRejectMgr14157f970, m_rejectFlag44, m_mob08->GetIndex(), 0,
                                nullptr);
    }

    int kind = MobCharaKind40(m_mob08);
    if (kind == 1 || kind == 2) {
        MobFlags78(m_mob08) |= 0x1000u;
    }

    if (m_exitState28 != MOB_STATE_BOOST_DASH) {
        SkillAuraObj* aura = MobAuraA00(m_mob08);
        if (aura != nullptr) {
            MobAuraStop(aura);
        }
    }

    MobFlags5C(m_mob08) &= ~0x10u;
    MobResetSub1880(reinterpret_cast<uint8_t*>(m_mob08) + 0x1880);
    MobSkillSeq6674(m_mob08) = 0;
    MobSkillTermSeq6676(m_mob08) = 0;
}

// 0x140134100
void MobShareStateSkill::OnEnter() {
    m_seqAssigned40 = 0;
    int prevBac = GetMobAction()->m_actionIdB8;
    MobStateShareBase::OnEnter();

    SkillBcmEntryView* bcmEntry =
        reinterpret_cast<SkillBcmEntryView*>(reinterpret_cast<uint8_t*>(MobCommand(m_mob08)) + 0xec0);
    MobOnSkillEnterInit(m_mob08);

    ++g_skillSeqCounter1415804f4;
    if (g_skillSeqCounter1415804f4 == 0) {
        ++g_skillSeqCounter1415804f4;
    }
    MobSkillSeq6674(m_mob08) = g_skillSeqCounter1415804f4;

    if (IsMobLocal(m_mob08) != 0) {
        m_seqAssigned40 = AssignSkillSeqId(m_mob08);
    }

    bool playedPreAction = false;
    if (prevBac != 0x108 && (MobFlags58(m_mob08) & 0x2000000u) != 0 &&
        MobPrevStateId(m_mob08) != MOB_STATE_SKILL) {
        int playPreAction = 0;
        Command* cmd = MobCommand(m_mob08);
        if (cmd != nullptr) {
            int slot = CommandSkillSlot(cmd);
            if (slot != 0) {
                playPreAction = PlaysPreAction(slot);
            }
        }
        if (playPreAction != 0) {
            MobPlayAction(m_mob08, 0x108);
            playedPreAction = true;
        }
    }

    if (!playedPreAction) {
        if (bcmEntry != nullptr && (bcmEntry->m_category4c == 0xb || bcmEntry->m_category4c == 0xc)) {
            switch (MobGetBattleRuleMode(m_mob08)) {
            case 1:
            case 3:
                MobStatusHookNotify70000(MobStatusHook11A0(m_mob08));
                break;
            }
            MobFlags5C(m_mob08) |= 0x10u;
            Command* cmd = MobCommand(m_mob08);
            if (cmd != nullptr) {
                if (MobCheckSkillTransition(m_mob08, bcmEntry,
                                            reinterpret_cast<uint8_t*>(cmd) + 0xe10) == 0 &&
                    MobCheckSkillTransition(m_mob08, bcmEntry,
                                            reinterpret_cast<uint8_t*>(cmd) + 0xea0) == 0) {
                    MobFlags5C(m_mob08) &= ~0x10u;
                }
            }
            int bacId = 0x1db;
            if (bcmEntry->m_category4c == 0xc &&
                MobSubB10Check8630(reinterpret_cast<uint8_t*>(m_mob08) + 0xb10) != 0) {
                bacId = 0x1dc;
            }
            MobPlayAction(m_mob08, bacId);
        } else if (MobForcedBacId22DC(m_mob08) >= 0) {
            MobPlayAction(m_mob08, MobForcedBacId22DC(m_mob08));
            MobFlags54(m_mob08) |= 0x4000000u;
        } else if (IsMobLocal(m_mob08) != 0) {
            if ((bcmEntry->m_flags18 & 0x200u) != 0) {
                PlayLinkedAction(bcmEntry);
            } else if (TryCustomAction(MobGetActionMapper(m_mob08), m_mob08) == 0) {
                int bacId = MobResolveBcmBac(m_mob08, bcmEntry);
                MobPlayAction(m_mob08, bacId);
            }
        } else {
            IsRemoteSynced(m_mob08);
        }
    }

    if ((static_cast<unsigned int>(MobLockMode(m_mob08)) > 1u || MobLockTarget(m_mob08) == nullptr) &&
        MobPrevStateId(m_mob08) != MOB_STATE_SKILL && IsStickTilted(g_stickSkillTilt140f6e500) != 0) {
        auto* gbb = g_gbbMgr1415681b8;
        int blocked;
        if (MobGetSub1FD0A(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0) != nullptr && gbb != nullptr) {
            blocked = IsGrabPhase6(gbb);
        } else {
            blocked = 0;
        }
        if (!blocked) {
            Eva::EmVector tmpDir;
            Eva::EmVector faceDir = *MobGetMoveInputDir(&tmpDir, m_mob08);
            MobSetFaceDir(m_mob08, &faceDir, 0);
            MobTurnRate1CE0(m_mob08) = 0.5f;
        }
    }

    SkillAuraObj* aura = MobAuraA00(m_mob08);
    if (aura != nullptr) {
        if (bcmEntry->m_category4c == 0x0a && aura->m_active08 == 0 &&
            MobPrevStateId(m_mob08) == MOB_STATE_BOOST_DASH) {
            m_dashAuraActive2c = 1;
        }
        if (m_dashAuraActive2c == 0) {
            MobAuraStop(aura);
        }
    }

    if (bcmEntry != nullptr && (bcmEntry->m_flags1c & 0x60u) != 0) {
        if (MobPrevStateId(m_mob08) == MOB_STATE_JUMP) {
            SkillJumpStateView* js = MobJumpState15E8(m_mob08);
            m_jumpCarryActive30 = 1;
            *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(this) + 0x14) = js->m_timer14;
            m_jumpPhase34 = js->m_phase2c;
            m_jumpTableMode38 = js->m_mode30;
            m_jumpParam3c = js->m_param34;
        } else {
            m_jumpPhase34 = 0;
            m_jumpTableMode38 = 0;
            m_jumpCarryActive30 = 0;
        }
    } else {
        m_jumpCarryActive30 = 0;
        m_jumpPhase34 = 0;
        if (bcmEntry != nullptr && (bcmEntry->m_flags18 & 1u) != 0) {
            MobRevertTransform(m_mob08);
        }
    }

    if (IsReplayed(m_mob08) &&
        (MobNetFlags2774(m_mob08) & 0x10u) != 0) {
        m_jumpCarryActive30 = 1;
    }
    if (m_jumpCarryActive30 != 0) {
        MobJumpCarryFlag1880(m_mob08) = 1;
    }
    if (MobCurBacId(m_mob08) >= 0x5dc) {
        m_jumpCarryActive30 = 0;
    }

    // Deduct Ki, HP, and Stamina costs.
    if (bcmEntry != nullptr) {
        int hasOverride = 0;
        uint16_t overrideType;
        float overrideCost;
        if (bcmEntry->m_category4c == 0xb || bcmEntry->m_category4c == 0xc) {
            uint8_t* fileData =
                reinterpret_cast<uint8_t*>(FileLoaderGetData(g_fileLoader141568238, 2));
            if (fileData != nullptr) {
                uint32_t off = *reinterpret_cast<const uint32_t*>(fileData + 0x0c);
                const SkillCostTable* tbl =
                    reinterpret_cast<const SkillCostTable*>(fileData + off);
                if (tbl != nullptr) {
                    hasOverride = 1;
                    if (bcmEntry->m_category4c == 0xb) {
                        overrideType = tbl->m_typeB0;
                        overrideCost = static_cast<float>(tbl->m_costB0);
                    } else {
                        overrideType = tbl->m_typeC0;
                        overrideCost = static_cast<float>(tbl->m_costC0);
                    }
                }
            }
        }

        int infiniteKi = 0;
        if (g_battleMgr1415681c0 != nullptr) {
            infiniteKi = BattleMgrIsInfiniteKi(g_battleMgr1415681c0);
        }
        if ((MobFlags58(m_mob08) & 0x20000u) == 0 && infiniteKi == 0) {
            if (hasOverride != 0) {
                if (overrideType == 0 && overrideCost > 0.0f) {
                    MobConsumeKi(m_mob08, overrideCost, 1);
                }
            } else {
                float flatKi = static_cast<float>(bcmEntry->m_kiCost40);
                if (flatKi > 0.0f) {
                    MobConsumeKi(m_mob08, flatKi, 1);
                }
                if (bcmEntry->m_kiRatio44 > 0.0f) {
                    MobConsumeKi(m_mob08, bcmEntry->m_kiRatio44 * MobMaxKi10C(m_mob08), 1);
                }
            }
        }

        if ((MobFlags58(m_mob08) & 0x40000u) == 0) {
            if (hasOverride != 0) {
                if (overrideType == 1 && overrideCost > 0.0f) {
                    MobConsumeHp(m_mob08, overrideCost, 0.0f, 1);
                }
            } else {
                float flatHp = static_cast<float>(bcmEntry->m_hpCost42);
                if (flatHp > 0.0f) {
                    MobConsumeHp(m_mob08, flatHp, 0.0f, 1);
                }
                if (bcmEntry->m_hpRatio48 > 0.0f) {
                    MobConsumeHp(m_mob08, bcmEntry->m_hpRatio48 * MobCurHp100(m_mob08), 0.0f, 1);
                }
            }
        }

        if ((MobFlags58(m_mob08) & 0x80000u) == 0) {
            float scale = 1.0f;
            if (bcmEntry->m_unk08 != 0x8000u) {
                void* voiceMgr = GetBattleVoiceMgr();
                if (voiceMgr != nullptr) {
                    scale = GetSkillStaminaCostScale(voiceMgr, m_mob08);
                }
            }
            if (hasOverride != 0) {
                if (overrideType == 2 && scale * overrideCost > 0.0f) {
                    MobVCallDrainStamina(m_mob08, scale * overrideCost);
                }
            } else {
                float flatStam = static_cast<float>(bcmEntry->m_staminaCost54) * scale;
                if (flatStam > 0.0f) {
                    MobVCallDrainStamina(m_mob08, flatStam);
                }
                if (scale * bcmEntry->m_staminaRatio58 > 0.0f) {
                    MobVCallDrainStamina(m_mob08,
                                         scale * bcmEntry->m_staminaRatio58 * MobCurStamina16C(m_mob08));
                }
            }
        }
    }

    int kind = MobCharaKind40(m_mob08);
    if (kind == 1 || kind == 2) {
        MobFlags78(m_mob08) &= ~0x1000u;
    }

    if (IsGuardEventBac(MobCurBacId(m_mob08))) {
        NotifySkillEventCF0(g_guardEvent14157f0b8, m_mob08->GetIndex());
    }

    if (MobGetSkillCategory(m_mob08) < 0) {
        int mobIdx = m_mob08->GetIndex();
        int bac = MobCurBacId(m_mob08);
        if (static_cast<unsigned int>(bac - 0x12c) <= 0x6du) {
            NotifySkillEvent5F0(g_guardEvent14157f0b8, mobIdx);
        }
        if (IsUltimateEventBac(MobCurBacId(m_mob08))) {
            NotifySkillEventC30(g_guardEvent14157f0b8, mobIdx);
        }
    }

    if (MobCheckSkillTelemetry(m_mob08) != 0) {
        int mobIdx = m_mob08->GetIndex();
        int statA = MobGetSkillStatA(m_mob08);
        int statB = MobGetSkillStatB(m_mob08);
        int statC = MobGetSkillStatC(m_mob08);
        MobRecordSkillUsage(m_mob08, mobIdx, statC, statB, statA);
    } else if ((bcmEntry->m_flags18 & 0x1000000u) == 0) {
        int mobIdx = m_mob08->GetIndex();
        int slot = GetMobAction()->GetActiveSkillSlot();
        int tag = GetBcmEntryStatTag(bcmEntry);
        int statD = MobGetSkillStatD(m_mob08);
        MobRecordSkillUsage(m_mob08, mobIdx, statD, tag, slot);
    }

    m_rejectFlag44 = 0;
    if (IsMobLocal(m_mob08) != 0) {
        if (bcmEntry->m_rejectId53 != 0) {
            m_rejectFlag44 = bcmEntry->m_rejectId53;
        }
        if (m_rejectFlag44 != 0) {
            int id = m_rejectFlag44;
            auto* mgr = g_skillRejectMgr14157f970;
            int index = m_mob08->GetIndex();
            RegisterSkillRejectLock(mgr, id, index, 1,
                                    new (nullptr, -1, nullptr) CbReject<MobShareStateSkill>(
                                        this, &MobShareStateSkill::OnRejectCallback));
        }
    }

    if (IsShockState(MobPrevStateId(m_mob08))) {
        MobClearBadStatus(m_mob08, 0x0e);
        MobClearBadStatus(m_mob08, 0x0f);
        MobClearBadStatus(m_mob08, 0x10);
        if ((MobFlagsB0Byte(m_mob08) & 0x10u) != 0 || MobAuraA00(m_mob08)->m_value0c >= 0) {
            MobAuraUpdate810(MobAuraA00(m_mob08));
        }
    }
}

// 0x140134960
int MobShareStateSkill::IsRemoteSynced(Mob* mob) {
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return 1;
    }
    return 0;
}

// 0x140134990
int MobShareStateSkill::AssignSkillSeqId(Mob* mob) {
    if (mob == nullptr) {
        return 0;
    }
    Command* cmd = MobCommand(mob);
    if (cmd == nullptr) {
        return 0;
    }
    const CommandResult* res =
        reinterpret_cast<const CommandResult*>(reinterpret_cast<const uint8_t*>(cmd) + 0xea0);
    if (*reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(res) + 0x10) == nullptr) {
        return 0;
    }
    if (Command::IsResultTerminal(res) != 0) {
        ++g_skillTermSeqCounter1415804f8;
        if (g_skillTermSeqCounter1415804f8 <= 0) {
            g_skillTermSeqCounter1415804f8 += 1;
        }
    }
    MobSkillTermSeq6676(mob) = g_skillTermSeqCounter1415804f8;
    return 1;
}

// 0x140134a00
int MobShareStateSkill::OnUpdate(float dt) {
    if (m_seqAssigned40 == 0) {
        m_seqAssigned40 = AssignSkillSeqId(m_mob08);
    }

    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    if (MobStateShouldTickTimer(this) != 0) {
        float& timer = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(this) + 0x14);
        timer += dt;
    }

    if (MobCharaKind40(m_mob08) == 2 && MobVCallIsBossGuardBroken(m_mob08) != 0) {
        int next = (MobFlags54(m_mob08) & 0x30u) == 0 ? MOB_STATE_GUARD_BREAK : MOB_STATE_FLOAT_DOWN;
        m_exitState28 = next;
        return next;
    }

    int cancelState = CheckCancelTransition();
    if (cancelState != 0) {
        m_exitState28 = cancelState;
        return cancelState;
    }

    if (m_jumpCarryActive30 != 0) {
        if (GetMobAction()->IsActionAnimFinished(JumpTableId(m_jumpTableMode38)) != 0) {
            int next = CheckMovementOrIdle(0, 0);
            m_exitState28 = next;
            return next;
        }
    }

    int curBac = MobCurBacId(m_mob08);
    if (curBac == 0x1db || curBac == 0x1dc) {
        Command* cmd = MobCommand(m_mob08);
        if (cmd != nullptr) {
            cmd->ResetBcmState();
        }
        if (MobActionPtr(m_mob08)->IsCurrentAnimFinished() != 0) {
            return MOB_STATE_SKILL;
        }
        return 0;
    }

    if (curBac == 0x108 && MobActionPtr(m_mob08)->IsCurrentAnimFinished() != 0) {
        m_exitState28 = MOB_STATE_SKILL;
        return MOB_STATE_SKILL;
    }

    if (MobActionPtr(m_mob08)->IsCurrentAnimFinished() != 0) {
        int next = CheckMovementOrIdle(0, 0);
        m_exitState28 = next;
        return next;
    }

    curBac = MobCurBacId(m_mob08);
    if (IsRestBac(curBac)) {
        int next = CheckMovementOrIdle(0, 0);
        m_exitState28 = next;
        return next;
    }

    if (IsMobLocal(m_mob08) != 0 && static_cast<unsigned int>(MobLockMode(m_mob08)) <= 1u &&
        MobLockTarget(m_mob08) != nullptr && MobCheckDirSwitchEligible(m_mob08, curBac) != 0) {
        int canSwitch = 0;
        MobAction* act = GetMobAction();
        Command* cmd = MobCommand(m_mob08);
        if (cmd != nullptr) {
            int f0 = *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(act) + 0xf0);
            int f1 = *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(act) + 0xf4);
            if (CmdVCallCheckDirSwitch(cmd, f0, f1) != 0) {
                void* bacFile =
                    *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(act) + 0xb0);
                void* bacEntry =
                    *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(act) + 0xc0);
                if (bacFile != nullptr && bacEntry != nullptr) {
                    void* typeList = BacFindTypeList(bacFile, bacEntry, 7);
                    if (typeList != nullptr) {
                        SkillBacType7Item* items = BacGetTypeListItems(typeList, bacFile);
                        if (items != nullptr) {
                            int count = *reinterpret_cast<const int16_t*>(
                                reinterpret_cast<const uint8_t*>(typeList) + 2);
                            int curFrame = *reinterpret_cast<const int16_t*>(
                                reinterpret_cast<const uint8_t*>(act) + 0xd2);
                            for (int i = 0; i < count; ++i) {
                                const SkillBacType7Item* it = &items[i];
                                if (IsItemActive(it) &&
                                    static_cast<int>(it->m_start00) <= curFrame &&
                                    curFrame <= static_cast<int>(it->m_start00 + it->m_dur02)) {
                                    if ((it->m_flags08 & 0x204u) == 0x204u) {
                                        canSwitch = 1;
                                    }
                                }
                            }

                            if (canSwitch != 0) {
                                int newBac = -1;
                                if (IsStickTilted(g_stickDashTilt140f6e4f0) == 0) {
                                    if (static_cast<int>(g_dirSwitchBacFwd1415804e6) <= curBac &&
                                        curBac <= static_cast<int>(g_dirSwitchBacRight1415804f2)) {
                                        newBac = g_dirSwitchBacNeutral1415804e2;
                                    }
                                } else {
                                    Eva::EmVector tmpIn;
                                    Eva::EmVector inDir = *MobGetMoveInputDir(&tmpIn, m_mob08);
                                    Eva::EmVector fwd = MobForward1CD0(m_mob08);
                                    fwd.y = 0.0f;
                                    int rel = ClassifyRelativeDir4(&fwd, &inDir);
                                    switch (rel) {
                                    case 0:
                                        newBac = g_dirSwitchBacFwd1415804e6;
                                        break;
                                    case 1:
                                        newBac = g_dirSwitchBacBack1415804ea;
                                        break;
                                    case 2:
                                        newBac = g_dirSwitchBacLeft1415804ee;
                                        break;
                                    case 3:
                                        newBac = g_dirSwitchBacRight1415804f2;
                                        break;
                                    }
                                }

                                if (newBac >= 0 && newBac != act->m_actionIdB8) {
                                    *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(this) + 0x14) = 0;
                                    int resolved =
                                        ResolveDirSwitch(MobGetActionMapper(m_mob08), m_mob08, newBac);
                                    MobPlayAction(m_mob08, resolved);
                                    SkillBody4D8* body = MobBody4D8(m_mob08);
                                    if (body != nullptr) {
                                        uint8_t* motion =
                                            reinterpret_cast<uint8_t*>(body->GetMotionObj(-1));
                                        if (motion != nullptr) {
                                            float paramA = 0.0f;
                                            float paramB = 0.05f;
                                            ComputeMotionBlendParams(&paramA, &paramB);
                                            *reinterpret_cast<float*>(motion + 0x7c) = paramA;
                                            *reinterpret_cast<float*>(motion + 0x44) = paramB;
                                        }
                                        body->UpdateMotion(0.0f);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (m_dashAuraActive2c != 0) {
        if (IsStickTilted(g_stickDashTilt140f6e4f0) == 0) {
            SkillAuraObj* aura = MobAuraA00(m_mob08);
            if (aura != nullptr) {
                m_dashAuraActive2c = 0;
                MobAuraStop(aura);
            }
        }
        MobSetPitch(m_mob08, 0.0f, 0);
        UpdatePitchInput();
    }

    if (m_jumpCarryActive30 != 0) {
        if (GetMobAction()->IsCurrentActionInTable(JumpTableId(m_jumpTableMode38)) == 0 &&
            MobStateCheckJumpLanding(this, m_jumpPhase34, m_jumpParam3c) != 0) {
            if (m_jumpPhase34 == 0) {
                MobRevertTransform(m_mob08);
            } else if (MobCheckGroundContact(m_mob08, 0) != 0) {
                MobRevertTransform(m_mob08);
                m_jumpPhase34 = 0;
            }
            int landBac = MobActionPtr(m_mob08)->GetActionTableId(JumpTableId(m_jumpTableMode38), 0);
            MobPlayAction(m_mob08, landBac);
            Command* cmd = MobCommand(m_mob08);
            if (cmd != nullptr) {
                cmd->ResetBcmState();
            }
        }
    }

    return 0;
}

// 0x140134ff0: plays the action of the entry, or the variant that fits the way
// the fighter is moving around the locked-on target.
void MobShareStateSkill::PlayLinkedAction(const SkillBcmEntryView* entry) {
    Eva::EmVector velocity;
    {
        Eva::EmVector move;
        MobMoveToVelocity(m_mob08, &velocity, MobGetFrameMove(m_mob08, &move));
    }
    int bacId = entry->m_bacId20;
    int curBac = MobCurBacId(m_mob08);
    if (static_cast<unsigned int>(MobLockMode(m_mob08)) <= 1u && MobLockTarget(m_mob08) != nullptr &&
        LengthSq(velocity) > g_skillMoveMinSq140f666d4) {
        if (MobIsLinkedMoveBac(m_mob08, curBac) != 0) {
            if (bacId == g_dirSwitchBacNeutral1415804e2) {
                bacId = MobSwitchNeutralBac(m_mob08, curBac);
            } else {
                bacId = MobSwitchLinkedBac(m_mob08, curBac);
            }
        } else {
            int linked = MoveBacToDirSwitchBac(curBac);
            if (linked >= 0) {
                bacId = linked;
            } else if (MobPrevStateId(m_mob08) == 2) {
                if (MobHasLockOn(reinterpret_cast<uint8_t*>(m_mob08) + 0x400, LockTarget(m_mob08)) != 0) {
                    Eva::EmVector toTarget;
                    toTarget.v = _mm_sub_ps(MobAt<Eva::EmVector>(m_mob08, 0x440).v, MobAt<Eva::EmVector>(m_mob08, 0x430).v);
                    Eva::EmVector forward;
                    switch (ClassifyRelativeDir4(&toTarget, MobGetForward(m_mob08, &forward))) {
                    case 0:
                        bacId = MoveBacToDirSwitchBac(3);
                        break;
                    case 1:
                        bacId = MoveBacToDirSwitchBac(4);
                        break;
                    case 2:
                        bacId = MoveBacToDirSwitchBac(5);
                        break;
                    case 3:
                        bacId = MoveBacToDirSwitchBac(6);
                        break;
                    }
                } else {
                    bacId = MoveBacToDirSwitchBac(3);
                }
            }
        }
    }
    if (GetMobAction()->HasActionEntry(bacId) == 0) {
        bacId = entry->m_bacId20;
    }
    MobSetAirborne(m_mob08);
    if (bacId != curBac) {
        MobPlayAction(m_mob08, ResolveDirSwitch(MobGetActionMapper(m_mob08), m_mob08, bacId));
    }
}

// 0x1401351d0
void MobShareStateSkill::vf16() {
    std::memset(&m_exitState28, 0, sizeof(MobShareStateSkill) - sizeof(MobStateShareBase));
}

// 0x1401351f0: the lock of the running skill was rejected, so stop the skill.
void MobShareStateSkill::OnRejectCallback(int lockId) {
    if (MobAt<int>(m_mob08, 0x15c0) == MOB_STATE_SKILL && m_rejectFlag44 == lockId) {
        g_shotManager14157f960->Update(m_mob08, 0);
        MobStopSubEffects(g_vfxMgr141568368, &MobAt<uint8_t>(m_mob08, 0x9e0), 0xffffffffu, -1);
        MobAt<uint32_t>(m_mob08, 0x27c0) |= 0x800u;
        MobStopSkill(m_mob08, 1);
    }
}

// 0x140135270: rising and falling while a skill carries the dash along.
void MobShareStateSkill::UpdatePitchInput() {
    if (IsMobRemote(m_mob08) != 0) {
        return;
    }
    if (MobFlags78(m_mob08) & 0x1000u) {
        return;
    }
    Command* command = MobCommand(m_mob08);
    if (command == nullptr) {
        return;
    }
    if (command->vf06(BCM_BTN_DESCEND) != 0 ||
        (command->vf06(BCM_BTN_GUARD) != 0 && command->vf06(BCM_BTN_ASCEND) != 0)) {
        float pitch = WrapAngleRad(MobAt<float>(m_mob08, 0x1cb8));
        float ratio = Clamp01(FastFabs(pitch) / g_skillDashMaxPitch141487e10);
        float ease = 1.0f - ratio;
        pitch += ease * -0.4f;
        float height = MobHeight(m_mob08);
        if (pitch < 0.0f && height < 3.0f) {
            if (height < 0.25f) {
                pitch = 0.0f;
            } else {
                pitch *= (height - 0.25f) * (1.0f / 2.75f);
            }
        }
        float lowest = -g_skillDashMaxPitch141487e10;
        MobSetPitch(m_mob08, lowest > pitch ? lowest : pitch, 0);
    } else if (CanEnterJumpHeld() != 0) {
        float pitch = WrapAngleRad(MobAt<float>(m_mob08, 0x1cb8));
        float ratio = Clamp01(FastFabs(pitch) / g_skillDashMaxPitch141487e10);
        pitch += (1.0f - ratio) * 0.4f;
        MobSetPitch(m_mob08, pitch < g_skillDashMaxPitch141487e10 ? pitch : g_skillDashMaxPitch141487e10, 0);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
