// XG::Game::Battle::MobAction (Core Combat Pillar #2: BAC timeline & type-flag dispatcher)
#include "Game/Battle/MobAction.h"
#include "Game/Common/Fixed16.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Battle/MobCharge.h"
#include "Game/Battle/FpfMath.h"
#include "Eva/Skeleton.h"
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/MobSound.h"
#include "Game/Battle/MobStatsB0.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/MobTarget.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Vfx/IVfxOwner.h"
#include "Game/Vfx/Manager.h"
#include "Game/Common/Scene.h"
#include "XG/Heap.h"
#include "XG/MapWorld.h"

#include <cstring>
#include <float.h>
#include <math.h>
#include <regex>
#include <string>
#include <vector>
#include <xmmintrin.h>

// The target keeps the constructor of the expression as a function of its own
// (0x1400ed260).
extern template std::basic_regex<char>::basic_regex(const char*, std::regex_constants::syntax_option_type);

namespace XG {
namespace Eva {

class XGCORE_API AnimationSequencer {
public:
    unsigned int GetAnimationFrameNum(unsigned int animId) const;  // __imp_?GetAnimationFrameNum@AnimationSequencer@Eva@XG@@QEBAII@Z
};

}  // namespace Eva

namespace Game {
namespace Battle {

// ----------------------------------------------------------------------------
// External battle / BAC / Mob / Shot ABI views and helpers
// ----------------------------------------------------------------------------

struct BattleManagerView;
struct BattleCameraManagerView;
struct ShotManagerView;
struct HudManagerView;

// The type and the number of a skill.
struct MobSkillKey {
    void Clear() {
        m_type00 = 0xffff;
        m_id02 = 0xffff;
    }

    std::uint16_t m_type00;  // 0xffff: none
    std::uint16_t m_id02;
};

struct MobBodyAnimSeqHolder {
    unsigned char m_pad00[0x08];
    Eva::AnimationSequencer* m_animSeq08;  // +0x08
    unsigned char m_pad10[0x68];
    float m_curFrame78;                    // +0x78
    unsigned char m_pad7c[0x28];
    std::uint32_t m_flagsA4;               // +0xa4 (bit 2 = animation finished/looping)
};

// Parameters of BAC Type 0x12 kind 2.
struct PartPhysicsParam {
    PartPhysicsParam() {}

    int m_unk00;
    float m_unk04;
    float m_unk08;
    float m_unk0c;
    int m_flag10;
};

// Minimal vtable-slot view of MobBody (Mob + 0x4d8)
struct MobBodyView {
    virtual void* slot_00() = 0;
    unsigned char m_pad[0x08];

    void PlayAnim(int bank, const void* playParam, int flag) {
        typedef void (*Fn)(MobBodyView*, int, const void*, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0xa0 / 8])(this, bank, playParam, flag);
    }
    void StopAnim() {
        typedef void (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0xb0 / 8])(this);
    }
    void ResetVisual168() {
        typedef void (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x168 / 8])(this);
    }
    void ResetVisual170() {
        typedef void (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x170 / 8])(this);
    }
    int GetCharaCodeF0() {
        typedef int (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0xf0 / 8])(this);
    }
    void SetPartPhysics180(const PartPhysicsParam* param, int partId) {
        typedef void (*Fn)(MobBodyView*, const PartPhysicsParam*, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x180 / 8])(this, param, partId);
    }
    void RestorePartPhysics188(int partId) {
        typedef void (*Fn)(MobBodyView*, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x188 / 8])(this, partId);
    }
    void PushPart190(const Eva::EmVector* force, float strength, int partId) {
        typedef void (*Fn)(MobBodyView*, const Eva::EmVector*, float, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x190 / 8])(this, force, strength, partId);
    }
    void SuspendPartPhysics198(int partId, float frames) {
        typedef void (*Fn)(MobBodyView*, int, float);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x198 / 8])(this, partId, frames);
    }
    void GetSlotPosition210(Eva::EmVector* out, int slot) {
        typedef void (*Fn)(MobBodyView*, Eva::EmVector*, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x210 / 8])(this, out, slot);
    }
    void GetBoneMatrix240(Eva::EmMatrix* out, int bone) {
        typedef void (*Fn)(MobBodyView*, Eva::EmMatrix*, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x240 / 8])(this, out, bone);
    }
    int GetNodeOfBone208(int bone) {
        typedef int (*Fn)(MobBodyView*, int);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x208 / 8])(this, bone);
    }
    const Eva::Skeleton* GetSkeleton530() {
        typedef const Eva::Skeleton* (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x530 / 8])(this);
    }
    int UsesAltScale350(int bank) {
        typedef int (*Fn)(MobBodyView*, int);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x350 / 8])(this, bank);
    }
    void SetTimeScale(float scale) {
        typedef void (*Fn)(MobBodyView*, float);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x298 / 8])(this, scale);
    }
    int GetSpecialEanBank2B8() {
        typedef int (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x2b8 / 8])(this);
    }
    int GetOwnerSlot2C8() {
        typedef int (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x2c8 / 8])(this);
    }
    int GetTransformMode2D0() {
        typedef int (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x2d0 / 8])(this);
    }
    MobBodyAnimSeqHolder* GetAnimSeqHolder(int bank) {
        typedef MobBodyAnimSeqHolder* (*Fn)(MobBodyView*, int);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x340 / 8])(this, bank);
    }
    int IsMainAnimLayer(unsigned int eanType) {
        typedef int (*Fn)(MobBodyView*, unsigned int);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x348 / 8])(this, eanType);
    }
    void Update28(float arg) {
        typedef void (*Fn)(MobBodyView*, float);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x28 / 8])(this, arg);
    }
    void ChangePartSet1D0(int partSet, int arg, float frames) {
        typedef void (*Fn)(MobBodyView*, int, int, float);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x1d0 / 8])(this, partSet, arg, frames);
    }
    float GetTimeScale2A0() {
        typedef float (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vt[0x2a0 / 8])(this);
    }
    void SetMaterialValue470(int a, int b, int c, const void* value, int arg) {
        typedef void (*Fn)(MobBodyView*, int, int, int, const void*, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x470 / 8])(this, a, b, c, value, arg);
    }
    void SaveMaterialValue478(int a, int b, int c, int arg) {
        typedef void (*Fn)(MobBodyView*, int, int, int, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x478 / 8])(this, a, b, c, arg);
    }
    void SetPartInvisibility(int partId, int invisible) {
        typedef void (*Fn)(MobBodyView*, int, int);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x378 / 8])(this, partId, invisible);
    }
    void ResetVisual480() {
        typedef void (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x480 / 8])(this);
    }
    void ResetVisual488() {
        typedef void (*Fn)(MobBodyView*);
        void** vt = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vt[0x488 / 8])(this);
    }
};

// Random numbers of a fighter.
struct MobRandomView {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual unsigned int Next() = 0;  // +0x18
};

struct MobSkillSlotView {
    unsigned char m_pad00[0x0a];
    std::uint16_t m_id0a;      // +0x0a
    std::uint32_t m_flags0c;   // +0x0c (0xf00 = kind of the skill)
    unsigned char m_pad10[0x26];
    std::uint16_t m_type36;    // +0x36
};

struct MobSub11B8Inner {
    void* m_target00;
};
struct MobSub11B8 {
    unsigned char m_pad00[0x08];
    MobSub11B8Inner* m_inner08;
};

// Darkens the stage around a fighter (GUESS: name).
struct MobDarkness {
    MobDarkness() : m_active00(0), m_value04(0.0f), m_value08(0.0f), m_kind0c(0) {}

    int m_active00;
    float m_value04;
    float m_value08;
    int m_kind0c;
};

struct MobSub6430 {
    void ClearDarkness() {
        m_unkb8 = 0;
        m_unkc0 = 0;
    }
    MobDarkness& Darkness() { return *reinterpret_cast<MobDarkness*>(&m_unkb8); }

    unsigned char m_pad00[0x18];
    std::uint32_t m_unk18;       // darkens the stage
    int m_unk1c;                 // +0x1c
    unsigned char m_pad20[0x8c];
    float m_unkac;               // +0xac
    unsigned char m_padb0[0x08];
    std::uint64_t m_unkb8;       // +0xb8, a MobDarkness
    std::uint64_t m_unkc0;
};

struct CharaParamView {
    unsigned char m_pad00[0x160];
    int m_costume160;
};

struct CharaScaleRecord {
    int m_costume00;
    float m_scale04;       // +0x04 base form
    float m_scale08;       // +0x08 while a skill action runs
    float m_altScale0c;    // +0x0c
};

struct MobCommandView {
    unsigned char m_pad00[0xd50];
    const void* m_unkD50;       // +0xd50
    unsigned char m_padd58[0x150];
    const void* m_bcmFileEa8;   // +0xea8
    const void* m_bcmEntryEb0;  // +0xeb0
    unsigned char m_padeb8[0x6c];
    std::int16_t m_stageF24;    // +0xf24, how far the button was charged (GUESS: name)
};

struct MarkerView {
    unsigned char m_pad00[0xd0];
    Eva::EmVector m_posD0;  // +0xd0
};

static __forceinline const Eva::EmVector* GetPointPos(MobPointSource* point) {
    typedef const Eva::EmVector* (*Fn)(MobPointSource*);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(point))[0x58 / 8])(point);
}

struct MobView;

// A type 0x1f item that runs for a mob (Mob + 0x1a58).
struct MobActiveItem {
    MobActiveItem(int leaving, const BacType1F* item) : m_leaving00(leaving), m_item08(item) {}

    int m_leaving00;
    const BacType1F* m_item08;
};

// Throw link between two mobs (Mob + 0xa10).
struct MobThrowLink {
    struct Bind {
        int m_active00;
        unsigned char m_pad04[0x2c];
    };
    unsigned char m_pad00[0x10];
    MobView* m_owner10;          // +0x10
    unsigned char m_pad18[0x08];
    MobView* m_partner20;        // +0x20
    unsigned char m_pad28[0x18];
    std::uint16_t m_role40;      // +0x40, 1 or 2 while the two are joined (GUESS: name)
    unsigned char m_pad42[0x0e];
    Bind m_binds50[2];           // +0x50
    int m_nextActionB0;          // +0xb0
    int m_unkB4;                 // +0xb4
    std::uint32_t m_flagsB8;     // +0xb8
    unsigned char m_padBC[0x18];
    float m_valueD4;             // +0xd4
    int m_valueD8;               // +0xd8
    unsigned char m_padDC[0x24];
};
static_assert(sizeof(MobThrowLink) == 0x100, "MobThrowLink size");

// A shot of a skill slot (Mob + 0x18a0).
struct MobShotSlot {
    void* m_shot00;
    void* m_shown08;
    void* m_unk10;
};

struct MobComboView {
    unsigned char m_pad00[0x4c];
    int m_count4c;  // +0x4c
};

struct AuraView {
    unsigned char m_pad00[0x0c];
    int m_value0c;  // +0x0c
};

struct MobPhysicsView {
    virtual void vf00() = 0;
    virtual int GetKind() = 0;  // +0x08; 2: XG::Game::Battle::PhysVarChar
};

struct MobView {
    void** m_vtable;                         // +0x0000
    unsigned char m_pad0008[0x38];
    int m_kind40;                            // +0x0040
    int m_slotIndex44;                       // +0x0044
    unsigned char m_pad0048[0x0c];
    std::uint32_t m_flags54;                 // +0x0054
    std::uint32_t m_flags58;                 // +0x0058
    std::uint32_t m_flags5c;                 // +0x005c
    std::uint32_t m_flags60;                 // +0x0060
    std::uint32_t m_flags64;                 // +0x0064
    std::uint32_t m_flags68;                 // +0x0068
    unsigned char m_pad006c[0x08];
    std::uint32_t m_flags74;                 // +0x0074
    unsigned char m_pad0078[0x14];
    int m_value8c;                           // +0x008c
    unsigned char m_random90[0x20];          // +0x0090 (MobRandomView)
    std::uint8_t m_flagsB0;                  // +0x00b0
    unsigned char m_pad00b1[0x0b];
    int m_charaCodeBC;                       // +0x00bc
    unsigned char m_pad00c0[0x1a8];
    struct SkillEntryPair {
        MobSkillSlotView* m_skill;
        void* m_unk08;
    };
    SkillEntryPair m_skills268[9];           // +0x0268
    unsigned char m_pad02f8[0x138];
    Eva::EmVector m_center430;               // +0x0430
    Eva::EmVector m_targetPos440;            // +0x0440 (GUESS: name)
    Eva::EmVector m_targetPos450;            // +0x0450 (GUESS: name)
    unsigned char m_pad0460[0x70];
    CharaParamView** m_param4d0;             // +0x04d0
    MobBodyView* m_body4d8;                  // +0x04d8
    void* m_unk4e0;                          // +0x04e0
    void* m_command4e8;                      // +0x04e8 (XG::Game::Battle::Command*)
    const BdmFile* m_cmnBdm4f0;              // +0x04f0
    const BdmFile* m_charaBdm4f8;            // +0x04f8
    const BdmFile* m_skillBdm500[9];         // +0x0500
    unsigned char m_pad0548[0x490];
    MobSound* m_sound9d8;                    // +0x09d8
    Vfx::IVfxOwner m_vfxOwner9e0;            // +0x09e0
    unsigned char m_pad09e8[0x08];
    XG::Game::Battle::MobCharge* m_chargeA9f0;         // +0x09f0
    XG::Game::Battle::MobCharge* m_chargeB9f8;         // +0x09f8
    void* m_auraCtrlA00;                     // +0x0a00
    unsigned char m_pad0a08[0x08];
    MobThrowLink m_throwLinkA10;             // +0x0a10
    unsigned char m_throwCtrlB10[0x10];      // +0x0b10
    unsigned char m_pad0b20[0x698];
    MobSub11B8* m_sub11b8;                   // +0x11b8
    void* m_skillSeal11c0;                   // +0x11c0 (MobSkillSeal)
    unsigned char m_pad11c8[0x08];
    MobAction m_action11d0;                  // +0x11d0..+0x15bf
    int m_state15c0;                         // +0x15c0
    int m_prevState15c4;                     // +0x15c4
    unsigned char m_pad15c8[0x2b8];
    int m_value1880;                         // +0x1880
    unsigned char m_pad1884[0x1c];
    MobShotSlot m_shots18a0[9];              // +0x18a0
    unsigned char m_pad1978[0xe0];
    std::vector<MobActiveItem> m_items1a58;  // +0x1a58
    Eva::EmVector m_pos1a70;                 // +0x1a70
    unsigned char m_pad1a80[0x10];
    Eva::EmVector m_vel1a90;                 // +0x1a90
    Eva::EmVector m_vel1aa0;                 // +0x1aa0
    unsigned char m_pad1ab0[0x200];
    float m_yaw1cb0;                         // +0x1cb0
    unsigned char m_pad1cb4[0x04];
    float m_pitch1cb8;                       // +0x1cb8
    unsigned char m_pad1cbc[0x14];
    Eva::EmVector m_dir1cd0;                 // +0x1cd0
    unsigned char m_pad1ce0[0x138];
    const MobComboView* m_combo1e18;         // +0x1e18
    MobView* m_link1e20;                     // +0x1e20
    unsigned char m_pad1e28[0x20];
    float m_value1e48;                       // +0x1e48
    unsigned char m_pad1e4c[0x4c];
    float m_frames1e98;                      // +0x1e98
    int m_kind1e9c;                          // +0x1e9c
    float m_frames1ea0;                      // +0x1ea0
    unsigned char m_pad1ea4[0x6c];
    int m_value1f10;                         // +0x1f10
    int m_value1f14;                         // +0x1f14
    unsigned char m_pad1f18[0xb8];
    unsigned char m_target1fd0[0x50];        // +0x1fd0 (MobTarget, goes on after the lock target)
    MobView* m_lockTarget2020;               // +0x2020
    int m_targetPart2028;                    // +0x2028
    unsigned char m_pad202c[0x108];
    std::uint32_t m_targetMode2134;          // +0x2134
    unsigned char m_pad2138[0x08];
    int m_targetLocked2140;                  // +0x2140
    unsigned char m_pad2144[0x194];
    float m_effectTilt22d8;                  // +0x22d8
    unsigned char m_pad22dc[0x24];
    int m_value2300;                         // +0x2300
    unsigned char m_pad2304[0x574];
    int m_value2878;                         // +0x2878
    unsigned char m_pad287c[0x3b64];
    int m_action63e0;                        // +0x63e0, action that follows (GUESS: names)
    int m_skillSlot63e4;                     // +0x63e4
    unsigned char m_pad63e8[0x48];
    MobSub6430 m_sub6430;                    // +0x6430
    unsigned char m_pad64f8[0x17c];
    std::uint16_t m_unk6674;                 // +0x6674
    unsigned char m_pad6676[0x12];
    MobSkillKey m_skill6688;                 // +0x6688

    Eva::EmVector GetPos() const { return m_pos1a70; }
    MobStatsB0* GetStats() { return reinterpret_cast<MobStatsB0*>(&m_flagsB0); }
    MobTarget* GetTarget() { return reinterpret_cast<MobTarget*>(m_target1fd0); }
    // The fighter that is aimed at, as in MobTarget::GetTarget.
    MobView* GetLockTarget() const { return m_targetMode2134 <= 1u ? m_lockTarget2020 : nullptr; }
    // Factors of what the fighter takes (GUESS: names).
    float GetBlowDefence() { return GetStats()->Func117E00(m_slotIndex44, 0); }
    float GetBlastDefence() { return GetStats()->Func117F90(m_slotIndex44, 0); }
    float GetSkillBlowDefence() {
        const int index = m_slotIndex44;
        return GetStats()->Func118080(index, GetSkillSlot(), 0);
    }
    float GetSkillBlastDefence() {
        const int index = m_slotIndex44;
        return GetStats()->Func118220(index, GetSkillSlot(), 0);
    }
    int GetSkillSlot() const;         // 0x1400c8700
    int GetFormKind() const;          // 0x1400c8bb0
    int GetRunningSkillKind() const;  // 0x1400c8740
    void SetPitch(float pitch, int arg);  // 0x1400e7950
    int IsProjectileBlocked208() {
        typedef int (*Fn)(MobView*);
        return reinterpret_cast<Fn>(m_vtable[0x208 / 8])(this);
    }
    int IsDown1F0() {
        typedef int (*Fn)(MobView*);
        return reinterpret_cast<Fn>(m_vtable[0x1f0 / 8])(this);
    }
    void Disappear1F8() {
        typedef void (*Fn)(MobView*);
        reinterpret_cast<Fn>(m_vtable[0x1f8 / 8])(this);
    }
    void Appear200(int arg) {
        typedef void (*Fn)(MobView*, int);
        reinterpret_cast<Fn>(m_vtable[0x200 / 8])(this, arg);
    }
    int IsGuardBroken100(int arg) {
        typedef int (*Fn)(MobView*, int);
        return reinterpret_cast<Fn>(m_vtable[0x100 / 8])(this, arg);
    }
    void TakeStaminaDamage278(float damage, MobView* attacker, int arg3, int arg4, int arg5) {
        typedef void (*Fn)(MobView*, float, MobView*, int, int, int);
        reinterpret_cast<Fn>(m_vtable[0x278 / 8])(this, damage, attacker, arg3, arg4, arg5);
    }
    void SetInvulnerability270(int type, unsigned int flags) {
        typedef void (*Fn)(MobView*, int, unsigned int);
        reinterpret_cast<Fn>(m_vtable[0x270 / 8])(this, type, flags);
    }
};

static_assert(offsetof(MobView, m_body4d8) == 0x4d8, "MobView::m_body4d8");
static_assert(offsetof(MobView, m_throwCtrlB10) == 0xb10, "MobView::m_throwCtrlB10");
static_assert(offsetof(MobView, m_action11d0) == 0x11d0, "MobView::m_action11d0");
static_assert(offsetof(MobView, m_lockTarget2020) == 0x2020, "MobView::m_lockTarget2020");
static_assert(offsetof(MobView, m_skill6688) == 0x6688, "MobView::m_skill6688");
static_assert(offsetof(MobView, m_shots18a0) == 0x18a0, "MobView::m_shots18a0");
static_assert(offsetof(MobView, m_value1f10) == 0x1f10, "MobView::m_value1f10");
static_assert(offsetof(MobView, m_action63e0) == 0x63e0, "MobView::m_action63e0");

struct AwokenSub4A80 {
    unsigned char m_pad00[0x34];
    int m_active34;                          // +0x34
    unsigned char m_pad38[0x6b0];
    std::uint8_t m_flag6e8;                  // +0x6e8
};

struct BattleSubD548 {
    unsigned char m_pad00[0x178];
    int m_unk178;                            // +0x178
};

struct BattleManagerView {
    unsigned char m_pad00[0x7c];
    int m_unk7c;                             // +0x7c
    int m_mode80;                            // +0x80
    unsigned char m_pad84[0x39d4];
    MobView* m_mobs3a58[14];                 // +0x3a58
    unsigned char m_pad3ac8[0xf98];
    void* m_unk4a60;                         // +0x4a60
    unsigned char* m_unk4a68;                // +0x4a68
    unsigned char m_pad4a70[0x10];
    AwokenSub4A80* m_awoken4a80;             // +0x4a80
    unsigned char m_pad4a88[0x30];
    void* m_events4ab8;                      // +0x4ab8
    unsigned char m_pad4ac0[0x308];
    unsigned char m_combination4dc8[8];      // +0x4dc8 (CombinationManager, goes on)
    unsigned char m_pad4dd0[0x7e00];
    int m_unkcbd0;                           // +0xcbd0
    unsigned char m_padcbd4[0x974];
    BattleSubD548* m_unkd548;                // +0xd548
};
static_assert(offsetof(BattleManagerView, m_unkd548) == 0xd548, "BattleManagerView::m_unkd548");

// The part of Game::Quest::QSTResourceManager that is used here.
struct QuestResourceView {
    unsigned char m_pad00[0x28];
    MapWorld* m_map28;                       // +0x28
};

// Objects of a quest that can be aimed at (GUESS: name).
struct QuestTargetView {
    unsigned char m_pad00[0xaa0];
    std::vector<int> m_objectsAa0;           // +0xaa0
};

// Actor of the shot manager.
struct ShotActorView {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03(std::uint32_t options, std::uint16_t frames, int effectId) = 0;  // +0x18
};

// GUESS: collects what one effect creates (0x18 bytes, all zero at first).
struct EffectList {
    void* m_unk00;
    void* m_unk08;
    void* m_unk10;
};

struct AnimPlayParam {
    std::uint32_t m_unk00;                   // +0x00
    float m_startFrame04;                    // +0x04
    float m_endFrame08;                      // +0x08
    float m_loopFrame0c;                     // +0x0c
    float m_unk10;                           // +0x10
    float m_speed14;                         // +0x14
    float m_unk18;                           // +0x18
    float m_blendTime1c;                     // +0x1c
    std::uint32_t m_flags20;                 // +0x20
    std::uint32_t m_unk24;                   // +0x24
};
static_assert(sizeof(AnimPlayParam) == 0x28, "AnimPlayParam size");

struct HomingParam {
    std::uint16_t m_type00;                  // +0x00
    std::uint16_t m_flags02;                 // +0x02
    float m_speed04;                         // +0x04
    int m_unk08;                             // +0x08
    int m_unk0c;                             // +0x0c
    int m_unk10;                             // +0x10
    unsigned char m_pad14[0x0c];             // +0x14..+0x1f
    Eva::EmVector m_offset20;                // +0x20
};
static_assert(sizeof(HomingParam) == 0x30, "HomingParam size");

struct MobCbObjC8A70 {
    void** m_vtable;
    void Invoke40(MobView* mob, float param) {
        typedef void (*Fn)(MobCbObjC8A70*, MobView*, float);
        reinterpret_cast<Fn>(m_vtable[0x40 / 8])(this, mob, param);
    }
};

// External functions (resolved in DBXV2.exe)
extern BattleManagerView* g_battleManager_1415681c0;
extern void* g_charaDb_141568308;
extern BattleCameraManagerView* g_battleCamMgr_14157f168;
extern ShotManagerView* g_shotManager_14157f960;
extern HudManagerView* g_hudManager_14157f0b8;
extern int g_bacSlotBaseIds_14157f988[15];
extern const int g_actionTableNormal_141487bd0[16];
extern const int g_actionTableAlt_141487c10[16];
extern void** g_actionAuxBegin_141587a58;
extern void** g_actionAuxEnd_141587a60;
extern const BacEntry g_emptyBacEntry_140f6c648;
extern QuestResourceView* g_questResources_14157f160;
extern void* g_avatarData_141568240;
extern void* g_missionRecord_1415681b8;
extern void* g_overlimitEvent_14157fa08;
extern QuestTargetView* g_questTargets_1415827e8;


extern const float g_mob_turn_min;  // dat_141487c7c, a hundredth of a degree

void GetEulerAngles(const Eva::EmQuat* rotation, float* pitch, float* yaw, float* roll);  // 0x1400afb10

// External helper declarations
extern "C" {
int sub_140092800(void* unk);
int sub_140092950(void* unk);
const BacEntry* sub_140195cb0(const BacFile* bac);
const BacTypeList* sub_1400bdfe0(const BacFile* bac, const BacEntry* entry, int bacType);
const void* sub_140195cf0(const BacTypeList* list, const BacFile* bac);
int sub_1400bdc10(int prevFrame, int curFrame, const BacItemHeader* item, int endFrame);
void sub_1400bdc80(float* outA, const float* inB);
AnimPlayParam* sub_1400bde60(AnimPlayParam* out, const BacType00Animation* item, MobView* mob, int frame);
int sub_140108600(void* throwCtrl);
MobView* sub_140107470(void* throwCtrl);
MobView* sub_1401074a0(void* throwCtrl);
int sub_140155e70(BattleManagerView* mgr);
int sub_140155dd0(BattleManagerView* mgr);
MobView* sub_1400b9210(BattleCameraManagerView* cam);
int sub_1400b93e0(BattleCameraManagerView* cam, MobView* mob);
void sub_1400b9740(BattleCameraManagerView* cam, MobView* mob);
void sub_1400b8bb0(BattleCameraManagerView* cam, const void* camItem, MobView* mob);
int sub_1400d0230(MobView* mob);
int sub_140181aa0(AwokenSub4A80* awoken);
void sub_140184000(AwokenSub4A80* awoken, MobBodyView* body);
int sub_1400c92a0(MobView* mob);
void sub_14028b8f0(MobBodyAnimSeqHolder* seq, float frame);
int sub_14001fa10(const BacItemHeader* item);
int sub_140121020(MobView* mob);
int sub_1401f7480(const void* cmdResult);  // Command::IsResultTerminal
const Eva::EmVector* sub_1400c8550(MobView* mob, Eva::EmVector* outDir);
struct TimeScaleState;
void sub_1400f42f0(MobAction* self, int index);  // adds the state of an item
TimeScaleState* sub_1400f4bc0(MobAction* self, int index);  // finds the state of an item
void* sub_14025d420(ShotManagerView* mgr, const BacType09Projectile* item, MobView* owner, MobView* target, int unk);
unsigned int sub_14025d620(ShotManagerView* mgr, int bank, int bsaId, MobView* owner);
void sub_1400f69d0(MobView* mob, void* shot, int skillSlot);
void sub_140157fc0(BattleManagerView* mgr, int mobSlot, void* shot);
void sub_140179750(HudManagerView* hud, int mobSlot);
void sub_140102af0(void* auraCtrl, unsigned int auraType, unsigned int flags);
void sub_1400d55c0(MobView* mob);
void sub_1400d72e0(MobView* mob, const HomingParam* param);
void sub_1400d1a10(MobView* mob, unsigned int faceType, unsigned int arg0c, unsigned int arg0e,
                   int arg10, int arg14, float arg18, float arg1c, int unk);
void sub_1400d7130(MobView* mob, const float* val);
void sub_1402a02a0(void* subObj, int kind, int enable);
MobCbObjC8A70* sub_1400c8a70(MobView* mob);
int sub_1400f5790(MobAction* self, int actionId);
void* sub_140064940();
void sub_1400653c0(void* evtBus, MobView* mob, int evtId, int arg3, int arg4);
int sub_140120520(MobView* mob);
void sub_1400d2470(MobView* mob, const BacType02Movement* mv, float dtSec);
void sub_140096150(const MobView* mob, Eva::EmMatrix* out);  // world matrix of the mob
Eva::EmMatrix* sub_1400a85b0(Eva::EmMatrix* out, float x, float y, float z);  // rotation from angles
void* sub_14086a7d0(void* db);
const CharaScaleRecord* sub_14085c850(void* table, int charaCode, int costume);
int sub_1400c87a0(const MobView* mob);  // running skill slot or -1
int sub_140195e60(const void* bcmFile, const void* bcmEntry);  // index of a BCM entry
void sub_14010da60(MobThrowLink* link, int bind, std::uint16_t boneA, std::uint16_t boneB,
                   const Eva::EmVector* offset, std::uint32_t flags);
void sub_14010daf0(MobThrowLink* link, bool enable);
void sub_140140210(void* obj, int arg);
const BacType00Animation* sub_1400f4ea0(MobAction* self, int bank, int frame);
void sub_14028b960(MobBodyAnimSeqHolder* seq, int enable, float start, float end);
void sub_14028b9c0(MobBodyAnimSeqHolder* seq, int enable, float start, float end);
void sub_140106ef0(void* throwCtrl, int side);
void sub_140109a60(void* throwCtrl, int a, int b);
void sub_140109a90(void* throwCtrl, int side, std::uint16_t bone, int mode, std::uint16_t unk, const Eva::EmVector* offset,
                   std::uint32_t flags, int flag4, int flag8);
void sub_140109d60(void* throwCtrl, int enable);
void sub_140109d70(void* throwCtrl, int enable);
void sub_140963c00(Vfx::Manager* mgr, const MobVfxParam* param, int bank, int id, std::uint32_t options, std::uint16_t frames);
ShotActorView* sub_14025d5c0(ShotManagerView* mgr, int bank, int bsaId, MobView* owner, int index);
int sub_1400b9420(BattleCameraManagerView* cam, MobView* mob);  // IsWatching
int sub_1400b9460(BattleCameraManagerView* cam);                // IsFlag2
int sub_1400b93a0(BattleCameraManagerView* cam, MobView* mob);  // IsShown
int sub_1400b9480(BattleCameraManagerView* cam, MobView* mob);  // IsSubject
int sub_1400b9450(BattleCameraManagerView* cam);                // IsVersus
MobView* sub_1400b91a0(BattleCameraManagerView* cam, int side);  // GetVersusMob
void sub_1400b9cf0(BattleCameraManagerView* cam, const BacType0ACamera* item, MobView* mob);  // PlayBoth
void sub_1400b9d90(BattleCameraManagerView* cam, const BacType0ACamera* item, MobView* mob, MobView* target, int frame,
                   const BacType1ACameraExtra* extra, void* body, void* seq, void* action);  // StartEventBoth
int sub_140155f80(BattleManagerView* mgr);                      // IsSplitScreen
void sub_140157cc0(BattleManagerView* mgr, int off);            // SetFlag13Off
int sub_1400d0210(MobView* mob);                                // IsLocal
int sub_1400d0310(const MobView* mob);                          // GetValue2304
int sub_1402793e0(MobView* mob);
int sub_140120b10(MobView* mob, const MobView* other);          // IsCombiWith
int sub_140120410(MobView* mob, Eva::EmVector* out);            // GetTargetPos
const int* sub_14027a330(void* table, int index);               // FindEntry
int sub_1401827e0(AwokenSub4A80* awoken);
void sub_140182900(AwokenSub4A80* awoken, EffectList* const* list);
int sub_140086cb0(BattleManagerView* mgr);
const void* sub_140279a10(const char* name, MapWorld* map, Eva::EmVector* pos, Eva::EmVector* dir);
void sub_1400d9290(MobView* mob, const Eva::EmVector* pos, int arg);  // SetPos
void sub_1400d8e90(MobView* mob, const Eva::EmVector* dir, int arg);  // SetDir
void sub_1400d8ef0(MobView* mob, float yaw, int arg);                 // SetYaw
int sub_140064490(void* events, int arg1, MobView* mob, MobView* owner, std::uint16_t role, const MobSkillSlotView* skill,
                  int arg6);
float sub_1400646f0(void* events, MobView* mob, MobView* attacker);
void sub_1400657a0(void* events, MobView* mob, MobView* owner, float damage, int hits);
void sub_1400687b0(void* events, int id, MobView* mob, int voice);
void sub_140069a50(void* events, MobView* mob, MobView* owner, int arg3, int skillId);
void sub_14006cd50(int event, int id);
void sub_140077b10(Eva::EmVector* dir);  // makes it a unit vector
void sub_140078380(MobView* mob, MobView* target, int arg);  // aims at a fighter
int sub_140092050(void* rules);
int sub_1400b9260(BattleCameraManagerView* cam, const void* camera);  // GetIndex
void sub_1400b9a90(BattleCameraManagerView* cam, float a, float b, float c, float d, float e);  // Divide
void sub_1400b9bc0(BattleCameraManagerView* cam);                     // EndDivide
float sub_1400baa00(MobView* mob);
float sub_1400baa30(MobView* mob);
float sub_1400baa60(MobView* mob);
float sub_1400baa90(MobView* mob);
int sub_1400bae60(MobView* mob);
void sub_1400bafe0(MobView* mob);
void sub_1400c0c90(MobView* mob, float ki, int arg);                  // AddKi
void sub_1400c0e00(MobView* mob, float health);                       // Heal
void sub_1400c2ee0(MobView* mob, int on, int arg, float value);       // SetRequest
void sub_1400c2f10(MobView* mob, int on, float value);                // SetAimRequest
void sub_1400c3be0(MobView* mob, int action);                         // PlayAction
void sub_1400c44b0(MobView* mob, int partSet, int arg);               // SetPartSet
void sub_1400c4570(MobView* mob, int state);                          // ChangeState
int sub_1400c6ae0(MobView* mob, float damage, float arg2, int arg3, int heals, int arg5, int arg6);  // Damage
float sub_1400c7fd0(const MobView* mob);                              // GetValue6694
int sub_1400c8670(const MobView* mob);                                // GetOverrideSlot
int sub_1400c8770(MobView* mob);                                      // Func0C8770
int sub_1400c8840(const MobView* mob);                                // GetFormVoice
int sub_1400c98d0(const MobView* mob);                                // GetValue66d0
void sub_1400c9a20(MobView* mob, int arg1, int arg2);                 // RevertForm
void sub_1400ca320(MobView* mob, int partSet, int arg2, int voice, int arg4, int stage, int arg6, float value);  // StartForm
int sub_1400cffe0(MobView* mob);                                      // Func0CFFE0
void sub_1400d4a20(MobView* mob, MobView* by);                        // Revive
void sub_1400d5590(MobView* mob);                                     // ClearValue6694
void sub_1400d5630(MobView* mob);                                     // RestoreRadius
void sub_1400d6f60(MobView* mob);                                     // Func0D6F60
void sub_1400d7100(MobView* mob, float value);                        // SetValue6638
void sub_1400d7110(MobView* mob, float value);                        // SetSwayCost
void sub_1400d86c0(MobView* mob, int value);                          // SetValue63e8
void sub_1400d8d60(MobView* mob, const MobView* other, int slot);     // SetHitSkill
void sub_1400d95e0(MobView* mob, float value);                        // SetValue1f3c
void sub_1400d9610(MobView* mob, int value);                          // SetValue1f40
void sub_1400d9910(MobView* mob);                                     // ClearRadius
void sub_1400d9d10(MobView* mob, short a, int b, int c);              // SetCounter18
void sub_1400d9d30(MobView* mob, short a, int b, int c);              // SetCounter16
void sub_1400d9d80(MobView* mob, const void* target, int index);      // SetTargetSlot
void sub_1400d9db0(MobView* mob, int value);                          // SetValue2354
void sub_1400d9de0(MobView* mob, int value);                          // SetValue66d0
void sub_1400deff0(MobView* mob, int id, int kind, int level);        // AddSkillLevel
void sub_1400df080(MobView* mob, int id, int kind);                   // ClearList6678
void sub_1400df0c0(MobView* mob, float ki, int arg);                  // UseKi
void sub_1400ef3f0(void* record, int mob, int by, int arg3, int arg4);
void sub_1400ef740(MobView* mob, int slot);
ShotActorView* sub_1400f6a30(MobView* mob, int skillSlot);
void sub_140102370(void* auraCtrl, int arg1, int arg2);
void sub_140102380(void* auraCtrl);
float sub_140107440(void* throwCtrl);
float sub_140107450(void* throwCtrl);
MobView* sub_1401074e0(void* throwCtrl);
MobView* sub_140107520(void* throwCtrl);
void sub_140109a80(void* throwCtrl, float value);
void sub_140109b40(void* throwCtrl, int start, int duration, float value);
void sub_140109d90(void* throwCtrl, int enable);
void sub_140115050(void* seal, int slot, float frames, int arg);      // Seal
int sub_1401205d0(const MobView* mob);                                // IsInCombi
int sub_140120bd0(const MobView* mob);                                // IsInLockSkill
void sub_140141240(MobPhysicsView* physics, int part);
void sub_140141280(MobPhysicsView* physics, int part);
void sub_1401412d0(MobPhysicsView* physics, int part, int arg);
void sub_14014bbf0(void* combination, int step);                      // AddStep
void sub_140153970(BattleManagerView* mgr, int first, int second);
int sub_140156480(BattleManagerView* mgr, int first, int second);     // on the same side (GUESS)
void sub_140156d30(BattleManagerView* mgr, MobView* mob);             // EndMoving
void sub_140156db0(BattleManagerView* mgr, MobView* mob, float frames);  // StartMoving
void sub_140156e50(BattleManagerView* mgr, MobView* mob, float damage);  // AddHeldDamage
void sub_1401eb170(void* obj, int slot, int value);
void sub_1401f6380(void* command, float seconds, int arg);
void sub_1401f6390(void* command, float seconds, int arg);
void sub_1401f63a0(void* command, float seconds, int arg);
void sub_14021f250(void* event, MobView* mob);                        // Request
void sub_14025d760(ShotManagerView* mgr, int bank, int id, MobView* mob, float scale, float frames);  // SetTimeScale
void sub_14025d7a0(ShotManagerView* mgr, MobView* mob, float scale, float frames);  // SetTimeScaleAll
void sub_14025d810(ShotManagerView* mgr, int bank, int id, MobView* mob, float scale, float frames);  // SetSpeedScale
const MobSkillSlotView* sub_1402628c0(int kind, int id);
int sub_140269b00(QuestTargetView* quest, const MapObject* object);
}

int IsGbbMode();  // 0x140086cb0, same function without the manager
int sub_140290000(const char* code);  // character code to id

// Inline helper for effective current frame (mirrors 0x1400f4b80)
// Whether the file has an entry with this index that is in use.
static inline int HasBacEntry(const BacFile* bac, int index) {
    if (index < 0 || index >= bac->m_entryCount08) {
        return 0;
    }
    const BacEntry* entries = sub_140195cb0(bac);
    if (entries == nullptr) {
        return 0;
    }
    return ~(entries[index].m_flags00 >> 31) & 1;
}

static __forceinline int GetEffectiveFrameInline(const MobAction* self) {
    int frame = self->m_frameD0;
    if (self->m_flags20 & 1u) {
        frame = self->m_replayFrame108;
    } else if (frame == -1) {
        frame = self->m_fallbackFrameF0;
    }
    return frame;
}

static __forceinline void PushCancelRange(CancelRangeVector* vec, int start, int end) {
    CancelRange range;
    range.m_start = start;
    range.m_end = end;
    vec->push_back(range);
}

static __forceinline float FixedToFloat(int fixed) {
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}

static __forceinline float VecX(const Eva::EmVector& v) { return _mm_cvtss_f32(v.v); }
static __forceinline float VecY(const Eva::EmVector& v) { return _mm_cvtss_f32(_mm_shuffle_ps(v.v, v.v, 0x55)); }
static __forceinline float VecZ(const Eva::EmVector& v) { return _mm_cvtss_f32(_mm_shuffle_ps(v.v, v.v, 0xaa)); }

static __forceinline Eva::EmVector TransformCoord(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(VecY(v)), m.r[1]),
                                           _mm_mul_ps(_mm_set1_ps(VecX(v)), m.r[0])),
                                _mm_mul_ps(_mm_set1_ps(VecZ(v)), m.r[2])),
                     m.r[3]);
    return r;
}

// ============================================================================
// Group A: Lifecycle & Core Accessors/Helpers
// ============================================================================

// 0x1400ed660
MobAction::MobAction()
    : m_mob10(nullptr)
    , m_hitManager18(nullptr)
    , m_prevActionIdBC(0)
    , m_unk3a8(0)
    , m_unk3b0(nullptr)
    , m_unk3b8(nullptr) {
    InitBacSlotTable();
}

// 0x1400edbe0
MobAction::~MobAction() {}

// 0x1400f5600
void MobAction::InitBacSlotTable() {
    std::memset(m_bacSlots28, 0, sizeof(m_bacSlots28));
    std::memset(g_bacSlotBaseIds_14157f988, 0, sizeof(g_bacSlotBaseIds_14157f988));

    BattleManagerView* mgr = g_battleManager_1415681c0;
    bool useAltBase = false;
    if (mgr != nullptr) {
        int mode = mgr->m_mode80;
        int a = sub_140092800(&mgr->m_unk7c);
        int b = sub_140092950(&mgr->m_unk7c);
        if (mode == 1 || a != 0 || b != 0) {
            useAltBase = true;
        }
    }
    if (useAltBase) {
        g_bacSlotBaseIds_14157f988[1] = 0x4b0;   // 1200
        g_bacSlotBaseIds_14157f988[2] = 0x514;   // 1300
        g_bacSlotBaseIds_14157f988[3] = 0x7274;
    } else {
        g_bacSlotBaseIds_14157f988[1] = 0x3e8;   // 1000
        g_bacSlotBaseIds_14157f988[2] = 0x44c;   // 1100
        g_bacSlotBaseIds_14157f988[3] = 0;
    }

    g_bacSlotBaseIds_14157f988[5]  = 1500;
    g_bacSlotBaseIds_14157f988[6]  = 1600;
    g_bacSlotBaseIds_14157f988[7]  = 1700;
    g_bacSlotBaseIds_14157f988[8]  = 1800;
    g_bacSlotBaseIds_14157f988[9]  = 1900;
    g_bacSlotBaseIds_14157f988[10] = 2000;
    g_bacSlotBaseIds_14157f988[11] = 2100;
    g_bacSlotBaseIds_14157f988[12] = 2200;
    g_bacSlotBaseIds_14157f988[13] = 2300;
    g_bacSlotBaseIds_14157f988[14] = 2400;

    m_actionChangeCountC8 = 0;
    Reset();
}

// 0x1400ee4c0
// noinline: vf25 calls it.
__declspec(noinline) int MobAction::ComputeLocalAnimFrame(int fixedFrame) const {
    if (fixedFrame == -1) {
        return m_fallbackFrameF0;
    }
    const BacType00Animation* anim = m_curAnimD8;
    if (anim != nullptr) {
        fixedFrame -= static_cast<int>(anim->m_hdr.m_startTime00) << 16;
        if (anim != m_firstAnimE0) {
            fixedFrame += static_cast<int>(anim->m_frameStart10) << 16;
        }
    }
    return fixedFrame;
}

// 0x1400ee500
int MobAction::GetCurrentLocalAnimFrame() const {
    int fixedFrame = m_frameD0;
    if (fixedFrame == -1) {
        return m_fallbackFrameF0;
    }
    const BacType00Animation* anim = m_curAnimD8;
    if (anim != nullptr) {
        fixedFrame -= static_cast<int>(anim->m_hdr.m_startTime00) << 16;
        if (anim != m_firstAnimE0) {
            fixedFrame += static_cast<int>(anim->m_frameStart10) << 16;
        }
    }
    return fixedFrame;
}

// 0x1400ee540
BacFile* MobAction::ResolveBacFile(int actionId, int* outLocalIdx) const {
    for (int i = 14; i >= 0; --i) {
        BacFile* bac = m_bacSlots28[i];
        if (bac != nullptr) {
            int localIdx = actionId - g_bacSlotBaseIds_14157f988[i];
            if (HasBacEntry(bac, localIdx) != 0) {
                if (outLocalIdx != nullptr) {
                    *outLocalIdx = localIdx;
                }
                if (sub_140195cb0(bac) != nullptr) {
                    return bac;
                }
            }
        }
    }
    BacFile* bac = m_bacSlots28[0];
    if (outLocalIdx != nullptr) {
        *outLocalIdx = 0;
    }
    sub_140195cb0(m_bacSlots28[0]);
    return bac;
}

// 0x1400ee620
int MobAction::IsActionAnimFinished(int tableIndex) {
    int actionId = m_actionIdB8;
    if (g_actionTableAlt_141487c10[tableIndex] == actionId ||
        g_actionTableNormal_141487bd0[tableIndex] == actionId) {
        return IsCurrentAnimFinished();
    }
    return 0;
}

// 0x1400ee660
int MobAction::CheckBacEntryCondition(int prevFrame, int curFrame, const BacItemHeader* item, int endFrame) {
    std::uint16_t flags = item->m_condFlags06;
    if (flags & BAC_COND_SELF_FLAGB0_SET) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob == nullptr || (mob->m_flagsB0 & 1u) == 0) {
            return BAC_TRIGGER_INACTIVE;
        }
    } else if (flags & BAC_COND_SELF_FLAGB0_CLEAR) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob == nullptr || (mob->m_flagsB0 & 1u) != 0) {
            return BAC_TRIGGER_INACTIVE;
        }
    } else if (flags & BAC_COND_TARGET_FLAGB0_SET) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob == nullptr) {
            return BAC_TRIGGER_INACTIVE;
        }
        void* throwCtrl = &mob->m_throwCtrlB10;
        if (throwCtrl != nullptr && sub_140108600(throwCtrl) == 0) {
            MobView* partner = sub_140107470(throwCtrl);
            if (partner != mob) {
                partner = sub_1401074a0(throwCtrl);
            }
            if (partner != nullptr && (partner->m_flagsB0 & 1u) == 0) {
                return BAC_TRIGGER_INACTIVE;
            }
        }
    } else if (flags & BAC_COND_TARGET_FLAGB0_CLEAR) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob == nullptr) {
            return BAC_TRIGGER_INACTIVE;
        }
        void* throwCtrl = &mob->m_throwCtrlB10;
        if (throwCtrl != nullptr && sub_140108600(throwCtrl) == 0) {
            MobView* partner = sub_140107470(throwCtrl);
            if (partner != mob) {
                partner = sub_1401074a0(throwCtrl);
            }
            if (partner != nullptr && (partner->m_flagsB0 & 1u) != 0) {
                return BAC_TRIGGER_INACTIVE;
            }
        }
    }

    if (item->m_condFlags06 & BAC_COND_LOCAL_OR_CAM_FOCUS) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob == nullptr) {
            return BAC_TRIGGER_INACTIVE;
        }
        BattleManagerView* mgr = g_battleManager_1415681c0;
        BattleCameraManagerView* cam = g_battleCamMgr_14157f168;
        bool passed = false;
        if ((mob->m_flags64 & 0x10u) != 0 && mgr != nullptr &&
            sub_140155e70(mgr) != 0 && sub_140155dd0(mgr) != 0 &&
            mgr->m_unkcbd0 != 0 && cam != nullptr &&
            sub_1400b9210(cam) == reinterpret_cast<MobView*>(m_mob10)) {
            passed = true;
        }
        if (!passed) {
            MobView* curMob = reinterpret_cast<MobView*>(m_mob10);
            if ((curMob->m_flags64 & 0x10u) == 0 || sub_1400d0230(curMob) == 0) {
                return BAC_TRIGGER_INACTIVE;
            }
        }
    }

    return sub_1400bdc10(prevFrame, curFrame, item, endFrame);
}

// 0x1400ee830
int MobAction::ResolveEanBank(int eanType) {
    if (eanType == -2) {
        if (m_mob10 != nullptr) {
            MobBodyView* body = static_cast<MobBodyView*>(vf41());
            int ownerSlot = body->GetOwnerSlot2C8();
            if (ownerSlot >= 0) {
                int tfMode = static_cast<MobBodyView*>(vf41())->GetTransformMode2D0();
                MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                if (mob->m_slotIndex44 == ownerSlot) {
                    return tfMode + 12;
                }
                if (tfMode == 4) {
                    return ownerSlot + 0x42;
                }
                if (tfMode == 5) {
                    return ownerSlot + 0x50;
                }
            }
        }
        int skillSlot = GetActiveSkillSlot();
        if (skillSlot != -1) {
            return skillSlot + 12;
        }
    }
    if (m_mob10 != nullptr) {
        int spBank = static_cast<MobBodyView*>(vf41())->GetSpecialEanBank2B8();
        if (spBank >= 0 && static_cast<unsigned int>(eanType - 5) <= 3u) {
            return spBank + 25;
        }
    }
    return eanType;
}

// 0x1400ee930
int MobAction::GetCurrentBacBaseId() const {
    if (m_overrideBacA0 != nullptr) {
        return m_overrideBacBaseIdA8;
    }
    for (int i = 0; i < 15; ++i) {
        if (m_curBacFileB0 == m_bacSlots28[i]) {
            return g_bacSlotBaseIds_14157f988[i];
        }
    }
    return 0;
}

// 0x1400ee980
int MobAction::GetCurrentBacSlotIndex() const {
    for (int i = 0; i < 15; ++i) {
        if (m_curBacFileB0 == m_bacSlots28[i]) {
            return i;
        }
    }
    return 0;
}

// 0x1400ee9b0 (nt_xenokit_audio_library_1400EE9B0)
int MobAction::GetActiveSkillSlot() const {
    AwokenSub4A80* awoken = g_battleManager_1415681c0->m_awoken4a80;
    if (awoken != nullptr && sub_140181aa0(awoken) != -1) {
        return sub_140181aa0(awoken);
    }
    return (m_activeSkillSlot364 != -1) ? m_activeSkillSlot364 : -1;
}

// 0x1400eea10 (nt_awoken_skills_1400EEA10)
void* MobAction::GetActiveSkillData() const {
    int slot = -1;
    AwokenSub4A80* awoken = g_battleManager_1415681c0->m_awoken4a80;
    if (awoken != nullptr && sub_140181aa0(awoken) != -1) {
        slot = sub_140181aa0(awoken);
    } else {
        slot = m_activeSkillSlot364;
    }
    if (slot == -1) {
        return nullptr;
    }
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    return mob->m_skills268[slot].m_skill;
}

// 0x1400eeb80
int MobAction::GetActionTableId(int baseIdx, int offset) const {
    const int* tbl;
    if (sub_1400c92a0(reinterpret_cast<MobView*>(m_mob10)) != 0) {
        tbl = g_actionTableAlt_141487c10;
    } else {
        tbl = g_actionTableNormal_141487bd0;
    }
    return tbl[baseIdx + offset];
}

// 0x1400eebc0
int MobAction::GetActionGroupOffset() const {
    int actionId = m_actionIdB8;
    int result = 0;
    if (g_actionTableAlt_141487c10[5] == actionId || g_actionTableNormal_141487bd0[5] == actionId) result = 5;
    if (g_actionTableAlt_141487c10[6] == actionId || g_actionTableNormal_141487bd0[6] == actionId) result = 5;
    if (g_actionTableAlt_141487c10[7] == actionId || g_actionTableNormal_141487bd0[7] == actionId) result = 5;
    if (g_actionTableAlt_141487c10[8] == actionId || g_actionTableNormal_141487bd0[8] == actionId) result = 5;
    if (g_actionTableAlt_141487c10[9] == actionId || g_actionTableNormal_141487bd0[9] == actionId) result = 5;
    if (g_actionTableAlt_141487c10[10] == actionId || g_actionTableNormal_141487bd0[10] == actionId) result = 10;
    if (g_actionTableAlt_141487c10[11] == actionId || g_actionTableNormal_141487bd0[11] == actionId) result = 10;
    if (g_actionTableAlt_141487c10[12] == actionId || g_actionTableNormal_141487bd0[12] == actionId) result = 10;
    if (g_actionTableAlt_141487c10[13] == actionId || g_actionTableNormal_141487bd0[13] == actionId) result = 10;
    if (g_actionTableAlt_141487c10[14] == actionId || g_actionTableNormal_141487bd0[14] == actionId) result = 10;
    return result;
}

// 0x1400eeca0 (shared_vfunc_1400EECA0)
int MobAction::GetActionChangeCount() const {
    return m_actionChangeCountC8;
}

// 0x1400eecb0
int MobAction::GetSkillSlotBaseId(int skillSlot) const {
    if (skillSlot >= 0 && skillSlot < 9) {
        return g_bacSlotBaseIds_14157f988[skillSlot + 5];
    }
    return 0;
}

// The entry of an action in the files of the slots, the first entry of the first
// file when there is none.
inline const BacEntry* MobAction::FindSlotEntry(int actionId, BacFile** out) const {
    for (int i = 14; i >= 0; --i) {
        BacFile* bac = m_bacSlots28[i];
        if (bac != nullptr) {
            int index = actionId - g_bacSlotBaseIds_14157f988[i];
            if (HasBacEntry(bac, index) != 0) {
                if (out != nullptr) {
                    *out = bac;
                }
                const BacEntry* entries = sub_140195cb0(bac);
                if (entries != nullptr) {
                    return &entries[index];
                }
            }
        }
    }
    if (out != nullptr) {
        *out = m_bacSlots28[0];
    }
    return sub_140195cb0(m_bacSlots28[0]);
}

// 0x1400eeff0
int MobAction::HasType0EFlag2(int actionId) const {
    BacFile* bac = nullptr;
    const BacEntry* entry = FindSlotEntry(actionId, &bac);
    const BacTypeList* tl = sub_1400bdfe0(bac, entry, BAC_TYPE_MOB_STATUS_FLAGS);
    if (tl != nullptr) {
        const BacType0EMobStatusFlags* items =
            static_cast<const BacType0EMobStatusFlags*>(sub_140195cf0(tl, bac));
        int count = tl->m_count02;
        for (int i = 0; i < count; ++i) {
            if (items[i].m_flags08 & 2u) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x1400ef0f0
int MobAction::HasType0FFunc0C(int actionId) const {
    BacFile* bac = nullptr;
    const BacEntry* entry = FindSlotEntry(actionId, &bac);
    const BacTypeList* tl = sub_1400bdfe0(bac, entry, BAC_TYPE_FUNCTION);
    if (tl != nullptr) {
        const BacType0FFunction* items =
            static_cast<const BacType0FFunction*>(sub_140195cf0(tl, bac));
        int count = tl->m_count02;
        for (int i = 0; i < count; ++i) {
            if (items[i].m_funcType08 == 0x0c) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x1400ef1f0
int MobAction::IsCurrentActionInTable(int tableIndex) const {
    int actionId = m_actionIdB8;
    if (g_actionTableAlt_141487c10[tableIndex] == actionId) {
        return 1;
    }
    return g_actionTableNormal_141487bd0[tableIndex] == actionId;
}

// 0x1400ef230
int MobAction::IsCurrentAnimFinished() {
    MobBodyView* body = static_cast<MobBodyView*>(vf41());
    MobBodyAnimSeqHolder* seq = body->GetAnimSeqHolder(-1);
    if (seq == nullptr) {
        return 1;
    }
    if (m_curAnimD8 != nullptr && m_lastAnimE8 != m_curAnimD8) {
        return 0;
    }
    return (seq->m_flagsA4 >> 2) & 1u;
}

// 0x1400ef2a0
int MobAction::IsOnLastAnim() const {
    return m_lastAnimE8 == m_curAnimD8;
}

// 0x1400ef2c0
int MobAction::HasActiveAnimEntry() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_ANIMATION);
    if (tl == nullptr) {
        return 0;
    }
    if (vf41() == nullptr) {
        return 0;
    }
    const BacType00Animation* items =
        static_cast<const BacType00Animation*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);
    for (int i = 0; i < tl->m_count02; ++i) {
        if (CheckBacEntryCondition(m_prevFrameCC, curFrame, &items[i].m_hdr, m_endFrameF4) != BAC_TRIGGER_INACTIVE) {
            return 1;
        }
    }
    return 0;
}

// 0x1400ef3b0
// noinline: vf05 calls it, while the other map lookups there are inlined.
__declspec(noinline) int MobAction::HasLockTargetEntry(int hitboxIdx) const {
    auto it = m_lockTargetMap3e0.find(hitboxIdx);
    if (it == m_lockTargetMap3e0.end()) {
        return 0;
    }
    return 1;
}

// 0x1400ef470
int MobAction::HasActionEntry(int actionId) const {
    for (int i = 14; i >= 0; --i) {
        const BacFile* bac = m_bacSlots28[i];
        if (bac != nullptr) {
            if (HasBacEntry(bac, actionId - g_bacSlotBaseIds_14157f988[i]) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x1400ef7e0
void MobAction::Clear() {
    Reset();
}

// 0x1400ef7f0
void MobAction::SetUnk3A8(int val) {
    m_unk3a8 = val;
}

// 0x1400ef800
void MobAction::AdvanceFrameVoid(float dt) {
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    if (body == nullptr) {
        return;
    }
    int prev = m_frameD0;
    m_prevFrameCC = prev;
    if (prev == -1) {
        m_frameD0 = m_fallbackFrameF0;
    }
    MobBodyAnimSeqHolder* seq = body->GetAnimSeqHolder(-1);
    if (seq == nullptr) {
        return;
    }
    if (seq->m_flagsA4 & 4u) {
        m_frameD0 += static_cast<int>(static_cast<std::int64_t>(dt * 3932160.0f));
        return;
    }
    const BacType00Animation* anim = m_curAnimD8;
    if (anim != nullptr) {
        m_frameD0 = static_cast<int>(anim->m_hdr.m_startTime00) << 16;
        m_frameD0 -= Common::Fixed16(-seq->m_curFrame78).m_raw;
        if (anim != m_firstAnimE0) {
            m_frameD0 -= static_cast<int>(anim->m_frameStart10) << 16;
        }
    } else {
        m_frameD0 = Common::Fixed16(seq->m_curFrame78).m_raw;
    }
}

// 0x1400ef900
void MobAction::PreviewMovementAtOffset(int fixedOffset) {
    int saved = m_frameD0;
    int base = saved;
    if (saved == -1) {
        base = m_fallbackFrameF0;
    }
    m_frameD0 = base + fixedOffset;
    vf06();
    m_frameD0 = saved;
}

// ============================================================================
// Group B: Core Timeline, Cancel-Window Engine, Reset & StartAction
// ============================================================================

// 0x1400eecd0 (vtable slot [0])
void MobAction::vf00() {
    m_frameD0 = m_endFrameF4;
    m_prevFrameCC = -1;
    vf04();
    m_prevFrameCC = m_endFrameF4;
    if (vf42() == nullptr) {
        return;
    }
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    MobBodyAnimSeqHolder* seq = body->GetAnimSeqHolder(-1);
    if (seq == nullptr) {
        return;
    }
    int fixedFrame = GetCurrentLocalAnimFrame();
    float frameF = static_cast<float>(fixedFrame >> 16) +
                   static_cast<float>(static_cast<std::uint16_t>(fixedFrame)) * (1.0f / 65536.0f);
    sub_14028b8f0(seq, frameF);
}

// 0x1400f4ba0 (vtable slot [1], hidden inside 0x1400f4b80 in symbols.txt)
int MobAction::vf01() {
    if (m_firstAnimE0 != nullptr) {
        return static_cast<int>(m_firstAnimE0->m_frameStart10) << 16;
    }
    return 0;
}

// 0x1400f4ad0 (vtable slot [2])
int MobAction::vf02() {
    if (m_lastAnimE8 != nullptr) {
        int endFrame = m_lastAnimE8->m_frameEnd12;
        if (endFrame < 0) {
            int bank = ResolveEanBank(m_lastAnimE8->m_eanType08);
            MobBodyView* body = static_cast<MobBodyView*>(vf41());
            MobBodyAnimSeqHolder* seq = body->GetAnimSeqHolder(static_cast<std::uint16_t>(bank));
            if (seq != nullptr && seq->m_animSeq08 != nullptr) {
                endFrame = static_cast<int>(
                    seq->m_animSeq08->GetAnimationFrameNum(static_cast<unsigned int>(m_lastAnimE8->m_eanIndex0a))) - 1;
            }
        }
        int total = static_cast<std::uint16_t>(m_lastAnimE8->m_hdr.m_startTime00) + endFrame;
        if (m_lastAnimE8 != m_firstAnimE0) {
            total -= static_cast<std::uint16_t>(m_lastAnimE8->m_frameStart10);
        }
        return static_cast<int>(static_cast<std::int16_t>(total)) << 16;
    }
    return 0;
}

// 0x1400f6c20 (vtable slot [3])
void MobAction::vf03(void (MobAction::*method)()) {
    if (method == nullptr) {
        return;
    }
    (this->*method)();
    bool isReplay = (m_flags20 & 1u) != 0;
    if (isReplay) {
        m_flags20 &= ~1u;
        int savedPrev = m_prevFrameCC;
        m_prevFrameCC = m_replayStart104 - 1;
        (this->*method)();
        m_flags20 |= 1u;
        m_prevFrameCC = savedPrev;
    }
}

// 0x1400f5a20 (vtable slot [7], hidden inside 0x1400f5a00 in symbols.txt)
void MobAction::vf07(const BacType02Movement* mv, int dtFixed) {
    if (mv == nullptr) {
        return;
    }
    float frames = static_cast<float>(dtFixed >> 16) +
                   static_cast<float>(static_cast<std::uint16_t>(dtFixed)) * (1.0f / 65536.0f);
    sub_1400d2470(reinterpret_cast<MobView*>(m_mob10), mv, frames * (1.0f / 60.0f));
}

// 0x1400f4de0 (vtable slots [41] & [42])
void* MobAction::vf41() {
    return reinterpret_cast<MobView*>(m_mob10)->m_body4d8;
}

void* MobAction::vf42() {
    return reinterpret_cast<MobView*>(m_mob10)->m_body4d8;
}

// 0x1400f4c90
CancelRangeVector* MobAction::GetCancelWindowList(unsigned int flagBit) {
    if (flagBit & BAC_CANCEL_BIT_00) return &m_cancelWindows180[0];
    if (flagBit & BAC_CANCEL_BIT_01) return &m_cancelWindows180[1];
    if (flagBit & BAC_CANCEL_BIT_02) return &m_cancelWindows180[2];
    if (flagBit & BAC_CANCEL_BIT_03) return &m_cancelWindows180[3];
    if (flagBit & BAC_CANCEL_BIT_04) return &m_cancelWindows180[4];
    if (flagBit & BAC_CANCEL_BIT_07) return &m_cancelWindows180[5];
    if (flagBit & BAC_CANCEL_BIT_08) return &m_cancelWindows180[6];
    if (flagBit & BAC_CANCEL_BIT_09) return &m_cancelWindows180[7];
    if (flagBit & BAC_CANCEL_BIT_10) return &m_cancelWindows180[8];
    if (flagBit & BAC_CANCEL_BIT_11) return &m_cancelWindows180[9];
    if (flagBit & BAC_CANCEL_BIT_12) return &m_cancelWindows180[10];
    if (flagBit & BAC_CANCEL_BIT_13) return &m_cancelWindows180[11];
    if (flagBit & BAC_CANCEL_BIT_14) return &m_cancelWindows180[12];
    if (flagBit & BAC_CANCEL_BIT_15) return &m_cancelWindows180[13];
    if (flagBit & BAC_CANCEL_BIT_16) return &m_cancelWindows180[14];
    if (flagBit & BAC_CANCEL_BIT_17) return &m_cancelWindows180[15];
    if (flagBit & BAC_CANCEL_BIT_18) return &m_cancelWindows180[16];
    if (flagBit & BAC_CANCEL_BIT_19) return &m_cancelWindows180[17];
    if (flagBit & BAC_CANCEL_BIT_20) return &m_cancelWindows180[18];
    if (flagBit & BAC_CANCEL_BIT_21) return &m_cancelWindows180[19];
    return &m_cancelWindows180[0];
}

// 0x1400f4db0
int MobAction::GetCancelWindowCount(unsigned int flagBit) {
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    CancelRangeVector* list = mob->m_action11d0.GetCancelWindowList(flagBit);
    return static_cast<int>(list->size());
}

// 0x1400f55d0
void* GetGlobalActionAux(int index) {
    if (index < 0) {
        return nullptr;
    }
    int count = static_cast<int>(g_actionAuxEnd_141587a60 - g_actionAuxBegin_141587a58);
    if (index >= count) {
        return nullptr;
    }
    return g_actionAuxBegin_141587a58[index];
}

// 0x1400f5730
int MobAction::IsInCancelWindow(unsigned int flagBit, int frame) {
    int i = 0;
    CancelRangeVector* list = GetCancelWindowList(flagBit);
    const CancelRange* cur = list->data();
    int count = static_cast<int>(list->size());
    for (; i < count; ++i, ++cur) {
        int start = cur->m_start;
        int end = cur->m_end;
        if (start < end && frame >= start && frame < end) {
            return 1;
        }
    }
    return 0;
}

// 0x1400f59f0
int MobAction::IsReplayActive() const {
    return m_replayCount100 > 0;
}

// 0x1400f64d0
void MobAction::SaveMobPosAndDir() {
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    m_savedPos160 = mob->m_pos1a70;
    Eva::EmVector tmpDir;
    m_savedDir170 = *sub_1400c8550(mob, &tmpDir);
}

// 0x1400f6b10
int MobAction::AdvanceFrame(float dt) {
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    if (body == nullptr) {
        return 0;
    }
    int isFirst = 0;
    int prev = m_frameD0;
    m_prevFrameCC = prev;
    if (prev == -1) {
        m_frameD0 = m_fallbackFrameF0;
        isFirst = 1;
    }
    MobBodyAnimSeqHolder* seq = body->GetAnimSeqHolder(-1);
    if (seq != nullptr) {
        if (seq->m_flagsA4 & 4u) {
            m_frameD0 += static_cast<int>(static_cast<std::int64_t>(dt * 3932160.0f));
        } else if (m_curAnimD8 != nullptr) {
            const BacType00Animation* anim = m_curAnimD8;
            m_frameD0 = static_cast<int>(anim->m_hdr.m_startTime00) << 16;
            m_frameD0 -= Common::Fixed16(-seq->m_curFrame78).m_raw;
            if (anim != m_firstAnimE0) {
                m_frameD0 -= static_cast<int>(anim->m_frameStart10) << 16;
            }
        } else {
            m_frameD0 = Common::Fixed16(seq->m_curFrame78).m_raw;
        }
    }
    return isFirst;
}

inline const BacEntry* MobAction::FindEntry(int actionId, BacFile** out) const {
    if (m_overrideBacA0 != nullptr) {
        if (HasBacEntry(m_overrideBacA0, actionId - m_overrideBacBaseIdA8) != 0) {
            if (out != nullptr) {
                *out = m_overrideBacA0;
            }
            const BacEntry* entries = sub_140195cb0(m_overrideBacA0);
            if (entries != nullptr) {
                return &entries[actionId - m_overrideBacBaseIdA8];
            }
        }
    }
    for (int i = 14; i >= 0; --i) {
        BacFile* bac = m_bacSlots28[i];
        if (bac != nullptr) {
            int index = actionId - g_bacSlotBaseIds_14157f988[i];
            if (HasBacEntry(bac, index) != 0) {
                if (out != nullptr) {
                    *out = bac;
                }
                const BacEntry* entries = sub_140195cb0(bac);
                if (entries != nullptr) {
                    return &entries[index];
                }
            }
        }
    }
    if (out != nullptr) {
        *out = m_bacSlots28[0];
    }
    return sub_140195cb0(m_bacSlots28[0]);
}

// The first animation of the action on the main layer.
inline const BacType00Animation* MobAction::FindFirstAnimation() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_ANIMATION);
    if (tl == nullptr) {
        return nullptr;
    }
    const BacType00Animation* item = static_cast<const BacType00Animation*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        MobBodyView* body = static_cast<MobBodyView*>(vf41());
        if (body->IsMainAnimLayer(static_cast<std::uint16_t>(item->m_eanType08)) != 0) {
            return item;
        }
    }
    return nullptr;
}

inline const BacType00Animation* MobAction::FindLastAnimation() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_ANIMATION);
    if (tl == nullptr) {
        return nullptr;
    }
    const BacType00Animation* items = static_cast<const BacType00Animation*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = tl->m_count02 - 1; i >= 0; --i) {
        const BacType00Animation* item = &items[i];
        MobBodyView* body = static_cast<MobBodyView*>(vf41());
        if (body->IsMainAnimLayer(static_cast<std::uint16_t>(item->m_eanType08)) != 0) {
            return item;
        }
    }
    return nullptr;
}

// 0x1400f3da0 (SkillCommand)
void MobAction::StartAction(int actionId) {
    m_prevActionIdBC = m_actionIdB8;
    if (GetActiveSkillData() != nullptr && sub_1400f5790(this, actionId) != 0) {
        ++m_actionChangeCountC8;
    }

    BacFile* savedOverride = m_overrideBacA0;
    int savedOverrideBase = m_overrideBacBaseIdA8;
    Eva::EmVector savedPos = m_savedPos160;
    Eva::EmVector savedDir = m_savedDir170;
    float savedBlend = m_overrideBlendTime3c4;

    Reset();

    m_overrideBlendTime3c4 = savedBlend;
    m_savedPos160 = savedPos;
    m_savedDir170 = savedDir;
    m_overrideBacA0 = savedOverride;
    m_overrideBacBaseIdA8 = savedOverrideBase;
    m_actionIdB8 = actionId;

    m_curBacEntryC0 = FindEntry(actionId, &m_curBacFileB0);

    for (int i = 0; i < 9; ++i) {
        if (m_curBacFileB0 == m_bacSlots28[i + 5]) {
            m_activeSkillSlot364 = i;
            break;
        }
    }

    m_timeScaleMap3d0.clear();
    m_lockTargetMap3e0.clear();

    m_firstAnimE0 = FindFirstAnimation();
    m_lastAnimE8 = FindLastAnimation();

    int startF = vf01();
    m_frameD0 = startF;
    m_fallbackFrameF0 = startF;
    m_endFrameF4 = vf02();

    if (reinterpret_cast<MobView*>(m_mob10)->m_flags5c & 0x80000u) {
        std::uint16_t wantType = reinterpret_cast<MobView*>(m_mob10)->m_skill6688.m_type00;
        std::uint16_t wantId = reinterpret_cast<MobView*>(m_mob10)->m_skill6688.m_id02;
        bool matchSkill = false;
        if (reinterpret_cast<MobView*>(m_mob10)->m_command4e8 != nullptr) {
            int slot = GetActiveSkillSlot();
            if (slot != -1) {
                MobSkillSlotView* sk = reinterpret_cast<MobView*>(m_mob10)->m_skills268[slot].m_skill;
                if (sk != nullptr && sk->m_type36 == wantType && sk->m_id0a == wantId) {
                    matchSkill = true;
                }
            }
        }
        if (!matchSkill) {
            reinterpret_cast<MobView*>(m_mob10)->m_skill6688.Clear();
            reinterpret_cast<MobView*>(m_mob10)->m_flags5c &= ~0x80000u;
        }
    }

    void* evtBus = sub_140064940();
    if (evtBus != nullptr) {
        sub_1400653c0(evtBus, reinterpret_cast<MobView*>(m_mob10), 0x59, -1, -1);
    }
}

// 0x1400f41c0
void MobAction::StartActionThunk(int actionId) {
    StartAction(actionId);
}

// 0x1400f5c00 (nt_awoken_skills_1400F5C00)
void MobAction::Reset() {
    BattleManagerView* mgr = g_battleManager_1415681c0;
    if (mgr != nullptr) {
        MobView* camMob = sub_1400b9210(g_battleCamMgr_14157f168);
        if (camMob == nullptr || sub_140120520(camMob) == 0) {
            for (int i = 0; i < 14; ++i) {
                MobView* other = mgr->m_mobs3a58[i];
                if (other != nullptr && other != reinterpret_cast<MobView*>(m_mob10) &&
                    sub_140120520(other) == 0) {
                    other->m_flags74 &= 0xffffdf4bu;
                }
            }
        }
    }

    if (m_mob10 != nullptr && m_curBacFileB0 != nullptr && m_curBacEntryC0 != nullptr) {
        MobBodyView* body = static_cast<MobBodyView*>(vf42());
        if (body != nullptr) {
            const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_PART_INVISIBILITY);
            if (tl != nullptr) {
                const BacType0DPartInvisibility* items =
                    static_cast<const BacType0DPartInvisibility*>(sub_140195cf0(tl, m_curBacFileB0));
                if (items != nullptr) {
                    for (std::ptrdiff_t i = 0; i < tl->m_count02; ++i) {
                        if (items[i].m_visMode0a == 0) {
                            body->SetPartInvisibility(items[i].m_partId08, 0);
                        }
                    }
                }
            }
        }
    }

    if (m_mob10 != nullptr && m_curBacFileB0 != nullptr && m_curBacEntryC0 != nullptr) {
        if (vf42() != nullptr) {
            const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_CAMERA);
            if (tl != nullptr) {
                const unsigned char* items =
                    static_cast<const unsigned char*>(sub_140195cf0(tl, m_curBacFileB0));
                if (items != nullptr) {
                    BattleCameraManagerView* cam = g_battleCamMgr_14157f168;
                    int curFrame = GetEffectiveFrameInline(this);
                    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                    bool shouldCleanupCam = false;
                    if (sub_1400b9210(cam) == mob || sub_1400b93e0(cam, mob) != 0) {
                        shouldCleanupCam = true;
                    } else if (mob->m_prevState15c4 == 0x33 && mob->m_targetMode2134 <= 1u &&
                               mob->m_lockTarget2020 != nullptr &&
                               (mob->m_lockTarget2020->m_state15c0 == 0x34 ||
                                mob->m_lockTarget2020->m_prevState15c4 == 0x34)) {
                        shouldCleanupCam = true;
                    }
                    if (shouldCleanupCam) {
                        for (std::ptrdiff_t i = 0; i < tl->m_count02; ++i) {
                            const unsigned char* item = items + i * 0x4c;
                            if (item != nullptr &&
                                CheckBacEntryCondition(m_prevFrameCC, curFrame,
                                                       reinterpret_cast<const BacItemHeader*>(item),
                                                       m_endFrameF4) != BAC_TRIGGER_INACTIVE) {
                                if (item[0x4a] & 0x80u) {
                                    sub_1400b9740(cam, reinterpret_cast<MobView*>(m_mob10));
                                }
                                sub_1400b8bb0(cam, item, reinterpret_cast<MobView*>(m_mob10));
                            }
                        }
                    }
                }
            }
        }
    }

    if (m_mob10 != nullptr && m_curBacFileB0 != nullptr && m_curBacEntryC0 != nullptr) {
        MobBodyView* body = static_cast<MobBodyView*>(vf42());
        if (body != nullptr) {
            body->ResetVisual488();
            body->ResetVisual480();
            body->ResetVisual170();
            body->ResetVisual168();
        }
    }

    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    if (mob != nullptr && m_curBacFileB0 != nullptr && m_curBacEntryC0 != nullptr) {
        mob->m_items1a58.clear();
        mob = reinterpret_cast<MobView*>(m_mob10);
    }
    if (mob != nullptr) {
        mob->m_flags58 &= 0xffefffffu;
        reinterpret_cast<MobView*>(m_mob10)->m_flags60 &= 0xffffefffu;
        if (m_mob10 != nullptr) reinterpret_cast<MobView*>(m_mob10)->m_flags5c &= 0xfffffeffu;
        if (m_mob10 != nullptr) reinterpret_cast<MobView*>(m_mob10)->m_flags60 &= 0xffffffefu;
        if (m_mob10 != nullptr) reinterpret_cast<MobView*>(m_mob10)->m_flags60 &= 0xfffffdffu;
        if (m_mob10 != nullptr) reinterpret_cast<MobView*>(m_mob10)->m_flags5c &= 0xfeffffffu;
        if (m_mob10 != nullptr) reinterpret_cast<MobView*>(m_mob10)->m_flags60 &= 0xfffffeffu;
        if (m_mob10 != nullptr) reinterpret_cast<MobView*>(m_mob10)->m_flags5c &= 0xfffffdffu;
        if (m_mob10 != nullptr) {
            MobSub6430* sub = &reinterpret_cast<MobView*>(m_mob10)->m_sub6430;
            sub->m_unkb8 = 0;
            sub->m_unkc0 = 0;
            sub->m_unk18 = 0;
        }
    }

    m_flags20 = 0;
    m_curBacEntryC0 = &g_emptyBacEntry_140f6c648;
    m_overrideBacA0 = nullptr;
    m_overrideBacBaseIdA8 = 0;
    m_curBacFileB0 = nullptr;
    m_actionIdB8 = 0;
    m_prevFrameCC = -1;
    m_frameD0 = -1;
    m_curAnimStartD4 = -1;
    m_curAnimD8 = nullptr;
    m_firstAnimE0 = nullptr;
    m_lastAnimE8 = nullptr;
    m_fallbackFrameF0 = 0;
    m_endFrameF4 = 0;
    m_speedF8 = 1.0f;
    m_blendTimeFC = (m_bacSlots28[4] != nullptr) ? m_bacSlots28[4]->m_defaultBlendTime44 : 0.2f;

    m_replayCount100 = -1;
    m_replayStart104 = -1;
    m_replayFrame108 = -1;
    m_unk10c = 0;
    m_unk110 = 0;
    m_unk114 = -1;
    m_unk118 = -1;
    m_unk11c = 0;
    m_unk120 = -1;
    m_unk124 = -1;
    m_loopActive128 = 0;
    m_loopStart12c = -1;
    m_loopEnd130 = -1;
    m_loopCursor134 = -1;
    m_loopMode138 = 0;
    m_loopParam13c[0] = 0;
    m_loopParam13c[1] = 0;
    m_loopParam13c[2] = 0;
    m_trackingRate148 = 0.0f;
    m_trackingMode14c = 0;
    m_trackingFlags150 = 0;

    m_savedPos160 = Eva::EmMathConst::vZero;
    m_savedDir170 = Eva::EmMathConst::vZero;

    for (int i = 0; i < 20; ++i) {
        m_cancelWindows180[i].clear();
    }

    m_animExtraFlags360 = 0;
    m_activeSkillSlot364 = -1;
    m_hitboxHitCounts368.clear();
    m_unk380 = -1.0f;
    m_unk3c0 = 0;
    m_overrideBlendTime3c4 = 0.0f;

    m_hitboxIdMap388.clear();
    m_sensorIdMap398.clear();
    m_timeScaleMap3d0.clear();
    m_lockTargetMap3e0.clear();
}

// ============================================================================
// Group C: BAC Type-Flag Virtual Handlers
// ============================================================================

// 0x1400fa6d0 (vtable slot [4]: BAC Type 0x00 Animation)
void MobAction::vf04() {
    m_flags20 &= ~4u;
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_ANIMATION);
    if (tl == nullptr) {
        return;
    }
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    if (body == nullptr) {
        return;
    }
    const BacType00Animation* items =
        static_cast<const BacType00Animation*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType00Animation* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        int isMain = static_cast<MobBodyView*>(vf42())->IsMainAnimLayer(static_cast<std::uint16_t>(item->m_eanType08));
        if (isMain == 0 && item->m_eanType08 != 9) {
            if (trig == BAC_TRIGGER_ENTER) {
                if (item->m_flags0c & 0x10000u) {
                    body->StopAnim();
                } else {
                    AnimPlayParam param;
                    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                    int flag = (mob->m_flags60 >> 6) & 1;
                    AnimPlayParam* p = sub_1400bde60(&param, item, mob, curFrame);
                    body->PlayAnim(static_cast<std::uint16_t>(item->m_eanType08), p, flag);
                    m_flags20 |= 4u;
                }
            } else if (trig == BAC_TRIGGER_EXIT || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                AnimPlayParam param;
                param.m_unk00 = 0;
                param.m_startFrame04 = 0.0f;
                param.m_endFrame08 = -1.0f;
                param.m_loopFrame0c = -1.0f;
                param.m_unk10 = -1.0f;
                param.m_speed14 = 1.0f;
                param.m_unk18 = 0.0f;
                param.m_blendTime1c = 0.2f;
                param.m_flags20 = 0;
                param.m_unk24 = 0;
                sub_1400bdc80(&param.m_unk18, &param.m_blendTime1c);
                int flag = (reinterpret_cast<MobView*>(m_mob10)->m_flags60 >> 6) & 1;
                body->PlayAnim(static_cast<std::uint16_t>(item->m_eanType08), &param, flag);
                m_flags20 |= 4u;
            }
        } else if ((trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) && m_replayCount100 <= 0) {
            AwokenSub4A80* awoken = g_battleManager_1415681c0->m_awoken4a80;
            if (awoken != nullptr && awoken->m_active34 == 1 && isMain != 0 && awoken->m_flag6e8 != 0) {
                sub_140184000(awoken, body);
            }
            AnimPlayParam param;
            sub_1400bde60(&param, item, reinterpret_cast<MobView*>(m_mob10), curFrame);
            if (m_overrideBlendTime3c4 > 0.0f) {
                param.m_blendTime1c = m_overrideBlendTime3c4;
                sub_1400bdc80(&param.m_unk18, &param.m_blendTime1c);
            }
            param.m_flags20 |= m_animExtraFlags360;
            MobView* mob = reinterpret_cast<MobView*>(m_mob10);
            if (isMain != 0) {
                if ((mob->m_flags54 & 0x30u) != 0 && (param.m_flags20 & 7u) != 0) {
                    param.m_flags20 |= 2u;
                }
                param.m_flags20 |= 0x20u;
            }
            int flag = (mob->m_flags60 >> 6) & 1;
            int bank = ResolveEanBank(item->m_eanType08);
            body->PlayAnim(bank, &param, flag);
            m_flags20 |= 4u;
            if (isMain != 0) {
                m_curAnimStartD4 = static_cast<std::uint16_t>(item->m_hdr.m_startTime00);
                m_curAnimD8 = item;
            }
        }
    }
}

// A movement whose velocity is worked out for the current frame.
struct MovementStep {
    MovementStep() {}

    BacItemHeader m_hdr;
    std::uint32_t m_flags08;
    float m_velX0c;
    float m_velY10;
    float m_velZ14;
    float m_accelX18;
    float m_accelY1c;
    float m_accelZ20;
};
static_assert(sizeof(MovementStep) == sizeof(BacType02Movement), "MovementStep size");

// 0x1400faad0 (vtable slot [6]: BAC Type 0x02 Movement)
void MobAction::vf06() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_MOVEMENT);
    if (tl == nullptr) {
        return;
    }
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    if (mob->m_state15c0 == 0x34 && (mob->m_flags54 & 0x1000u) != 0) {
        const Eva::EmVector& z = Eva::EmMathConst::vZero;
        if (mob->m_vel1a90.x != z.x || mob->m_vel1a90.y != z.y ||
            mob->m_vel1a90.z != z.z || mob->m_vel1a90.w != z.w ||
            VectorsDiffer(&mob->m_vel1aa0, &z) != 0) {
            return;
        }
    }
    const BacType02Movement* items =
        static_cast<const BacType02Movement*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType02Movement* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if ((item->m_flags08 & 0xfu) == 8u && trig != BAC_TRIGGER_ENTER) {
            continue;
        }

        int startFixed = static_cast<int>(item->m_hdr.m_startTime00) << 16;
        int endFixed = startFixed + (static_cast<int>(item->m_hdr.m_duration02) << 16);
        if (static_cast<unsigned int>(startFixed) < static_cast<unsigned int>(m_fallbackFrameF0)) {
            startFixed = m_fallbackFrameF0;
        }

        int dtFixed = 0;
        const int prevFrame = m_prevFrameCC;
        switch (trig) {
            case BAC_TRIGGER_ENTER:          dtFixed = curFrame - startFixed; break;
            case BAC_TRIGGER_STAY:           dtFixed = curFrame - prevFrame; break;
            case BAC_TRIGGER_EXIT:           dtFixed = endFixed - prevFrame; break;
            case BAC_TRIGGER_ENTER_AND_EXIT: dtFixed = endFixed - startFixed; break;
            default: break;
        }

        MovementStep copy = *reinterpret_cast<const MovementStep*>(item);
        int elapsedFixed = curFrame - startFixed;
        float elapsedSec = static_cast<float>(elapsedFixed >> 16) * (1.0f / 60.0f) +
                           static_cast<float>(static_cast<std::uint16_t>(elapsedFixed)) * (1.0f / (60.0f * 65536.0f));

        if (m_replayCount100 > 0) {
            unsigned int repFrame = static_cast<unsigned int>(m_replayFrame108);
            if (repFrame <= static_cast<unsigned int>(endFixed) &&
                static_cast<unsigned int>(m_replayStart104) >= static_cast<unsigned int>(startFixed)) {
                int reps = (m_flags20 & 1u) ? (m_replayCount100 - 1) : m_replayCount100;
                if (reps > 0) {
                    unsigned int hi = static_cast<unsigned int>(endFixed);
                    if (hi >= repFrame) {
                        hi = repFrame;
                    }
                    unsigned int lo = static_cast<unsigned int>(startFixed);
                    if (lo <= static_cast<unsigned int>(m_replayStart104)) {
                        lo = static_cast<unsigned int>(m_replayStart104);
                    }
                    int span = static_cast<int>(hi - lo);
                    float spanSec = static_cast<float>(span >> 16) * (1.0f / 60.0f) +
                                    static_cast<float>(static_cast<std::uint16_t>(span)) * (1.0f / (60.0f * 65536.0f));
                    elapsedSec += spanSec * static_cast<float>(reps);
                }
            }
        }

        copy.m_velX0c += elapsedSec * 60.0f * copy.m_accelX18;
        copy.m_velY10 += elapsedSec * 60.0f * copy.m_accelY1c;
        copy.m_velZ14 += elapsedSec * 60.0f * copy.m_accelZ20;
        copy.m_accelX18 = 0.0f;
        copy.m_accelY1c = 0.0f;
        copy.m_accelZ20 = 0.0f;
        vf07(reinterpret_cast<const BacType02Movement*>(&copy), dtFixed);
    }
}

// 0x1400fa070 (vtable slot [8]: BAC Type 0x03 Invulnerability)
void MobAction::vf08() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_INVULNERABILITY);
    if (tl == nullptr) {
        return;
    }
    const BacType03Invulnerability* item =
        static_cast<const BacType03Invulnerability*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        int invulnType;
        if (trig != BAC_TRIGGER_ENTER) {
            if (trig != BAC_TRIGGER_EXIT && trig != BAC_TRIGGER_ENTER_AND_EXIT) {
                continue;
            }
            invulnType = -1;
        } else {
            invulnType = item->m_invulnType08;
        }
        reinterpret_cast<MobView*>(m_mob10)->SetInvulnerability270(invulnType, item->m_invulnFlags0a);
    }
}

// The speed a type 0x04 item plays at.
struct TimeScaleState {
    unsigned int m_frame00;  // 16.16, the frame it was last worked out for
    float m_scale04;
};

// 0x1400f5110 (GUESS: name)
float MobAction::ComputeTimeScale(int prevFrame, int curFrame) {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_TIMESCALE);
    if (tl == nullptr) {
        return 1.0f;
    }
    const BacType04TimeScale* items = static_cast<const BacType04TimeScale*>(sub_140195cf0(tl, m_curBacFileB0));
    float scale = 1.0f;
    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType04TimeScale* item = &items[i];
        int trig = CheckBacEntryCondition(prevFrame, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        const float end = static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_duration02) +
                                             static_cast<std::uint16_t>(item->m_hdr.m_startTime00));
        switch (trig) {
        case BAC_TRIGGER_ENTER: {
            sub_1400f42f0(this, i);
            TimeScaleState* state = sub_1400f4bc0(this, i);
            if (state != nullptr) {
                float frames = static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_duration02));
                const float speed = fabsf(item->m_timeScale08);
                float now = FixedToFloat(curFrame);
                if (prevFrame == -1 &&
                    static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_startTime00)) < now) {
                    if (FixedToFloat(m_fallbackFrameF0) >= now) {
                        now = 0.0f;
                    }
                    frames = end - now;
                }
                if (Common::IsRenderRate60() == 0) {
                    // At 30 pictures a second the frame that does not fit is added.
                    const int parts = static_cast<int>(item->m_timeScale08 * 1000.0f);
                    const Common::Fixed16 step(item->m_timeScale08);
                    if (static_cast<std::uint16_t>(item->m_hdr.m_duration02) * 1000 % parts == 0 &&
                        FixedToFloat(step.m_raw) < item->m_timeScale08) {
                        frames += item->m_timeScale08;
                    }
                }
                const float inverse = 1.0f / speed;
                state->m_scale04 = (end - now) * inverse / (inverse * frames) * speed;
            }
        }
        // fall through
        case BAC_TRIGGER_STAY: {
            TimeScaleState* state = sub_1400f4bc0(this, i);
            if (state != nullptr) {
                if (curFrame != 0 && state->m_frame00 >= static_cast<unsigned int>(curFrame)) {
                    scale = state->m_scale04;
                    break;
                }
                scale = state->m_scale04;
                if (item->m_timeScale08 < 0.0f) {
                    const float now = FixedToFloat(curFrame);
                    const float next = Common::GetNominalFrameRate() * m_deltaTime3c8 * scale + now;
                    if (next > end) {
                        scale = (end - now) / (next - now) * state->m_scale04;
                    }
                }
                state->m_scale04 = scale;
                state->m_frame00 = curFrame;
            } else {
                scale = fabsf(item->m_timeScale08);
            }
            break;
        }
        default:
            scale = 1.0f;
            break;
        }
    }

    if (m_deltaTime3c8 > 0.0f && prevFrame != -1) {
        const float rate = m_deltaTime3c8 / (1.0f / Common::GetNominalFrameRate());
        const Common::Fixed16 step(-(rate * scale));
        const int nextPrev = prevFrame - step.m_raw;
        const int nextCur = curFrame - step.m_raw;
        const BacType04TimeScale* item = items;
        for (int i = 0; i < tl->m_count02; ++i, ++item) {
            if (CheckBacEntryCondition(nextPrev, nextCur, &item->m_hdr, m_endFrameF4) == BAC_TRIGGER_ENTER_AND_EXIT) {
                scale = (static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_startTime00)) - FixedToFloat(curFrame) +
                         static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_duration02)) * 0.1f) / rate;
            }
        }
    }
    return scale;
}

// 0x1400faa30 (vtable slot [9]: BAC Type 0x04 TimeScale)
void MobAction::vf09() {
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    std::uint32_t fA = mob->m_chargeA9f0->m_flags10;
    if ((fA & 1u) != 0 && (fA & 2u) == 0) {
        return;
    }
    std::uint32_t fB = mob->m_chargeB9f8->m_flags10;
    if ((fB & 1u) != 0 && (fB & 2u) == 0) {
        return;
    }
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    int curFrame = GetEffectiveFrameInline(this);
    float scale = ComputeTimeScale(m_prevFrameCC, curFrame);
    body->SetTimeScale(scale);
}

// 0x1400f9ed0 (vtable slot [10]: BAC Type 0x05 Tracking)
void MobAction::vf10() {
    m_trackingRate148 = 0.0f;
    m_trackingMode14c = 0;
    m_trackingFlags150 = 0;

    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_TRACKING);
    if (tl == nullptr) {
        return;
    }
    const BacType05Tracking* item =
        static_cast<const BacType05Tracking*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
            if (sub_140121020(reinterpret_cast<MobView*>(m_mob10)) != 0) {
                MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                const unsigned char* cmd = static_cast<const unsigned char*>(mob->m_command4e8);
                if (sub_1401f7480(cmd + 0xea0) != 0) {
                    SaveMobPosAndDir();
                }
            }
        }
        if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_STAY || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
            m_trackingRate148 = item->m_rate08;
            m_trackingMode14c = item->m_mode0c;
            m_trackingFlags150 = item->m_flags0d;
        } else if (trig == BAC_TRIGGER_EXIT) {
            m_trackingRate148 = 0.0f;
            m_trackingMode14c = 0;
            m_trackingFlags150 = 0;
        }
    }
}

static __forceinline float AbsoluteOf(float value) {
    *reinterpret_cast<int*>(&value) &= 0x7fffffff;
    return value;
}

// 0x1400f6c90 (GUESS: name)
// Turns the fighter to the one it aims at, by the rate of the type 0x05 item.
void MobAction::UpdateTracking() {
    if (sub_140121020(reinterpret_cast<MobView*>(m_mob10)) == 0) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob->m_state15c0 != 0x50 && mob->m_kind40 != 1 && mob->m_kind40 != 2) {
            return;
        }
    }
    if ((m_trackingFlags150 & 8u) && reinterpret_cast<MobView*>(m_mob10)->m_value2878 == 0) {
        return;
    }
    const float rate = m_trackingRate148;
    if (rate <= 0.0f) {
        return;
    }

    int form = -1;
    int nearest = 0;
    Eva::EmVector pos;
    MobView* target = reinterpret_cast<MobView*>(m_mob10)->GetLockTarget();
    if (target != nullptr) {
        form = target->GetFormKind();
        if (m_trackingMode14c == 1) {
            Mob* enemy = MobStateUtil::FindNearestEnemy(m_mob10);
            if (enemy != nullptr) {
                target = reinterpret_cast<MobView*>(enemy);
                nearest = 1;
            }
        }
        if ((target->m_flags54 & 0x10000000u) && target->m_state15c0 != 0x2c) {
            return;
        }
        if (nearest != 0) {
            pos.v = target->m_center430.v;
        } else {
            pos.v = reinterpret_cast<MobView*>(m_mob10)->m_targetPos440.v;
        }
    } else {
        MobPointSource* point = reinterpret_cast<MobView*>(m_mob10)->GetTarget()->GetPoint();
        if (point != nullptr) {
            pos.v = GetPointPos(point)->v;
        } else {
            MobLockOnTarget* marker = reinterpret_cast<MobView*>(m_mob10)->GetTarget()->GetMarker();
            if (marker == nullptr) {
                return;
            }
            pos.v = reinterpret_cast<MarkerView*>(marker)->m_posD0.v;
        }
    }

    if (reinterpret_cast<MobView*>(m_mob10)->m_value2878 != 0 && reinterpret_cast<MobView*>(m_mob10)->m_value1880 == 0 &&
        !(m_trackingFlags150 & 4u)) {
        return;
    }
    const int turns = ~m_trackingFlags150 & 1;
    const int tilts = reinterpret_cast<MobView*>(m_mob10)->m_flags54 & 0x10;
    if (turns == 0 && tilts == 0) {
        return;
    }

    Eva::EmVector dir;
    dir.v = _mm_sub_ps(pos.v, reinterpret_cast<MobView*>(m_mob10)->m_center430.v);
    if (form == 0xc) {
        pos.v = reinterpret_cast<MobView*>(m_mob10)->GetTarget()->GetPos().v;
        dir.v = _mm_sub_ps(pos.v, reinterpret_cast<MobView*>(m_mob10)->m_center430.v);
    } else {
        const int action = reinterpret_cast<MobView*>(m_mob10)->m_action11d0.m_actionIdB8;
        if (action >= 0x208 && action <= 0x211) {
            Eva::EmVector from = Eva::EmMathConst::vW;
            static_cast<MobBodyView*>(vf42())->GetSlotPosition210(&from, 1);
            dir.v = _mm_sub_ps(pos.v, from.v);
        } else if ((action >= 0x12c && action <= 0x199) ||
                   reinterpret_cast<MobView*>(m_mob10)->GetRunningSkillKind() == 0) {
            if (reinterpret_cast<MobView*>(m_mob10)->GetLockTarget() != nullptr) {
                pos.v = reinterpret_cast<MobView*>(m_mob10)->m_targetPos450.v;
                dir.v = _mm_sub_ps(pos.v, reinterpret_cast<MobView*>(m_mob10)->m_center430.v);
            }
        }
    }

    // Right above or below the target it keeps to where it started from.
    int above = 0;
    Eva::EmVector look = dir;
    if (AbsoluteOf(look.y) > 1.0f) {
        look.y = 0.0f;
        if (look.z * look.z + look.x * look.x < 1.0f) {
            above = 1;
        }
    }
    if (above == 0) {
        SaveMobPosAndDir();
    }

    if (turns != 0) {
        const float current = reinterpret_cast<MobView*>(m_mob10)->m_yaw1cb0;
        if (above != 0) {
            look.v = _mm_sub_ps(pos.v, m_savedPos160.v);
        } else {
            look.v = dir.v;
        }
        if (m_trackingFlags150 & 0x10u) {
            look.v = _mm_mul_ps(look.v, _mm_set1_ps(-1.0f));
        }
        float yaw;
        MobStateUtil::DirToAngles(&look, nullptr, &yaw);
        MobBodyView* body = static_cast<MobBodyView*>(vf42());
        const Eva::Skeleton* skeleton = body->GetSkeleton530();
        const Eva::Transform& root = skeleton->GetNodeLocalTransform(body->GetNodeOfBone208(0));
        Eva::EmVector angles;
        GetEulerAngles(reinterpret_cast<const Eva::EmQuat*>(&root.rotate), &angles.x, &angles.y, &angles.z);
        if (AbsoluteOf(angles.y) > g_mob_turn_min) {
            yaw -= angles.y;
        }
        yaw = BattleUtil::NearestAngle(current, yaw);
        sub_1400d8ef0(reinterpret_cast<MobView*>(m_mob10), (yaw - current) * rate + current, 1);
    }
    if (tilts != 0) {
        const float current = reinterpret_cast<MobView*>(m_mob10)->m_pitch1cb8;
        if (above != 0) {
            look.v = _mm_sub_ps(pos.v, m_savedDir170.v);
        } else {
            look.v = dir.v;
        }
        if (m_trackingFlags150 & 0x20u) {
            look.v = _mm_mul_ps(look.v, _mm_set1_ps(-1.0f));
        }
        float pitch;
        MobStateUtil::DirToAngles(&look, &pitch, nullptr);
        pitch = BattleUtil::NearestAngle(current, pitch);
        reinterpret_cast<MobView*>(m_mob10)->SetPitch((pitch - current) * rate + current, 0);
    }
}

// 0x1400f8930 (vtable slot [11]: BAC Type 0x06 ChargeControl A)
void MobAction::vf11() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_CHARGE_A);
    if (tl == nullptr) {
        return;
    }
    const BacType06Charge* item =
        static_cast<const BacType06Charge*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_hdr.m_duration02 != 0 && sub_14001fa10(&item->m_hdr) != 0) {
            if (item->m_mode08 == 1) {
                reinterpret_cast<MobView*>(m_mob10)->m_chargeA9f0->m_flags10 |= 2u;
            }
            int startFixed = static_cast<int>(item->m_hdr.m_startTime00) << 16;
            int endFixed = static_cast<int>(
                static_cast<std::int16_t>(item->m_hdr.m_startTime00 + item->m_hdr.m_duration02)) << 16;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeA9f0->m_start18 = startFixed;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeA9f0->m_end1c = endFixed;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeA9f0->m_length20 =
                static_cast<int>(item->m_loopFrame0c) << 16;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeA9f0->m_bone2c = item->m_param0a;
            return;
        }
    }
}

// 0x1400f8130 (vtable slot [12]: BAC Type 0x07 BcmCallback / Cancel Flags)
void MobAction::vf12() {
    m_cancelWindows180[0].clear();
    m_cancelWindows180[1].clear();
    m_cancelWindows180[2].clear();
    m_cancelWindows180[3].clear();
    m_cancelWindows180[4].clear();
    m_cancelWindows180[5].clear();
    m_cancelWindows180[6].clear();
    m_cancelWindows180[7].clear();
    m_cancelWindows180[8].clear();
    m_cancelWindows180[9].clear();
    m_cancelWindows180[10].clear();
    m_cancelWindows180[11].clear();
    m_cancelWindows180[12].clear();
    m_cancelWindows180[13].clear();
    m_cancelWindows180[14].clear();
    m_cancelWindows180[15].clear();
    m_cancelWindows180[16].clear();
    m_cancelWindows180[17].clear();
    m_cancelWindows180[18].clear();
    m_cancelWindows180[19].clear();
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_BCM_CALLBACK);
    if (tl == nullptr) {
        return;
    }
    const BacType07BcmCallback* item =
        static_cast<const BacType07BcmCallback*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_hdr.m_duration02 == 0 || sub_14001fa10(&item->m_hdr) == 0) {
            continue;
        }
        int start = static_cast<std::uint16_t>(item->m_hdr.m_startTime00);
        int end = start + static_cast<std::uint16_t>(item->m_hdr.m_duration02);
        std::uint32_t mask = item->m_cancelFlags08;

        if (mask & BAC_CANCEL_BIT_00) PushCancelRange(&m_cancelWindows180[0], start, end);
        if (mask & BAC_CANCEL_BIT_01) PushCancelRange(&m_cancelWindows180[1], start, end);
        if (mask & BAC_CANCEL_BIT_02) PushCancelRange(&m_cancelWindows180[2], start, end);
        if (mask & BAC_CANCEL_BIT_03) PushCancelRange(&m_cancelWindows180[3], start, end);
        if (mask & BAC_CANCEL_BIT_04) PushCancelRange(&m_cancelWindows180[4], start, end);
        if (mask & BAC_CANCEL_BIT_07) PushCancelRange(&m_cancelWindows180[5], start, end);
        if (mask & BAC_CANCEL_BIT_08) PushCancelRange(&m_cancelWindows180[6], start, end);
        if (mask & BAC_CANCEL_BIT_09) PushCancelRange(&m_cancelWindows180[7], start, end);
        if (mask & BAC_CANCEL_BIT_10) PushCancelRange(&m_cancelWindows180[8], start, end);
        if (mask & BAC_CANCEL_BIT_11) PushCancelRange(&m_cancelWindows180[9], start, end);
        if (mask & BAC_CANCEL_BIT_12) PushCancelRange(&m_cancelWindows180[10], start, end);
        if (mask & BAC_CANCEL_BIT_13) PushCancelRange(&m_cancelWindows180[11], start, end);
        if (mask & BAC_CANCEL_BIT_14) PushCancelRange(&m_cancelWindows180[12], start, end);
        if (mask & BAC_CANCEL_BIT_15) PushCancelRange(&m_cancelWindows180[13], start, end);
        if (mask & BAC_CANCEL_BIT_16) PushCancelRange(&m_cancelWindows180[14], start, end);
        if (mask & BAC_CANCEL_BIT_17) PushCancelRange(&m_cancelWindows180[15], start, end);
        if (mask & BAC_CANCEL_BIT_18) PushCancelRange(&m_cancelWindows180[16], start, end);
        if (mask & BAC_CANCEL_BIT_19) PushCancelRange(&m_cancelWindows180[17], start, end);
        if (mask & BAC_CANCEL_BIT_20) PushCancelRange(&m_cancelWindows180[18], start, end);
        if (mask & BAC_CANCEL_BIT_21) PushCancelRange(&m_cancelWindows180[19], start, end);
    }
}

// 0x1400fc290 (vtable slot [15]: BAC Type 0x09 Projectile / BSA Shot)
void MobAction::vf15() {
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    if (mob != nullptr && mob->IsProjectileBlocked208() != 0) {
        return;
    }
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_PROJECTILE);
    if (tl == nullptr) {
        return;
    }
    const BacType09Projectile* item =
        static_cast<const BacType09Projectile*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig != BAC_TRIGGER_ENTER && trig != BAC_TRIGGER_ENTER_AND_EXIT) {
            continue;
        }
        if (m_replayCount100 > 0 && (item->m_spawnFlags2e & 8u) == 0) {
            continue;
        }
        ShotManagerView* shotMgr = g_shotManager_14157f960;
        if (item->m_spawnFlags2e & 0x10u) {
            BattleManagerView* mgr = g_battleManager_1415681c0;
            if (mgr == nullptr) {
                continue;
            }
            for (int m = 0; m < 14; ++m) {
                MobView* target = mgr->m_mobs3a58[m];
                if (target != nullptr && target != reinterpret_cast<MobView*>(m_mob10)) {
                    sub_14025d420(shotMgr, item, reinterpret_cast<MobView*>(m_mob10), target, -1);
                    if (item->m_shotBank2c == 0) {
                        sub_140179750(g_hudManager_14157f0b8, reinterpret_cast<MobView*>(m_mob10)->m_slotIndex44);
                    }
                }
            }
        } else {
            void* shot = sub_14025d420(shotMgr, item, reinterpret_cast<MobView*>(m_mob10), nullptr, -1);
            if (shot != nullptr) {
                if (item->m_spawnFlags2e & 1u) {
                    if (item->m_maxActive34 == 0 ||
                        sub_14025d620(shotMgr, item->m_shotBank2c, item->m_bsaEntryId08,
                                      reinterpret_cast<MobView*>(m_mob10)) >= item->m_maxActive34) {
                        sub_1400f69d0(reinterpret_cast<MobView*>(m_mob10), shot, m_activeSkillSlot364);
                    }
                }
                if (item->m_spawnFlags2e & 4u) {
                    sub_140157fc0(g_battleManager_1415681c0,
                                  reinterpret_cast<MobView*>(m_mob10)->m_slotIndex44, shot);
                }
                if (item->m_shotBank2c == 0) {
                    sub_140179750(g_hudManager_14157f0b8, reinterpret_cast<MobView*>(m_mob10)->m_slotIndex44);
                }
            }
        }
    }
}

// 0x1400fc500 (vtable slot [17]: BAC Type 0x0b Sound)
void MobAction::vf17() {
    if (m_unk3a8 == 0 && m_mob10 != nullptr && reinterpret_cast<MobView*>(m_mob10)->IsProjectileBlocked208() != 0) {
        return;
    }
    if (m_unk3c0 == 1) {
        return;
    }
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_SOUND);
    if (tl == nullptr) {
        return;
    }
    // Of the items with flag 4 that start together one is picked at random.
    int count = 0;
    const BacType0BSound* choices[32] = {};
    const BacType0BSound* items = static_cast<const BacType0BSound*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType0BSound* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        const int kind = item->m_kind08;
        if (m_unk3c0 == 2 && (kind == 1 || kind == 3 || kind == 0xb || kind == 0xc)) {
            continue;
        }
        if (item->m_flags0a & 2u) {
            if (trig == BAC_TRIGGER_ENTER) {
                reinterpret_cast<MobView*>(m_mob10)->m_sound9d8->Play(kind, item->m_cue0c, item->m_flags0a);
            } else if (trig == BAC_TRIGGER_EXIT) {
                reinterpret_cast<MobView*>(m_mob10)->m_sound9d8->StopFollowing(kind, item->m_cue0c);
            }
        } else if (item->m_flags0a & 4u) {
            if (count < 32) {
                choices[count++] = item;
            }
        } else {
            if ((item->m_flags0a & 0x20u) && !(reinterpret_cast<MobView*>(m_mob10)->m_chargeA9f0->m_flags10 & 1u) &&
                !(reinterpret_cast<MobView*>(m_mob10)->m_chargeB9f8->m_flags10 & 1u)) {
                continue;
            }
            if (item->m_flags0a & 0x200u) {
                reinterpret_cast<MobView*>(m_mob10)->m_sound9d8->StopAll100();
            } else if (item->m_flags0a & 0x400u) {
                reinterpret_cast<MobView*>(m_mob10)->m_sound9d8->Stop100(kind, item->m_cue0c);
            } else if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                reinterpret_cast<MobView*>(m_mob10)->m_sound9d8->Play(kind, item->m_cue0c, item->m_flags0a);
            }
        }
    }

    for (int i = 0; i < count; ++i) {
        const BacType0BSound* first = choices[i];
        if (first == nullptr) {
            continue;
        }
        int found = 0;
        const BacType0BSound* together[32] = {};
        for (int j = 0; j < count; ++j) {
            const BacType0BSound* other = choices[j];
            if (other != nullptr && first->m_hdr.m_startTime00 == other->m_hdr.m_startTime00) {
                together[found++] = other;
                choices[j] = nullptr;
            }
        }
        if (found > 0) {
            const int pick =
                reinterpret_cast<MobRandomView*>(reinterpret_cast<MobView*>(m_mob10)->m_random90)->Next() % found;
            const BacType0BSound* item = together[pick];
            reinterpret_cast<MobView*>(m_mob10)->m_sound9d8->Play(item->m_kind08, item->m_cue0c, item->m_flags0a);
        }
    }
}

// 0x1400fb990 (vtable slot [18]: BAC Type 0x0e MobStatusFlags; misnamed ??_GMobAction in auto-symbols)
void MobAction::vf18() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_MOB_STATUS_FLAGS);
    if (tl == nullptr) {
        return;
    }
    const BacType0EMobStatusFlags* item =
        static_cast<const BacType0EMobStatusFlags*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        std::uint32_t f = item->m_flags08;
        if (static_cast<unsigned int>(trig) <= 1u) {
            if (f & 1u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x100000u;
            if (item->m_flags08 & 2u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x200000u;
            if (item->m_flags08 & 4u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x400000u;
            if (item->m_flags08 & 8u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x800000u;
            if (item->m_flags08 & 0x10u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x1000000u;
        } else {
            if (f & 1u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x100000u;
            if (item->m_flags08 & 2u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x200000u;
            if (item->m_flags08 & 4u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x400000u;
            if (item->m_flags08 & 8u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x800000u;
            if (item->m_flags08 & 0x10u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x1000000u;
        }
    }
}

// 0x1400f9d30 (vtable slot [19]: BAC Type 0x0c Targeting / Collision Flags)
void MobAction::vf19() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_TARGET_COL_FLAGS);
    if (tl == nullptr) {
        return;
    }
    const BacType0CTargetColFlags* item =
        static_cast<const BacType0CTargetColFlags*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    void* subTarget = nullptr;
    MobSub11B8* s11b8 = reinterpret_cast<MobView*>(m_mob10)->m_sub11b8;
    if (s11b8 != nullptr && s11b8->m_inner08 != nullptr) {
        subTarget = s11b8->m_inner08->m_target00;
    }

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        std::uint32_t f = item->m_flags08;
        if (static_cast<unsigned int>(trig) <= 1u) {
            if (f & 1u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x20u;
            if (item->m_flags08 & 2u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 |= 0x10u;
            if (subTarget != nullptr) {
                if (item->m_flags08 & 4u) sub_1402a02a0(subTarget, 0, 1);
                if (item->m_flags08 & 8u) sub_1402a02a0(subTarget, 1, 1);
            }
        } else {
            if (f & 1u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x20u;
            if (item->m_flags08 & 2u) reinterpret_cast<MobView*>(m_mob10)->m_flags54 &= ~0x10u;
            if (subTarget != nullptr) {
                if (item->m_flags08 & 4u) sub_1402a02a0(subTarget, 0, 0);
                if (item->m_flags08 & 8u) sub_1402a02a0(subTarget, 1, 0);
            }
        }
    }
}

// 0x1400fbb30 (vtable slot [20]: BAC Type 0x0d PartInvisibility)
void MobAction::vf20() {
    if (m_mob10 == nullptr || m_curBacFileB0 == nullptr || m_curBacEntryC0 == nullptr) {
        return;
    }
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_PART_INVISIBILITY);
    if (tl == nullptr) {
        return;
    }
    const BacType0DPartInvisibility* items =
        static_cast<const BacType0DPartInvisibility*>(sub_140195cf0(tl, m_curBacFileB0));
    if (items == nullptr) {
        return;
    }
    int curFrame = GetEffectiveFrameInline(this);
    for (std::ptrdiff_t i = 0; i < tl->m_count02; ++i) {
        const BacType0DPartInvisibility* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
            MobBodyView* body = static_cast<MobBodyView*>(vf42());
            if (body != nullptr) {
                int bit = 1 << static_cast<std::uint8_t>(item->m_visMode0a);
                if (bit & 2) {
                    body->SetPartInvisibility(item->m_partId08, 0);
                } else if (bit & 1) {
                    body->SetPartInvisibility(item->m_partId08, 1);
                }
            }
        }
    }
}

// 0x1401007a0 (vtable slot [23]: BAC Type 0x0f funcType == 1 flag)
void MobAction::vf23() {
    m_flags20 &= ~2u;
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_FUNCTION);
    if (tl == nullptr) {
        return;
    }
    const BacType0FFunction* item =
        static_cast<const BacType0FFunction*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_funcType08 == 1) {
            int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
            if (trig != BAC_TRIGGER_INACTIVE && static_cast<unsigned int>(trig) <= 1u) {
                m_flags20 |= 2u;
            }
        }
    }
}

// 0x140100880 (vtable slot [24]: BAC Type 0x0f funcType == 5 callback)
void MobAction::vf24() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_FUNCTION);
    if (tl == nullptr) {
        return;
    }
    const BacType0FFunction* item =
        static_cast<const BacType0FFunction*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_funcType08 == 5) {
            int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
            if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                MobCbObjC8A70* obj = sub_1400c8a70(reinterpret_cast<MobView*>(m_mob10));
                obj->Invoke40(reinterpret_cast<MobView*>(m_mob10), item->m_param0c);
            }
        }
    }
}

// 0x140100260 (vtable slot [26]: BAC Type 0x0f funcType == 0x4d loop/skip window)
void MobAction::vf26() {
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    if (body->GetAnimSeqHolder(-1) == nullptr) {
        return;
    }
    m_loopActive128 = 0;
    m_loopStart12c = -1;
    m_loopEnd130 = -1;
    m_loopMode138 = 0;
    m_loopParam13c[0] = 0;
    m_loopParam13c[1] = 0;
    m_loopParam13c[2] = 0;

    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_FUNCTION);
    if (tl == nullptr) {
        return;
    }
    const BacType0FFunction* item =
        static_cast<const BacType0FFunction*>(sub_140195cf0(tl, m_curBacFileB0));

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_funcType08 == 0x4d &&
            static_cast<std::uint16_t>(item->m_hdr.m_duration02) >= 2u &&
            sub_14001fa10(&item->m_hdr) != 0) {
            int startFixed = static_cast<int>(item->m_hdr.m_startTime00) << 16;
            int endFixed = static_cast<int>(
                static_cast<std::int16_t>(item->m_hdr.m_startTime00 + item->m_hdr.m_duration02)) << 16;
            if (m_loopCursor134 == -1 ||
                static_cast<unsigned int>(startFixed) >= static_cast<unsigned int>(m_loopCursor134)) {
                m_loopActive128 = 1;
                m_loopStart12c = startFixed;
                m_loopEnd130 = endFixed;
                int mode = static_cast<int>(item->m_param0c);
                m_loopMode138 = mode;
                if (mode != 1) {
                    m_loopParam13c[0] = 0;
                    m_loopParam13c[1] = 0;
                    m_loopParam13c[2] = 0;
                } else {
                    m_loopParam13c[0] = static_cast<int>(item->m_param10);
                    m_loopParam13c[1] = static_cast<int>(item->m_param14);
                    m_loopParam13c[2] = static_cast<int>(item->m_param18);
                }
                return;
            }
        }
    }
}

// 0x1400f7b40 (vtable slot [29]: BAC Type 0x13 AuraEffect)
void MobAction::vf29() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_AURA_EFFECT);
    if (tl == nullptr) {
        return;
    }
    const BacType13AuraEffect* item =
        static_cast<const BacType13AuraEffect*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
            if (m_replayCount100 <= 0 || (item->m_flags0a & 8u) != 0) {
                void* auraCtrl = reinterpret_cast<MobView*>(m_mob10)->m_auraCtrlA00;
                if (auraCtrl != nullptr) {
                    sub_140102af0(auraCtrl, item->m_auraType08, item->m_flags0a);
                }
            }
        }
    }
}

// 0x1400f8a40 (vtable slot [30]: BAC Type 0x14 HomingMovement)
void MobAction::vf30() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_HOMING_MOVEMENT);
    if (tl == nullptr) {
        return;
    }
    const BacType14HomingMovement* item =
        static_cast<const BacType14HomingMovement*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE || m_replayCount100 > 0) {
            continue;
        }
        std::uint16_t flags = item->m_flags0a;
        if (trig == BAC_TRIGGER_EXIT) {
            if (flags & 2u) {
                sub_1400d55c0(reinterpret_cast<MobView*>(m_mob10));
            }
            continue;
        }
        if (trig == BAC_TRIGGER_ENTER || (trig == BAC_TRIGGER_ENTER_AND_EXIT && (flags & 2u) == 0)) {
            HomingParam param;
            param.m_type00 = 0;
            param.m_flags02 = 0;
            param.m_speed04 = 0.0f;
            param.m_unk08 = 0;
            param.m_unk0c = 0;
            param.m_unk10 = 0;
            param.m_offset20 = Eva::EmMathConst::vZero;

            param.m_type00 = item->m_homingType08;
            param.m_flags02 = flags;
            param.m_speed04 = item->m_speed0c;
            param.m_unk08 = item->m_unk10;
            param.m_unk0c = item->m_unk20;
            param.m_unk10 = item->m_unk24;
            param.m_offset20.x = item->m_offsetX14;
            param.m_offset20.y = item->m_offsetY18;
            param.m_offset20.z = item->m_offsetZ1c;
            sub_1400d72e0(reinterpret_cast<MobView*>(m_mob10), &param);
        }
    }
}

// 0x1400f9920 (vtable slot [31]: BAC Type 0x15 EyeMovement / FaceAnim)
void MobAction::vf31() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_EYE_MOVEMENT);
    if (tl == nullptr) {
        return;
    }
    const BacType15EyeMovement* item =
        static_cast<const BacType15EyeMovement*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        if ((item->m_flags0a & 1u) == 0 && m_replayCount100 > 0) {
            continue;
        }
        if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
            sub_1400d1a10(reinterpret_cast<MobView*>(m_mob10),
                          item->m_faceType08, item->m_arg0c, item->m_arg0e,
                          item->m_arg10, item->m_arg14,
                          item->m_arg18, item->m_arg1c, 0);
        }
    }
}

// 0x1400f8820 (vtable slot [35]: BAC Type 0x19 ChargeControl B)
void MobAction::vf35() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_CHARGE_B);
    if (tl == nullptr) {
        return;
    }
    const BacType06Charge* item =
        static_cast<const BacType06Charge*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_hdr.m_duration02 != 0 && sub_14001fa10(&item->m_hdr) != 0) {
            if (item->m_mode08 == 1) {
                reinterpret_cast<MobView*>(m_mob10)->m_chargeB9f8->m_flags10 |= 2u;
            }
            int startFixed = static_cast<int>(item->m_hdr.m_startTime00) << 16;
            int endFixed = static_cast<int>(
                static_cast<std::int16_t>(item->m_hdr.m_startTime00 + item->m_hdr.m_duration02)) << 16;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeB9f8->m_start18 = startFixed;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeB9f8->m_end1c = endFixed;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeB9f8->m_length20 =
                static_cast<int>(item->m_loopFrame0c) << 16;
            reinterpret_cast<MobView*>(m_mob10)->m_chargeB9f8->m_bone2c = item->m_param0a;
            return;
        }
    }
}

// 0x1400f7c40 (vtable slot [39]: BAC Type 0x1e MobParam)
void MobAction::vf39() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_MOB_PARAM_1E);
    if (tl == nullptr) {
        return;
    }
    const BacType1EMobParam* items =
        static_cast<const BacType1EMobParam*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType1EMobParam* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig != BAC_TRIGGER_INACTIVE && m_replayCount100 <= 0) {
            if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                float v = item->m_value08;
                sub_1400d7130(reinterpret_cast<MobView*>(m_mob10), &v);
            }
            return;
        }
    }
}

// ============================================================================
// Group D: Hitboxes, throws, physics and animation loops
// ============================================================================

// 0x1400f4df0
// Every hitbox of an action keeps one hit id for as long as the action runs, so
// the same swing cannot hit a target twice.
int MobAction::GetOrAllocHitId(std::map<int, int>& ids, int key) {
    auto it = ids.find(key);
    if (it != ids.end()) {
        return it->second;
    }
    int id = Hit::AllocHitId();
    ids.insert(std::make_pair(key, id));
    return id;
}

// 0x1400f5be0
void MobAction::OnHitboxHit(void* self, const HitResultEntry* hit) {
    if (hit != nullptr) {
        int* hitCount = static_cast<int*>(hit->m_defenderUserPtr58);
        if (hitCount != nullptr) {
            *hitCount = 1;
        }
    }
}

// 0x1400f6510
// Turns the numbers of a Type 0x01 item into a world-space sphere, capsule or box.
void MobAction::BuildHitShape(const BacType01Hitbox* item, const Eva::EmMatrix* matrix, HitShape* out,
                              int ignoreCostumeScale) {
    float scale = 1.0f;
    float lift = 0.0f;
    MobView* mob = reinterpret_cast<MobView*>(m_mob10);
    if (mob != nullptr && vf42() != nullptr &&
        (reinterpret_cast<MobView*>(m_mob10)->m_kind40 == 0 || reinterpret_cast<MobView*>(m_mob10)->m_kind40 == 3)) {
        MobBodyView* body = static_cast<MobBodyView*>(vf42());
        void* table = sub_14086a7d0(g_charaDb_141568308);
        CharaParamView** holder = reinterpret_cast<MobView*>(m_mob10)->m_param4d0;
        CharaParamView* param = holder != nullptr ? *holder : nullptr;
        int charaCode = body->GetCharaCodeF0();
        int costume = param != nullptr ? (*reinterpret_cast<MobView*>(m_mob10)->m_param4d0)->m_costume160 : 0;
        costume = costume >= 0 ? costume : 0;
        float ratio = 1.0f;
        if (ignoreCostumeScale == 0) {
            const CharaScaleRecord* record = sub_14085c850(table, charaCode, costume);
            if (record != nullptr) {
                int skill = sub_1400c87a0(reinterpret_cast<MobView*>(m_mob10));
                int alt = static_cast<MobBodyView*>(vf42())->UsesAltScale350(-1);
                scale = record->m_scale04;
                if (skill >= 0) {
                    scale = record->m_scale08;
                }
                if (alt != 0) {
                    scale = record->m_altScale0c;
                    ratio = scale;
                } else {
                    ratio = record->m_altScale0c;
                }
            }
        }
        static const int s_tg4 = sub_140290000("TG4");
        mob = reinterpret_cast<MobView*>(m_mob10);
        if ((mob->m_flagsB0 & 1u) == 0 && mob->m_charaCodeBC != s_tg4 && item->m_boneIndex16 == 0) {
            Eva::EmVector feet;
            body->GetSlotPosition210(&feet, 0);
            __m128 pos = _mm_loadu_ps(&reinterpret_cast<MobView*>(m_mob10)->m_pos1a70.x);
            lift = (_mm_cvtss_f32(_mm_shuffle_ps(pos, pos, 0x55)) - feet.y) * ((1.0f - ratio) + 1.0f);
        }
    }

    _mm_storeu_ps(&out->m_pos10.x, _mm_setr_ps(scale * item->m_params18[0], (lift + item->m_params18[1]) * scale,
                                            scale * item->m_params18[2], 1.0f));
    _mm_storeu_ps(&out->m_pos10.x,
                  _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(out->m_pos10.y), matrix->r[1]),
                                                   _mm_mul_ps(_mm_set1_ps(out->m_pos10.x), matrix->r[0])),
                                        _mm_mul_ps(_mm_set1_ps(out->m_pos10.z), matrix->r[2])),
                             matrix->r[3]));

    switch (item->m_shapeFlags12 & 0xf) {
    case 0:
    case 3:
        out->m_type00 = 0;
        out->m_size20.x = scale * item->m_params18[3];
        break;
    case 1:
    case 4: {
        out->m_type00 = 1;
        out->m_size20.x = scale * item->m_params18[3];
        _mm_storeu_ps(&out->m_axisX30.x, _mm_setr_ps(scale * item->m_params18[4], scale * item->m_params18[5],
                                                  scale * item->m_params18[6], 1.0f));
        _mm_storeu_ps(&out->m_axisY40.x, _mm_setr_ps(scale * item->m_params18[7], scale * item->m_params18[8],
                                                  scale * item->m_params18[9], 1.0f));
        __m128 r0 = _mm_loadu_ps(matrix->m[0]);
        __m128 r1 = _mm_loadu_ps(matrix->m[1]);
        __m128 r2 = _mm_loadu_ps(matrix->m[2]);
        __m128 r3 = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
        _mm_storeu_ps(&out->m_axisX30.x,
                      _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(out->m_axisX30.y), r1),
                                                       _mm_mul_ps(_mm_set1_ps(out->m_axisX30.x), r0)),
                                            _mm_mul_ps(_mm_set1_ps(out->m_axisX30.z), r2)),
                                 r3));
        _mm_storeu_ps(&out->m_axisY40.x,
                      _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(out->m_axisY40.y), r1),
                                                       _mm_mul_ps(_mm_set1_ps(out->m_axisY40.x), r0)),
                                            _mm_mul_ps(_mm_set1_ps(out->m_axisY40.z), r2)),
                                 r3));
        break;
    }
    case 2:
    case 5: {
        Eva::EmMatrix rotation;
        sub_1400a85b0(&rotation, item->m_params18[6], item->m_params18[7], item->m_params18[8]);
        if (m_mob10 != nullptr) {
            Eva::EmMatrix world = Eva::EmMathConst::mIdentity;
            sub_140096150(reinterpret_cast<MobView*>(m_mob10), &world);
            PostMultiplyMatrix(&rotation, &world);
        }
        __m128 origin = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
        out->m_type00 = 2;
        out->m_size20.x = scale * item->m_params18[3];
        out->m_size20.y = scale * item->m_params18[4];
        out->m_size20.z = scale * item->m_params18[5];
        _mm_storeu_ps(&out->m_axisX30.x, rotation.r[0]);
        _mm_storeu_ps(&out->m_axisY40.x, rotation.r[1]);
        _mm_storeu_ps(&out->m_axisZ50.x, rotation.r[2]);
        _mm_storeu_ps(&out->m_origin60.x, origin);
        break;
    }
    }
}

__forceinline void MobAction::SetLockTargetSlot(int hitboxIdx, std::int16_t slot) {
    if (m_lockTargetMap3e0.find(hitboxIdx) != m_lockTargetMap3e0.end()) {
        m_lockTargetMap3e0.erase(hitboxIdx);
    }
    m_lockTargetMap3e0.insert(std::make_pair(hitboxIdx, slot));
}

__forceinline std::int16_t MobAction::GetLockTargetSlot(int hitboxIdx) {
    auto it = m_lockTargetMap3e0.find(hitboxIdx);
    if (it == m_lockTargetMap3e0.end()) {
        return -1;
    }
    int key = hitboxIdx;
    return m_lockTargetMap3e0[key];
}

static __forceinline void PostTranslate(Eva::EmMatrix& m, const Eva::EmVector& pos) {
    float x = VecX(pos);
    float y = VecY(pos);
    float z = VecZ(pos);
    for (int i = 0; i < 4; ++i) {
        float w = m.m[i][3];
        m.m[i][0] += w * x;
        m.m[i][1] += w * y;
        m.m[i][2] += w * z;
    }
}

// 0x1400f7110 (vtable slot [5]: BAC Type 0x01 Hitbox)
// Hands this frame's hitboxes to the Hit manager, which tests them against the
// bodies of the other side.
void MobAction::vf05() {
    if (m_mob10 != nullptr) {
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob->m_state15c0 >= 0x2b && mob->m_state15c0 <= 0x2d) {
            return;
        }
        if (mob->m_flags54 & 0x100u) {
            return;
        }
    }
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_HITBOX);
    if (tl == nullptr) {
        return;
    }
    if (m_hitboxHitCounts368.size() != static_cast<std::size_t>(tl->m_count02)) {
        m_hitboxHitCounts368.resize(tl->m_count02);
    }
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    if (body == nullptr) {
        return;
    }
    const BacType01Hitbox* items = static_cast<const BacType01Hitbox*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType01Hitbox* item = &items[i];
        if ((reinterpret_cast<MobView*>(m_mob10)->m_flags5c & 0x2000u) && m_hitboxHitCounts368.at(i) != 0) {
            continue;
        }
        if ((item->m_hitboxFlags0a & 0x2000u) && m_hitboxHitCounts368.at(i) != 0) {
            continue;
        }
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE || trig == BAC_TRIGGER_EXIT) {
            continue;
        }
        MobView* owner = reinterpret_cast<MobView*>(m_mob10);
        if ((item->m_hitboxFlags0a & 0x80u) && owner->m_targetMode2134 <= 1 && owner->m_lockTarget2020 != nullptr) {
            owner = owner->m_lockTarget2020;
            body = owner->m_body4d8;
            if (body == nullptr) {
                continue;
            }
        }
        if ((item->m_hitboxFlags0a & 1u) && (reinterpret_cast<MobView*>(m_mob10)->m_flags54 & 0x400u) == 0) {
            continue;
        }
        if (body == nullptr) {
            continue;
        }

        Eva::EmMatrix matrix;
        if (item->m_boneIndex16 == 0) {
            Eva::EmVector feet;
            Eva::EmVector base;
            Eva::EmMatrix world;
            body->GetSlotPosition210(&feet, 0);
            body->GetSlotPosition210(&base, 4);
            sub_140096150(owner, &world);
            Eva::EmVector pos = TransformCoord(feet - base, world) + base;
            sub_140096150(owner, &matrix);
            PostTranslate(matrix, pos);
        } else {
            body->GetBoneMatrix240(&matrix, item->m_boneIndex16);
        }

        HitShape shape;
        std::memset(&shape, 0, sizeof(shape));
        std::uint8_t kind = item->m_shapeFlags12 & 0xf;
        BuildHitShape(item, &matrix, &shape, kind >= 3 && kind <= 5);

        if (item->m_hitboxFlags0a & 8u) {
            HitSensorVolume sensor;
            sensor.m_hitId70 = GetOrAllocHitId(m_sensorIdMap398, i);
            sensor.m_shape00 = shape;
            sensor.m_mob78 = m_mob10;
            static_cast<Hit*>(m_hitManager18)->AddSensor(sensor);
            continue;
        }

        HitAttackVolume attack;
        attack.m_shape00 = shape;
        attack.m_hitId74 = GetOrAllocHitId(m_hitboxIdMap388, i);
        attack.m_targetMobSlotDA = -1;
        if (item->m_hitboxFlags0a & 1u) {
            MobView* mob = reinterpret_cast<MobView*>(m_mob10);
            if (mob->m_link1e20 != nullptr) {
                attack.m_layer78 = Hit::GetAttackLayer(reinterpret_cast<Mob*>(mob->m_link1e20));
            } else {
                attack.m_layer78 = Hit::GetAttackLayer(m_mob10) == HIT_LAYER_ATTACK_PLAYER ? HIT_LAYER_ATTACK_ENEMY
                                                                                           : HIT_LAYER_ATTACK_PLAYER;
            }
        } else if (item->m_hitboxFlags0a & 0x100u) {
            attack.m_layer78 = Hit::GetSpecialLayer2A_2B(m_mob10);
        } else if (item->m_hitboxFlags0a & 0x10u) {
            attack.m_layer78 = Hit::GetSpecialLayer2C_2D(m_mob10);
        } else if (item->m_hitboxFlags0a & 0x20u) {
            attack.m_layer78 = Hit::GetSpecialLayer2E_2F(m_mob10);
        } else if (item->m_hitboxFlags0a & 0x800u) {
            attack.m_layer78 = Hit::GetSpecialLayer30_31(m_mob10);
        } else if (item->m_hitboxFlags0a & 0x1000u) {
            attack.m_layer78 = Hit::GetSpecialLayer32_33(m_mob10);
        } else if (item->m_hitboxFlags0a & 2u) {
            attack.m_layer78 = Hit::GetDefendLayer(m_mob10);
        } else if (item->m_shapeFlags12 & 0x10u) {
            attack.m_layer78 = Hit::GetAttackLayer(m_mob10);
            if (!HasLockTargetEntry(i)) {
                std::int16_t slot = 0xe;
                MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                if (mob->m_targetMode2134 <= 1 && mob->m_lockTarget2020 != nullptr) {
                    slot = static_cast<std::int16_t>(mob->m_lockTarget2020->m_slotIndex44);
                }
                SetLockTargetSlot(i, slot);
            }
            attack.m_targetMobSlotDA = GetLockTargetSlot(i);
        } else {
            attack.m_layer78 = Hit::GetAttackLayer(m_mob10);
        }

        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        attack.m_ownerMobSlot7c = mob->m_slotIndex44;
        attack.m_onHitCallback80 = &MobAction::OnHitboxHit;
        attack.m_callbackUserData88 = this;
        attack.m_userPtr90 = &m_hitboxHitCounts368.at(i);
        attack.m_bdmBank98 = item->m_bdmBank13;
        attack.m_bdmEntryId9c = item->m_bdmEntryId08;

        const BdmFile* bdm;
        switch (attack.m_bdmBank98) {
        case BDM_BANK_CMN:
            bdm = mob->m_cmnBdm4f0;
            break;
        case BDM_BANK_CHARA:
            bdm = mob->m_charaBdm4f8;
            break;
        case BDM_BANK_SKILL: {
            int slot = GetActiveSkillSlot();
            if (static_cast<unsigned int>(slot) > 8u) {
                return;
            }
            bdm = reinterpret_cast<MobView*>(m_mob10)->m_skillBdm500[slot];
            break;
        }
        default:
            return;
        }
        if (bdm == nullptr) {
            return;
        }

        const MobCommandView* command =
            static_cast<const MobCommandView*>(reinterpret_cast<MobView*>(m_mob10)->m_command4e8);
        if (command != nullptr && command->m_bcmFileEa8 != nullptr && command->m_bcmEntryEb0 != nullptr) {
            attack.m_bcmEntryIndexA0 = sub_140195e60(command->m_bcmFileEa8, command->m_bcmEntryEb0);
        }
        int skillSlot = GetActiveSkillSlot();
        attack.m_unkB2 = item->m_unk14;
        attack.m_hitFlagsB4 = item->m_hitboxFlags0a;
        attack.m_unkAC = item->m_damageMax12_0c;
        attack.m_unkAE = item->m_unk0e;
        attack.m_unkB0 = item->m_unk10;
        attack.m_skillSlotA4 = skillSlot;
        attack.m_unkCE = 0;
        if (static_cast<unsigned int>(skillSlot) <= 5u) {
            attack.m_unkCE = reinterpret_cast<MobView*>(m_mob10)->m_unk6674;
        }
        static_cast<Hit*>(m_hitManager18)->AddAttack(attack, 1);
    }
}

// 0x1400fa170 (vtable slot [27]: BAC Type 0x11 ThrowHandler)
void MobAction::vf27() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_THROW_HANDLER);
    if (tl == nullptr) {
        return;
    }
    const BacType11Throw* item = static_cast<const BacType11Throw*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        switch (CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4)) {
        case BAC_TRIGGER_ENTER:
        case BAC_TRIGGER_STAY: {
            if (reinterpret_cast<MobView*>(m_mob10)->m_state15c0 == 0x33) {
                Eva::EmVector offset(item->m_offsetX14, item->m_offsetY18, item->m_offsetZ1c, 1.0f);
                if (item->m_flags08 & 1u) {
                    sub_14010da60(&reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10, 0, item->m_bone0c,
                                  item->m_bone0e, &offset, item->m_flags08);
                } else {
                    reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10.m_binds50[0].m_active00 = 0;
                }
                if (item->m_flags08 & 2u) {
                    sub_14010da60(&reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10, 1, item->m_bone0c,
                                  item->m_bone0e, &offset, item->m_flags08);
                } else {
                    reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10.m_binds50[1].m_active00 = 0;
                }
            }
            std::uint32_t flags = item->m_flags08;
            if (flags & 0x380u) {
                int action = item->m_actionId10;
                if (action >= 0) {
                    action += GetCurrentBacBaseId();
                }
                MobThrowLink* link = &reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10;
                int unk = item->m_unk12;
                link->m_nextActionB0 = action;
                link->m_unkB4 = unk;
                link->m_flagsB8 = flags;
            }
            if (item->m_flags08 & 0x800u) {
                if (reinterpret_cast<MobView*>(m_mob10)->m_unk4e0 != nullptr) {
                    sub_140140210(reinterpret_cast<MobView*>(m_mob10)->m_unk4e0, 1);
                }
                MobThrowLink* link = &reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10;
                if (link != nullptr && link->m_partner20 != nullptr && link->m_partner20->m_unk4e0 != nullptr) {
                    sub_140140210(link->m_partner20->m_unk4e0, 1);
                }
            }
            if (item->m_flags08 & 0x200000u) {
                sub_14010daf0(&reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10, true);
            } else {
                sub_14010daf0(&reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10, false);
            }
            break;
        }
        case BAC_TRIGGER_EXIT:
            if (item->m_flags08 & 1u) {
                reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10.m_binds50[0].m_active00 = 0;
            }
            if (item->m_flags08 & 2u) {
                reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10.m_binds50[1].m_active00 = 0;
            }
            sub_14010daf0(&reinterpret_cast<MobView*>(m_mob10)->m_throwLinkA10, false);
            break;
        }
    }
}

static __forceinline Eva::EmVector RotateVector(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(VecX(v)), m.r[0]), _mm_mul_ps(_mm_set1_ps(VecY(v)), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(VecZ(v)), m.r[2]));
    return r;
}

// 0x1400fbfd0 (vtable slot [28]: BAC Type 0x12 Physics)
void MobAction::vf28() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_PHYSICS);
    if (tl == nullptr) {
        return;
    }
    MobBodyView* body = static_cast<MobBodyView*>(vf42());
    const BacType12Physics* item = static_cast<const BacType12Physics*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        switch (item->m_kind08) {
        case 0:
            if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                body->SuspendPartPhysics198(item->m_partId0a,
                                            static_cast<std::uint16_t>(item->m_hdr.m_duration02));
            }
            break;
        case 1:
            if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_STAY || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                __m128 local = _mm_setr_ps(item->m_forceX0c, item->m_forceY10, item->m_forceZ14, 1.0f);
                Eva::EmVector force;
                force.v = local;
                Eva::EmMatrix world;
                sub_140096150(reinterpret_cast<MobView*>(m_mob10), &world);
                force = RotateVector(*reinterpret_cast<const Eva::EmVector*>(&local), world);
                body->PushPart190(&force, item->m_strength18, item->m_partId0a);
            }
            break;
        case 2:
            if (trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT) {
                if (item->m_flags09 & 2u) {
                    body->RestorePartPhysics188(item->m_partId0a);
                } else {
                    PartPhysicsParam param;
                    param.m_unk00 = item->m_params0c[0];
                    param.m_unk04 = item->m_params0c[1];
                    param.m_unk08 = item->m_params0c[2];
                    param.m_unk0c = item->m_params0c[3];
                    param.m_flag10 = item->m_flags09 & 1;
                    body->SetPartPhysics180(&param, item->m_partId0a);
                    if (item->m_flags09 & 4u) {
                        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                        mob->m_flags60 = mob->m_flags60 | 0x40u;
                        continue;
                    } else {
                        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                        mob->m_flags60 = mob->m_flags60 & ~0x40u;
                        continue;
                    }
                }
            }
            break;
        }
    }
}

static __forceinline int ToAnimFrame(const BacType00Animation* anim, const BacType00Animation* first, int frame) {
    if (anim != nullptr) {
        frame -= anim->m_hdr.m_startTime00 << 16;
        if (anim != first) {
            frame += anim->m_frameStart10 << 16;
        }
    }
    return frame;
}

// 0x1401003d0 (vtable slot [25]: BAC Type 0x0f funcType 0x3d)
void MobAction::vf25() {
    MobBodyAnimSeqHolder* seq = static_cast<MobBodyView*>(vf42())->GetAnimSeqHolder(-1);
    if (seq == nullptr) {
        return;
    }
    m_unk11c = 0;
    m_unk120 = -1;
    m_unk124 = -1;
    sub_14028b960(seq, 0, -1.0f, -1.0f);
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_FUNCTION);
    if (tl == nullptr) {
        return;
    }
    const BacType0FFunction* item = static_cast<const BacType0FFunction*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if (item->m_funcType08 == 0x3d && item->m_hdr.m_duration02 != 0 && sub_14001fa10(&item->m_hdr) != 0) {
            int start = item->m_hdr.m_startTime00 << 16;
            const BacType00Animation* anim = m_curAnimD8;
            if (sub_1400f4ea0(this, -1, start) == anim) {
                std::int16_t duration = item->m_hdr.m_duration02;
                std::int16_t last = item->m_hdr.m_startTime00;
                m_unk11c = 1;
                m_unk120 = start;
                last += duration;
                int end = last << 16;
                m_unk124 = end;
                end = ToAnimFrame(anim, m_firstAnimE0, end);
                sub_14028b960(seq, 1, FixedToFloat(ComputeLocalAnimFrame(start)), FixedToFloat(end));
                return;
            }
        }
    }
}

// 0x1401005a0 (vtable slot [22]: BAC Type 0x0f funcType 0 and 0x22, animation loop)
void MobAction::vf22() {
    MobBodyAnimSeqHolder* seq = static_cast<MobBodyView*>(vf42())->GetAnimSeqHolder(-1);
    if (seq == nullptr) {
        return;
    }
    m_unk10c = 0;
    m_unk110 = 0;
    m_unk114 = -1;
    m_unk118 = -1;
    sub_14028b9c0(seq, 0, -1.0f, -1.0f);
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_FUNCTION);
    if (tl == nullptr) {
        return;
    }
    const BacType0FFunction* item = static_cast<const BacType0FFunction*>(sub_140195cf0(tl, m_curBacFileB0));
    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        if ((item->m_funcType08 == 0 || item->m_funcType08 == 0x22) && item->m_hdr.m_duration02 != 0 &&
            sub_14001fa10(&item->m_hdr) != 0) {
            int start = item->m_hdr.m_startTime00 << 16;
            const BacType00Animation* anim = m_curAnimD8;
            if (sub_1400f4ea0(this, -1, start) == anim) {
                std::int16_t duration = item->m_hdr.m_duration02;
                std::int16_t last = item->m_hdr.m_startTime00;
                m_unk10c = 1;
                m_unk110 = item->m_funcType08 == 0x22;
                m_unk114 = start;
                last += duration;
                int end = last << 16;
                m_unk118 = end;
                if (anim != nullptr) {
                    end -= anim->m_hdr.m_startTime00 << 16;
                    if (anim != m_firstAnimE0) {
                        end += anim->m_frameStart10 << 16;
                    }
                    start -= anim->m_hdr.m_startTime00 << 16;
                    if (anim != m_firstAnimE0) {
                        start += anim->m_frameStart10 << 16;
                    }
                }
                sub_14028b9c0(seq, 1, FixedToFloat(start), FixedToFloat(end));
                return;
            }
        }
    }
}

// 0x1400eea90
int MobAction::GetFrameAfter(int step, int frame, float* rate) const {
    if (frame == -1) {
        return 0;
    }
    unsigned int current = m_fallbackFrameF0;
    unsigned int previous = current - 1;
    while (current < static_cast<unsigned int>(frame)) {
        float speed = const_cast<MobAction*>(this)->ComputeTimeScale(previous, current);
        float scaled = speed;
        const BacType00Animation* anim = sub_1400f4ea0(const_cast<MobAction*>(this), previous, current);
        if (anim != nullptr) {
            scaled *= anim->m_speed18;
        }
        previous = current;
        current += static_cast<unsigned int>(static_cast<float>(static_cast<unsigned int>(step)) * scaled);
        if (rate != nullptr) {
            *rate = speed;
        }
    }
    return current;
}

// One row times a matrix; the parts are added in pairs.
static __forceinline __m128 MultiplyRow(const float* row, const Eva::EmMatrix& m) {
    const __m128 w = _mm_mul_ps(m.r[3], _mm_set1_ps(row[3]));
    const __m128 z = _mm_mul_ps(m.r[2], _mm_set1_ps(row[2]));
    const __m128 zw = _mm_add_ps(z, w);
    const __m128 y = _mm_mul_ps(m.r[1], _mm_set1_ps(row[1]));
    const __m128 x = _mm_mul_ps(m.r[0], _mm_set1_ps(row[0]));
    const __m128 xy = _mm_add_ps(x, y);
    return _mm_add_ps(xy, zw);
}

// Turns the axes of a by b.
static __forceinline void MultiplyAxes(Eva::EmMatrix& out, const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    out.r[0] = MultiplyRow(a.m[0], b);
    out.r[1] = MultiplyRow(a.m[1], b);
    out.r[2] = MultiplyRow(a.m[2], b);
}

static __forceinline __m128 TurnVector(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(m.r[0], _mm_shuffle_ps(v.v, v.v, 0x00)),
                                 _mm_mul_ps(m.r[1], _mm_set1_ps(v.y))),
                      _mm_mul_ps(m.r[2], _mm_set1_ps(v.z)));
}

static __forceinline float LengthSquared(const Eva::EmVector& v) {
    return v.y * v.y + v.x * v.x + v.z * v.z;
}

static __forceinline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static __forceinline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_setr_ps(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w));
    return r;
}

static __forceinline Eva::EmVector Subtract(const Eva::EmVector& a, Eva::EmVector b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_sub_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}

static __forceinline Eva::EmVector Add(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_add_ps(_mm_load_ps(&a.x), b.v);
    return a;
}

static __forceinline Eva::EmVector Scale(const Eva::EmVector& a, float scale) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_load_ps(&a.x), _mm_set1_ps(scale)));
    return r;
}

static __forceinline float Normalize(Eva::EmVector& v) {
    const float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
    return length;
}

static __forceinline Eva::EmVector Turn(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, TurnVector(v, m));
    return r;
}

static __forceinline Eva::EmVector AddTo(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}

static __forceinline bool IsCollectingEffects(AwokenSub4A80* awoken) {
    return awoken != nullptr && awoken->m_active34 == 1 && sub_1401827e0(awoken) != 0;
}

static __forceinline void AddEffects(EffectList* list) {
    sub_140182900(g_battleManager_1415681c0->m_awoken4a80, &list);
}

static __forceinline MobView* FindMob(int slot) {
    if (g_battleManager_1415681c0 == nullptr || static_cast<unsigned int>(slot) >= 14u) {
        return nullptr;
    }
    return g_battleManager_1415681c0->m_mobs3a58[slot];
}

// 0x1400f9110 (vtable slot [13]: BAC Type 0x08 Effect)
void MobAction::vf13() {
    if (m_mob10 != nullptr && sub_1400d0310(reinterpret_cast<MobView*>(m_mob10)) != 0 &&
        sub_1400d0230(reinterpret_cast<MobView*>(m_mob10)) != 0) {
        return;
    }
    if (m_mob10 != nullptr && reinterpret_cast<MobView*>(m_mob10)->IsProjectileBlocked208() != 0) {
        return;
    }
    if (m_mob10 != nullptr && (reinterpret_cast<MobView*>(m_mob10)->m_flags68 & 1u)) {
        return;
    }
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_EFFECT);
    if (tl == nullptr) {
        return;
    }
    const BacType08Effect* items = static_cast<const BacType08Effect*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType08Effect* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        MobView* owner = reinterpret_cast<MobView*>(m_mob10);
        MobBodyView* body = static_cast<MobBodyView*>(vf42());
        if (trig != BAC_TRIGGER_ENTER && trig != BAC_TRIGGER_ENTER_AND_EXIT) {
            continue;
        }
        if (item->m_bank08 == 1 && !(item->m_flags2c & 1u) && sub_1402793e0(reinterpret_cast<MobView*>(m_mob10)) != 0) {
            continue;
        }
        if ((item->m_flags2c & 0x10u) &&
            sub_1400b93a0(g_battleCamMgr_14157f168, reinterpret_cast<MobView*>(m_mob10)) == 0) {
            continue;
        }
        if ((item->m_flags2c & 0x80u) && sub_1400d0230(reinterpret_cast<MobView*>(m_mob10)) == 0) {
            continue;
        }
        if ((item->m_flags2c & 0x40u) &&
            sub_1400b9480(g_battleCamMgr_14157f168, reinterpret_cast<MobView*>(m_mob10)) == 0 &&
            sub_140120b10(sub_1400b9210(g_battleCamMgr_14157f168), reinterpret_cast<MobView*>(m_mob10)) == 0) {
            continue;
        }
        if (m_replayCount100 > 0 && !(item->m_flags2c & 8u)) {
            continue;
        }
        if (item->m_flags2c & 4u) {
            MobView* mob = reinterpret_cast<MobView*>(m_mob10);
            if (mob->m_targetMode2134 <= 1u && mob->m_lockTarget2020 != nullptr) {
                owner = mob->m_lockTarget2020;
                body = owner->m_body4d8;
                if (body == nullptr) {
                    continue;
                }
            }
        }

        Vfx::Manager* vfx = Vfx::Manager::GetInstancePtr();
        MobVfxParam param;
        // GUESS: the last eight bytes of the parameters are a pointer.
        EffectList*& created = reinterpret_cast<EffectList**>(&param.m_value70)[1];
        Eva::EmMatrix bone = Eva::EmMathConst::mIdentity;
        body->GetBoneMatrix240(&bone, item->m_bone0a);
        Eva::EmVector offset;
        _mm_store_ps(&offset.x, _mm_set_ps(1.0f, item->m_posZ1c, item->m_posY18, item->m_posX14));
        param.m_pos10 = AddTo(bone.Row(3), Turn(offset, bone));
        param.m_effectId00 = item->m_effectId10;
        param.m_owner08 = &owner->m_vfxOwner9e0;

        if (item->m_flags2c & 0x20u) {
            BattleCameraManagerView* cam = g_battleCamMgr_14157f168;
            if (cam != nullptr && sub_1400b9450(cam) != 0) {
                MobView* first = sub_1400b91a0(cam, 0);
                if (first != nullptr && reinterpret_cast<MobView*>(m_mob10) == first) {
                    param.m_value58 |= 0x10;
                    param.m_value68 = first->m_slotIndex44 + 1;
                }
                MobView* second = sub_1400b91a0(cam, 1);
                if (second != nullptr && reinterpret_cast<MobView*>(m_mob10) == second) {
                    param.m_value58 |= 0x10;
                    param.m_value68 = second->m_slotIndex44 + 1;
                }
            }
        }

        Eva::EmVector dir;
        dir.v = _mm_setr_ps(0.0f, 0.0f, -1.0f, 1.0f);
        param.m_dir20.v = dir.v;
        Eva::EmMatrix world;
        sub_140096150(owner, &world);
        Eva::EmMatrix rotation;
        sub_1400a85b0(&rotation, item->m_rotX20, item->m_rotY24, item->m_rotZ28);
        Eva::EmMatrix turned;
        MultiplyAxes(turned, world, rotation);
        param.m_dir20.v = TurnVector(dir, turned);
        if (item->m_flags2c & 2u) {
            param.m_dir20.y += owner->m_effectTilt22d8;
            Normalize(param.m_dir20);
        }

        if (item->m_bank08 == 0xa && item->m_effectId10 == 0xa) {
            const int* entry = sub_14027a330(g_avatarData_141568240, 0);
            int chara = entry != nullptr ? *entry : -1;
            static int s_mam = sub_140290000("MAM");
            if (chara == s_mam) {
                param.m_effectId00 = 0xb;
            }
        }

        MobSkillSlotView* skill = static_cast<MobSkillSlotView*>(GetActiveSkillData());
        if (item->m_bank08 == 3) {
            int slot = static_cast<MobBodyView*>(vf42())->GetOwnerSlot2C8();
            if (slot >= 0) {
                int mode = static_cast<MobBodyView*>(vf42())->GetTransformMode2D0();
                MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                if (mob->m_slotIndex44 != slot) {
                    mob = FindMob(slot);
                }
                if (mob != nullptr) {
                    skill = mob->m_skills268[mode].m_skill;
                }
            }
        }

        AwokenSub4A80* awoken = g_battleManager_1415681c0->m_awoken4a80;
        if (IsCollectingEffects(awoken) && !(item->m_flags2c & 1u)) {
            created = new (nullptr, -1, nullptr) EffectList();
        }
        int bank;
        int id;
        if (item->m_bank08 == 3 && skill != nullptr) {
            int kind;
            if ((skill->m_flags0c & 0xf00u) == 0) {
                kind = 0;
            } else {
                kind = ((skill->m_flags0c >> 8) & 0xfu) - 1;
            }
            bank = kind == 5 ? 0xc : kind + 5;
            id = static_cast<std::int16_t>(skill->m_id0a);
        } else {
            bank = item->m_bank08;
            id = item->m_skillId0c;
        }
        vfx->Play(&param, bank, id, item->m_flags2c, -1, -1);
        if (IsCollectingEffects(awoken) && created != nullptr) {
            AddEffects(created);
        }
    }
}

// 0x1400f7d50 (vtable slot [16]: BAC Type 0x0a Camera)
void MobAction::vf16() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_CAMERA);
    if (tl == nullptr) {
        return;
    }
    BattleCameraManagerView* cam = g_battleCamMgr_14157f168;
    BattleManagerView* mgr = g_battleManager_1415681c0;
    const BacType0ACamera* item = static_cast<const BacType0ACamera*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i, ++item) {
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        int watching = sub_1400b9420(cam, reinterpret_cast<MobView*>(m_mob10));
        MobView* mob = reinterpret_cast<MobView*>(m_mob10);
        if (mob->m_state15c0 == 0x33 && mob->m_throwLinkA10.m_partner20 != nullptr &&
            sub_1400d0230(mob->m_throwLinkA10.m_partner20) != 0) {
        } else if (mgr != nullptr && sub_140155dd0(mgr) == 1 &&
                   (item->m_cameraType08 == 4 || item->m_cameraType08 == 5) &&
                   sub_1400c87a0(reinterpret_cast<MobView*>(m_mob10)) == 1 &&
                   sub_1400b9210(cam) == reinterpret_cast<MobView*>(m_mob10)) {
        } else if (!(item->m_flags4a & 1u) && sub_1400d0230(reinterpret_cast<MobView*>(m_mob10)) == 0) {
            if (mgr != nullptr && sub_140155f80(mgr) == 0 && sub_1400b9460(cam) == 0 && watching == 0) {
                continue;
            }
        } else if (!(item->m_flags4a & 1u) && mgr != nullptr && mgr->m_unkd548 != nullptr &&
                   mgr->m_unkd548->m_unk178 != 0) {
            MobView* self = reinterpret_cast<MobView*>(m_mob10);
            if (sub_1400b9210(cam) != self && sub_1400d0230(self) != 0 &&
                reinterpret_cast<MobView*>(m_mob10)->m_state15c0 != 0x33) {
                continue;
            }
        }

        if (mgr != nullptr && (item->m_flags4a & 1u) && sub_1400b9460(cam) == 0) {
            reinterpret_cast<MobView*>(m_mob10)->m_flags74 &= ~0x4u;
            reinterpret_cast<MobView*>(m_mob10)->m_flags74 &= ~0x10u;
            reinterpret_cast<MobView*>(m_mob10)->m_flags74 &= ~0x20u;
            reinterpret_cast<MobView*>(m_mob10)->m_flags74 &= ~0x80u;
            reinterpret_cast<MobView*>(m_mob10)->m_flags74 &= ~0x40u;
            reinterpret_cast<MobView*>(m_mob10)->m_flags74 &= ~0x2000u;
            MobView* self = reinterpret_cast<MobView*>(m_mob10);
            if (self != sub_1400b9210(g_battleCamMgr_14157f168) && sub_1400d0210(self) != 0) {
                sub_140157cc0(mgr, 1);
                Common::Scene::GetInstancePtr()->EnableNotDrawFog(0);
            }
        }

        MobView* target = nullptr;
        if (item->m_flags4a & 4u) {
            MobView* self = reinterpret_cast<MobView*>(m_mob10);
            if (self->m_throwLinkA10.m_partner20 != nullptr) {
                target = self->m_throwLinkA10.m_partner20;
            } else if (self->m_targetMode2134 <= 1u && self->m_lockTarget2020 != nullptr) {
                target = self->m_lockTarget2020;
            }
        }
        switch (trig) {
        case BAC_TRIGGER_ENTER: {
            const BacType1ACameraExtra* extra = nullptr;
            if (item->m_flags4a & 0x1000u) {
                const BacTypeList* extras = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, 0x1a);
                if (extras != nullptr) {
                    const BacType1ACameraExtra* others =
                        static_cast<const BacType1ACameraExtra*>(sub_140195cf0(extras, m_curBacFileB0));
                    for (int j = 0; j < extras->m_count02; ++j) {
                        const BacType1ACameraExtra* other = &others[j];
                        if (item->m_hdr.m_startTime00 == other->m_hdr.m_startTime00) {
                            extra = other;
                            break;
                        }
                    }
                }
            }
            sub_1400b9d90(cam, item, reinterpret_cast<MobView*>(m_mob10), target,
                          curFrame - static_cast<std::uint16_t>(item->m_hdr.m_startTime00),
                          extra, nullptr, nullptr, nullptr);
            break;
        }
        case BAC_TRIGGER_EXIT:
        case BAC_TRIGGER_ENTER_AND_EXIT:
            sub_1400b9cf0(cam, item, reinterpret_cast<MobView*>(m_mob10));
            break;
        }
    }
}

// 0x1400fae20 (vtable slot [32]: BAC Type 0x16)
void MobAction::vf32() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, 0x16);
    if (tl == nullptr) {
        return;
    }
    const BacType16MoveTo* items = static_cast<const BacType16MoveTo*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType16MoveTo* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        Eva::EmVector pos = Eva::EmMathConst::vW;
        Eva::EmVector dir = Eva::EmMathConst::vW;
        Eva::EmVector way = Eva::EmMathConst::vW;
        int found = 0;
        switch (item->m_target08) {
        case 0:
            if (sub_140086cb0(g_battleManager_1415681c0) == 0 || g_questResources_14157f160 == nullptr) {
                continue;
            }
            if (g_questResources_14157f160->m_map28 == nullptr ||
                sub_140279a10(item->m_name10, g_questResources_14157f160->m_map28, &pos, &dir) == nullptr) {
                continue;
            }
            way = Subtract(pos, reinterpret_cast<MobView*>(m_mob10)->GetPos());
            break;
        case 1:
            if (sub_140120410(reinterpret_cast<MobView*>(m_mob10), &pos) == 0) {
                continue;
            }
            way = Subtract(pos, reinterpret_cast<MobView*>(m_mob10)->GetPos());
            dir = way;
            break;
        case 2: {
            MapWorld* map = static_cast<MapWorld*>(GetGlobalActionAux(0));
            if (map == nullptr) {
                continue;
            }
            float nearest = FLT_MAX;
            for (int j = 0, count = static_cast<int>(map->m_objects.size()); j < count; ++j) {
                const MapObject* object = map->GetObject(j);
                if (object == nullptr) {
                    continue;
                }
                const Eva::EmVector center = object->m_matrix.Row(3);
                const Eva::EmVector toMob = Subtract(reinterpret_cast<MobView*>(m_mob10)->m_pos1a70, center);
                const float distance = LengthSquared(toMob);
                if (distance > nearest) {
                    continue;
                }
                const char* name = object->m_name.c_str();
                if (name == nullptr) {
                    continue;
                }
                std::string pattern(item->m_name10);
                pattern += ".*";
                std::regex expression(item->m_name10, std::regex::icase);
                std::smatch match;
                std::string text(name);
                if (!std::regex_match(text, match, expression)) {
                    continue;
                }
                if (sub_140279a10(item->m_name10, map, &pos, &dir) != nullptr) {
                    nearest = distance;
                    found = 1;
                    way = Subtract(pos, reinterpret_cast<MobView*>(m_mob10)->GetPos());
                }
            }
            if (found == 0) {
                continue;
            }
            break;
        }
        default:
            continue;
        }

        dir.y = 0.0f;
        const float flat = sqrtf(dir.y * dir.y + dir.x * dir.x + dir.z * dir.z);
        if (flat != 0.0f) {
            dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(1.0f / flat));
        }
        switch (item->m_mode0a) {
        case 0: {
            const float length = Normalize(way);
            const float step = item->m_step0c;
            if (length >= (step > 1.0f ? step : 1.0f)) {
                const Eva::EmVector move = Scale(way, step);
                MobView* mob = reinterpret_cast<MobView*>(m_mob10);
                mob->m_pos1a70 = Add(mob->GetPos(), move);
                mob->m_pos1a70.w = 1.0f;
            }
            sub_1400d8e90(reinterpret_cast<MobView*>(m_mob10), &dir, 0);
            break;
        }
        case 1: {
            const float total = static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_duration02));
            const float passed = FixedToFloat(curFrame) -
                                 static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_startTime00));
            float rest = total - passed;
            if (rest < 1.0f) {
                rest = 1.0f;
            }
            Eva::EmVector step;
            _mm_store_ps(&step.x, way.v);
            const float length = Normalize(step);
            const float rate = 1.0f / rest;
            const Eva::EmVector move = Scale(step, length * rate);
            pos = Add(reinterpret_cast<MobView*>(m_mob10)->GetPos(), move);
            sub_1400d9290(reinterpret_cast<MobView*>(m_mob10), &pos, 0);

            MobView* mob = reinterpret_cast<MobView*>(m_mob10);
            const Eva::EmVector& look = mob->m_dir1cd0;
            float cosine = Dot(look, dir);
            if (cosine < -1.0f) {
                cosine = -1.0f;
            } else if (cosine > 1.0f) {
                cosine = 1.0f;
            }
            float angle = acosf(cosine);
            const Eva::EmVector cross = Cross(look, dir);
            if (cross.y < 0.0f) {
                angle = -angle;
            }
            sub_1400d8ef0(mob, rate * angle + mob->m_yaw1cb0, 1);
            break;
        }
        }
    }
}

// 0x1400f8c10 (vtable slot [34]: BAC Type 0x18 DualSkillHandler)
void MobAction::vf34() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, 0x18);
    if (tl == nullptr) {
        return;
    }
    const BacType18DualSkill* items = static_cast<const BacType18DualSkill*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType18DualSkill* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        switch (trig) {
        case BAC_TRIGGER_ENTER:
        case BAC_TRIGGER_STAY: {
            const std::uint32_t flags = item->m_flags08;
            if (flags & 0x30000u) {
                sub_140109a60(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, item->m_unk34, item->m_unk36);
            }
            if (sub_140120520(reinterpret_cast<MobView*>(m_mob10)) != 0) {
                for (int side = 0; side < 2; ++side) {
                    std::uint32_t mask = 0;
                    int index = 0;
                    switch (side) {
                    case 0:
                        mask = 1;
                        break;
                    case 1:
                        index = 1;
                        mask = 2;
                        break;
                    }
                    if (flags & mask) {
                        const int flag4 = (flags >> 2) & 1;
                        const int flag8 = (flags >> 3) & 1;
                        Eva::EmVector offset = Eva::EmMathConst::vZero;
                        std::uint16_t bone = 0;
                        std::int16_t kind = 0;
                        std::uint16_t unk = 0;
                        if (index == 0) {
                            bone = item->m_sides0c[0].m_bone00;
                            kind = item->m_sides0c[0].m_kind02;
                            unk = item->m_sides0c[0].m_unk04;
                            offset.v = _mm_setr_ps(item->m_sides0c[0].m_offsetX08, item->m_sides0c[0].m_offsetY0c,
                                                   item->m_sides0c[0].m_offsetZ10, 1.0f);
                        } else if (index == 1) {
                            bone = item->m_sides0c[1].m_bone00;
                            kind = item->m_sides0c[1].m_kind02;
                            unk = item->m_sides0c[1].m_unk04;
                            offset.v = _mm_setr_ps(item->m_sides0c[1].m_offsetX08, item->m_sides0c[1].m_offsetY0c,
                                                   item->m_sides0c[1].m_offsetZ10, 1.0f);
                        }
                        if (kind != 0) {
                            int mode = 0;
                            switch (kind) {
                            case 1:
                                mode = 0;
                                break;
                            case 2:
                                mode = 1;
                                break;
                            case 3:
                                mode = 2;
                                break;
                            }
                            sub_140109a90(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, index, bone, mode, unk, &offset,
                                          flags, flag4, flag8);
                            continue;
                        }
                    }
                    sub_140106ef0(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, index);
                }
            }
            sub_140109d60(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, (item->m_flags08 >> 9) & 1u);
            if (item->m_flags08 & 0x400u) {
                sub_140109d70(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, 1);
            } else {
                sub_140109d70(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, 0);
            }
            break;
        }
        case BAC_TRIGGER_EXIT:
            for (int side = 0; side < 2; ++side) {
                sub_140106ef0(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, side);
            }
            sub_140109d60(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, 0);
            sub_140109d70(reinterpret_cast<MobView*>(m_mob10)->m_throwCtrlB10, 0);
            break;
        }
    }
}

// 0x1400f9a60 (vtable slot [36]: BAC Type 0x1b)
void MobAction::vf36() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, 0x1b);
    if (tl == nullptr) {
        return;
    }
    const BacType1BStopEffect* items = static_cast<const BacType1BStopEffect*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType1BStopEffect* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE || item->m_hdr.m_duration02 == 0) {
            continue;
        }
        if (trig != BAC_TRIGGER_ENTER && trig != BAC_TRIGGER_ENTER_AND_EXIT) {
            continue;
        }
        std::uint16_t frames = 0;
        const std::uint32_t flags = item->m_flags10;
        std::uint32_t options = 0;
        MobVfxParam param;
        param.m_effectId00 = item->m_effectId0c;
        param.m_owner08 = &reinterpret_cast<MobView*>(m_mob10)->m_vfxOwner9e0;
        if (flags & 1u) {
            options = (flags & 4u) ? 1u : 0u;
            if (flags & 8u) {
                options |= 2u;
            }
            if (flags & 0x10u) {
                options |= 4u;
            }
            frames = item->m_frames0e;
        }
        sub_140963c00(Vfx::Manager::GetInstancePtr(), &param, item->m_bank0a, item->m_id08, options, frames);
        ShotManagerView* shots = g_shotManager_14157f960;
        int count = sub_14025d620(shots, item->m_bank0a, item->m_id08, reinterpret_cast<MobView*>(m_mob10));
        for (int j = 0; j < count; ++j) {
            sub_14025d5c0(shots, item->m_bank0a, item->m_id08, reinterpret_cast<MobView*>(m_mob10), j)
                ->vf03(options, frames, item->m_effectId0c);
        }
    }
}

static __forceinline BacType1DMaterial::Value Lerp(BacType1DMaterial::Value from, BacType1DMaterial::Value to,
                                                   float time) {
    BacType1DMaterial::Value result;
    const __m128 start = _mm_loadu_ps(from.m_values);
    _mm_storeu_ps(result.m_values,
                  _mm_add_ps(_mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(to.m_values), start), _mm_set1_ps(time)), start));
    return result;
}

// 0x1400fa420 (vtable slot [38]: BAC Type 0x1d)
void MobAction::vf38() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, 0x1d);
    if (tl == nullptr) {
        return;
    }
    const BacType1DMaterial* items = static_cast<const BacType1DMaterial*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType1DMaterial* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE || item->m_unk08 == -1 || item->m_unk0a == -1 || item->m_unk0c == -1) {
            continue;
        }
        MobBodyView* body = static_cast<MobBodyView*>(vf42());
        if (body == nullptr) {
            return;
        }
        BacType1DMaterial::Value first;
        BacType1DMaterial::Value from;
        BacType1DMaterial::Value to;
        BacType1DMaterial::Value current;
        BacType1DMaterial::Value end;
        BacType1DMaterial::Value last;
        switch (trig) {
        case BAC_TRIGGER_ENTER:
            body->SaveMaterialValue478(item->m_unk08, item->m_unk0a, item->m_unk0c, 4);
            first = item->m_from10;
            body->SetMaterialValue470(item->m_unk08, item->m_unk0a, item->m_unk0c, &first, 4);
            break;
        case BAC_TRIGGER_STAY: {
            const float time =
                static_cast<float>((static_cast<unsigned int>(curFrame) >> 16) -
                                   static_cast<std::uint16_t>(item->m_hdr.m_startTime00)) /
                static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_duration02));
            for (int j = 0; j < 4; ++j) {
                from.m_values[j] = item->m_from10.m_values[j];
                to.m_values[j] = item->m_to20.m_values[j];
            }
            current = Lerp(from, to, time);
            body->SetMaterialValue470(item->m_unk08, item->m_unk0a, item->m_unk0c, &current, 4);
            break;
        }
        case BAC_TRIGGER_EXIT:
            end = item->m_to20;
            body->SetMaterialValue470(item->m_unk08, item->m_unk0a, item->m_unk0c, &end, 4);
            break;
        case BAC_TRIGGER_ENTER_AND_EXIT:
            body->SaveMaterialValue478(item->m_unk08, item->m_unk0a, item->m_unk0c, 4);
            last = item->m_to20;
            body->SetMaterialValue470(item->m_unk08, item->m_unk0a, item->m_unk0c, &last, 4);
            break;
        }
    }
}

// 0x1400f8f40 (vtable slot [40]: BAC Type 0x1f)
void MobAction::vf40() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, 0x1f);
    if (tl == nullptr) {
        return;
    }
    const BacType1F* items = static_cast<const BacType1F*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType1F* item = &items[i];
        int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        switch (trig) {
        case BAC_TRIGGER_ENTER:
            reinterpret_cast<MobView*>(m_mob10)->m_items1a58.push_back(MobActiveItem(0, item));
            break;
        case BAC_TRIGGER_EXIT: {
            std::vector<MobActiveItem>& active = reinterpret_cast<MobView*>(m_mob10)->m_items1a58;
            for (std::vector<MobActiveItem>::iterator it = active.begin(); active.end() != it; ++it) {
                if (it->m_item08 == item) {
                    active.erase(it);
                    break;
                }
            }
            break;
        }
        case BAC_TRIGGER_ENTER_AND_EXIT:
            reinterpret_cast<MobView*>(m_mob10)->m_items1a58.push_back(MobActiveItem(1, item));
            break;
        }
    }
}

static __forceinline Eva::EmVector Negate(const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_setr_ps(-v.x, -v.y, -v.z, -v.w);
    return r;
}

static __forceinline MobView* ViewOf(const MobAction* self) { return reinterpret_cast<MobView*>(self->m_mob10); }

static __forceinline void SetLockTarget(MobView* mob, MobView* target) {
    mob->m_targetMode2134 = static_cast<std::uint32_t>(-1);
    mob->m_lockTarget2020 = target;
    if (target == mob) {
        mob->m_targetPart2028 = -1;
        mob->m_targetLocked2140 = 0;
    } else {
        mob->m_targetPart2028 = 0;
    }
}

static __forceinline bool IsStarting(int trig) {
    return trig == BAC_TRIGGER_ENTER || trig == BAC_TRIGGER_ENTER_AND_EXIT;
}

// How many frames (16.16) of an item have passed since the last update.
static __forceinline int GetPassedFrames(const MobAction* self, int trig, int curFrame, const BacItemHeader& item) {
    int start = static_cast<int>(item.m_startTime00) << 16;
    const int end = start + (static_cast<int>(item.m_duration02) << 16);
    const int prevFrame = self->m_prevFrameCC;
    if (static_cast<unsigned int>(start) < static_cast<unsigned int>(self->m_fallbackFrameF0)) {
        start = self->m_fallbackFrameF0;
    }
    int passed = 0;
    switch (trig) {
    case BAC_TRIGGER_ENTER:
        passed = curFrame - start;
        break;
    case BAC_TRIGGER_STAY:
        passed = curFrame - prevFrame;
        break;
    case BAC_TRIGGER_EXIT:
        passed = end - prevFrame;
        break;
    case BAC_TRIGGER_ENTER_AND_EXIT:
        passed = end - start;
        break;
    }
    return passed;
}

// Whole frames until the item ends.
static __forceinline float GetRestFrames(const BacItemHeader& item, int curFrame) {
    return static_cast<float>(static_cast<std::uint16_t>(item.m_duration02) - static_cast<std::int16_t>(curFrame >> 16) +
                              static_cast<std::uint16_t>(item.m_startTime00));
}

static __forceinline float GetSeconds(const BacItemHeader& item) {
    return static_cast<float>(static_cast<std::uint16_t>(item.m_duration02)) * (1.0f / 60.0f);
}

static __forceinline MobView* GetMobAt(BattleManagerView* manager, int slot) {
    MobView* mob = nullptr;
    if (static_cast<unsigned int>(slot) < 14u) {
        mob = manager->m_mobs3a58[slot];
    }
    return mob;
}

// The post effects of the battle.
static __forceinline void* GetBattlePostEffect() {
    if (g_battleManager_1415681c0 == nullptr || g_battleManager_1415681c0->m_unk4a68 == nullptr) {
        return nullptr;
    }
    return g_battleManager_1415681c0->m_unk4a68 + 0xb50;
}

// The nearest fighter of the other side within the distance, which becomes the
// square of the distance to it.
static __forceinline MobView* FindNearestEnemy(const MobAction* self, BattleManagerView* manager, float& range) {
    MobView* nearest = nullptr;
    for (int i = 0; i < 14; ++i) {
        MobView* mob = GetMobAt(manager, i);
        if (mob == nullptr || mob == ViewOf(self) || mob->IsProjectileBlocked208() != 0 || mob->IsDown1F0() != 0 ||
            (mob->m_flags58 & 0x100000u) || sub_140156480(manager, mob->m_slotIndex44, ViewOf(self)->m_slotIndex44) != 0) {
            continue;
        }
        const float distance = AbsoluteOf(LengthSquared(Subtract(mob->m_pos1a70, ViewOf(self)->m_pos1a70)));
        if (distance < range) {
            range = distance;
            nearest = mob;
        }
    }
    return nearest;
}

// The factors of the attacker and of the fighter that is hit, for blows and for
// ki blasts. One of the boss kind has factors of its own.
static __forceinline void GetBlowFactors(const MobAction* self, int skillType, MobView* attacker, MobView* boss, int isBoss,
                                         float& attack, float& defence) {
    if (skillType == -1) {
        if (attacker != nullptr) {
            attack = attacker->GetStats()->Func17E80(attacker->m_slotIndex44);
        }
        if (isBoss != 0 && boss != nullptr) {
            defence = sub_1400baa00(boss);
        } else {
            defence = ViewOf(self)->GetBlowDefence();
        }
    } else {
        if (attacker != nullptr) {
            attack = attacker->GetStats()->Func181B0(attacker->m_slotIndex44);
        }
        if (isBoss != 0 && boss != nullptr) {
            defence = sub_1400baa60(boss);
        } else {
            defence = ViewOf(self)->GetSkillBlowDefence();
        }
    }
}

static __forceinline void GetBlastFactors(const MobAction* self, int skillType, MobView* attacker, MobView* boss, int isBoss,
                                          float& attack, float& defence) {
    if (skillType == -1) {
        if (attacker != nullptr) {
            attack = attacker->GetStats()->Func18010(attacker->m_slotIndex44);
        }
        if (isBoss != 0 && boss != nullptr) {
            defence = sub_1400baa30(boss);
        } else {
            defence = ViewOf(self)->GetBlastDefence();
        }
    } else {
        if (attacker != nullptr) {
            attack = attacker->GetStats()->Func18350(attacker->m_slotIndex44);
        }
        if (isBoss != 0 && boss != nullptr) {
            defence = sub_1400baa90(boss);
        } else {
            defence = ViewOf(self)->GetSkillBlastDefence();
        }
    }
}

static __forceinline void SetFlag(std::uint32_t& flags, std::uint32_t flag, bool on) {
    if (on) {
        flags |= flag;
    } else {
        flags &= ~flag;
    }
}

// 0x1400fc860 (vtable slot [21]: BAC Type 0x0f Functions)
void MobAction::vf21() {
    const BacTypeList* tl = sub_1400bdfe0(m_curBacFileB0, m_curBacEntryC0, BAC_TYPE_FUNCTION);
    if (tl == nullptr) {
        return;
    }
    BattleManagerView* manager = g_battleManager_1415681c0;
    const BacType0FFunction* items = static_cast<const BacType0FFunction*>(sub_140195cf0(tl, m_curBacFileB0));
    int curFrame = GetEffectiveFrameInline(this);

    for (int i = 0; i < tl->m_count02; ++i) {
        const BacType0FFunction* item = &items[i];
        const int trig = CheckBacEntryCondition(m_prevFrameCC, curFrame, &item->m_hdr, m_endFrameF4);
        if (trig == BAC_TRIGGER_INACTIVE) {
            continue;
        }
        const std::uint16_t type = item->m_funcType08;

        if (type == 0x02) {
            // Damage to the fighter itself, or health for it when negative.
            if (!IsStarting(trig)) {
                continue;
            }
            float damage = item->m_param0c;
            const int heals = damage < 0.0f ? 1 : 0;
            const int arg = static_cast<int>(item->m_param10);
            const int kind = static_cast<int>(item->m_param14);
            if (heals != 0) {
                damage = -damage;
            }
            if (sub_140120520(ViewOf(this)) != 0) {
                void* control = ViewOf(this)->m_throwCtrlB10;
                if (control != nullptr) {
                    MobView* leader = sub_140107470(control);
                    if (leader != nullptr) {
                        const int slot = sub_1400c8670(leader);
                        sub_1400d8d60(ViewOf(this), leader, slot);
                    }
                }
                damage *= sub_140107450(ViewOf(this)->m_throwCtrlB10);
                damage *= sub_140107440(ViewOf(this)->m_throwCtrlB10);
                if (damage == 0.0f) {
                    continue;
                }
                if (heals == 0) {
                    if (IsGbbMode() != 0) {
                        void* record = g_missionRecord_1415681b8;
                        if (record != nullptr) {
                            int by = -1;
                            MobView* target = sub_140107520(ViewOf(this)->m_throwCtrlB10);
                            if (target != nullptr) {
                                by = target->m_value2300;
                            }
                            sub_1400ef3f0(record, ViewOf(this)->m_value2300, by, ViewOf(this)->m_value1f10,
                                          ViewOf(this)->m_value1f14);
                        }
                    }
                    sub_1400c6ae0(ViewOf(this), damage, 0.0f, 1, 0, arg, 1);
                } else {
                    sub_1400c6ae0(ViewOf(this), damage, 0.0f, 1, 1, arg, 1);
                }
                continue;
            }

            int isBoss = 0;
            MobView* boss = nullptr;
            if (ViewOf(this)->m_kind40 == 3) {
                boss = ViewOf(this);
                if (sub_1400bae60(boss) == 0) {
                    isBoss = 1;
                }
            }
            float attack = 1.0f;
            float defence = 1.0f;
            MobView* attacker = ViewOf(this)->m_throwLinkA10.m_owner10;
            const std::uint16_t role = ViewOf(this)->m_throwLinkA10.m_role40;
            if (role != 1 && role != 2) {
                const int skillType = sub_1400c87a0(ViewOf(this));
                if (kind == 2) {
                    GetBlastFactors(this, skillType, attacker, boss, isBoss, attack, defence);
                } else {
                    GetBlowFactors(this, skillType, attacker, boss, isBoss, attack, defence);
                }
            }
            if (ViewOf(this)->m_throwLinkA10.m_role40 == 1) {
                const int skillType = sub_1400c87a0(ViewOf(this));
                if (kind == 1) {
                    GetBlowFactors(this, skillType, attacker, boss, isBoss, attack, defence);
                } else {
                    GetBlastFactors(this, skillType, attacker, boss, isBoss, attack, defence);
                }
            }

            void* events = manager->m_events4ab8;
            if (events != nullptr) {
                MobView* partner = ViewOf(this)->m_throwLinkA10.m_partner20;
                MobView* owner = ViewOf(this)->m_throwLinkA10.m_owner10;
                const std::uint16_t ownerRole = ViewOf(this)->m_throwLinkA10.m_role40;
                const MobSkillSlotView* skill =
                    partner != nullptr ? sub_1402628c0(partner->m_value1f10, partner->m_value1f14) : nullptr;
                int skillId = -1;
                if (skill != nullptr) {
                    skillId = static_cast<std::int16_t>(skill->m_id0a);
                }
                const int result = sub_140064490(events, 0, partner, owner, ownerRole, skill, 0);
                if (partner != nullptr) {
                    sub_140069a50(events, partner, owner, result, skillId);
                }
                defence *= sub_1400646f0(events, ViewOf(this), attacker);
                const float shown = defence * damage > 0.0f ? defence * damage : 0.0f;
                if (partner != nullptr) {
                    sub_1400657a0(events, partner, owner, shown, partner->m_combo1e18 != nullptr ? partner->m_combo1e18->m_count4c : 0);
                }
            }
            attack = attack * damage * defence;
            if (attack == 0.0f) {
                continue;
            }
            if (isBoss != 0 && boss != nullptr) {
                boss->TakeStaminaDamage278(attack, attacker, -1, 0, -1);
                if (boss->IsGuardBroken100(-1) != 0 && sub_1400bae60(boss) == 0) {
                    sub_1400bafe0(boss);
                }
                continue;
            }
            if (heals == 0) {
                if (IsGbbMode() != 0) {
                    void* record = g_missionRecord_1415681b8;
                    if (record != nullptr) {
                        MobView* self = ViewOf(this);
                        int by = -1;
                        MobView* from = attacker;
                        if (from != nullptr) {
                            if (from == self && self->GetLockTarget() != nullptr) {
                                from = self->GetLockTarget();
                            }
                            if (from != nullptr) {
                                by = from->m_value2300;
                            }
                        }
                        sub_1400ef3f0(record, self->m_value2300, by, self->m_value1f10, self->m_value1f14);
                    }
                }
                sub_1400c6ae0(ViewOf(this), attack, 0.0f, 1, 0, arg, 1);
            } else {
                sub_1400c6ae0(ViewOf(this), attack, 0.0f, 1, 1, arg, 1);
            }
        } else if (type == 0x04) {
            // Ki for each frame: positive is spent, negative is given.
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT: {
                const int passed = GetPassedFrames(this, trig, curFrame, item->m_hdr);
                if (item->m_param0c > 0.0f) {
                    sub_1400df0c0(ViewOf(this), FixedToFloat(passed) * item->m_param0c, 1);
                } else if (item->m_param0c < 0.0f) {
                    sub_1400c0c90(ViewOf(this), -(FixedToFloat(passed) * item->m_param0c), 1);
                }
                break;
            }
            }
        } else if (type == 0x06) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                if (Common::IsDoubleRateEnabled() != 0 && static_cast<std::uint16_t>(item->m_hdr.m_duration02) <= 1) {
                    continue;
                }
                ViewOf(this)->m_flags74 |= 1u;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags74 &= ~1u;
                break;
            }
        } else if (type == 0x07) {
            if (IsStarting(trig)) {
                const Eva::EmVector dir = Negate(ViewOf(this)->m_dir1cd0);
                sub_1400d8e90(ViewOf(this), &dir, 0);
            }
        } else if (type == 0x08) {
            if (trig == BAC_TRIGGER_ENTER && ViewOf(this)->m_command4e8 != nullptr) {
                sub_1401f6390(ViewOf(this)->m_command4e8, GetSeconds(item->m_hdr), 0);
            }
        } else if (type == 0x09) {
            if (trig == BAC_TRIGGER_ENTER && ViewOf(this)->m_command4e8 != nullptr) {
                sub_1401f63a0(ViewOf(this)->m_command4e8, GetSeconds(item->m_hdr), 0);
            }
        } else if (type == 0x0a) {
            if (trig == BAC_TRIGGER_ENTER && ViewOf(this)->m_command4e8 != nullptr) {
                sub_1401f6380(ViewOf(this)->m_command4e8, GetSeconds(item->m_hdr), 0);
            }
        } else if (type == 0x0b) {
            if (IsStarting(trig)) {
                ViewOf(this)->m_throwLinkA10.m_valueD8 = 0;
                ViewOf(this)->m_throwLinkA10.m_valueD4 = item->m_param0c;
            }
        } else if (type == 0x0c) {
            // Stops the others while the item runs.
            switch (trig) {
            case BAC_TRIGGER_ENTER: {
                float frames = GetRestFrames(item->m_hdr, curFrame);
                const float rate = static_cast<MobBodyView*>(vf42())->GetTimeScale2A0();
                if (rate > 0.0f) {
                    frames /= rate;
                }
                sub_140156db0(manager, ViewOf(this), frames);
                break;
            }
            case BAC_TRIGGER_STAY:
                if (m_replayCount100 > 0) {
                    sub_140156db0(manager, ViewOf(this), GetRestFrames(item->m_hdr, curFrame));
                }
                break;
            case BAC_TRIGGER_EXIT:
                sub_140156d30(manager, ViewOf(this));
                break;
            }
        } else if (type == 0x0d) {
            // The transformation of the running skill, by how long the button was held.
            if (IsStarting(trig)) {
                int stage = 0;
                const MobCommandView* command = static_cast<const MobCommandView*>(ViewOf(this)->m_command4e8);
                if (command != nullptr && command->m_unkD50 != nullptr) {
                    stage = command->m_stageF24;
                }
                const MobStatsB0::SkillData* skill = static_cast<const MobStatsB0::SkillData*>(GetActiveSkillData());
                if (skill != nullptr) {
                    if (skill->m_flags58 & 4u) {
                        sub_1400ca320(ViewOf(this), skill->GetPartSets()[stage], 1, skill->m_firstKind3a + stage, 0, stage, 0,
                                      0.0f);
                    } else {
                        const short partSet = skill->m_partSet40;
                        sub_1400ca320(ViewOf(this), partSet > -1 ? partSet + stage : partSet, 1, skill->m_firstKind3a + stage, 0, 0, 0, item->m_param0c);
                    }
                }
            }
        } else if (type == 0x0e) {
            if (IsStarting(trig)) {
                sub_1400c9a20(ViewOf(this), 1, 0);
            }
        } else if (type == 0x0f) {
            // Damage that the fighters of the other side take when the others move again.
            if (IsStarting(trig)) {
                const float damage = item->m_param0c;
                if (damage > 0.0f) {
                    for (int j = 0; j < 14; ++j) {
                        if (sub_140156480(manager, ViewOf(this)->m_slotIndex44, j) != 0) {
                            sub_140156e50(manager, GetMobAt(manager, j), damage);
                        }
                    }
                }
            }
        } else if (type == 0x10) {
            if (IsStarting(trig)) {
                sub_14025d7a0(g_shotManager_14157f960, ViewOf(this), item->m_param0c, 0.0f);
            }
        } else if (type == 0x11) {
            if (IsStarting(trig)) {
                MobThrowLink* link = &ViewOf(this)->m_throwLinkA10;
                MobView* first = nullptr;
                MobView* second = nullptr;
                if (link != nullptr) {
                    first = link->m_owner10;
                    second = link->m_partner20;
                } else if (ViewOf(this)->GetLockTarget() != nullptr) {
                    first = ViewOf(this);
                    second = ViewOf(this)->GetLockTarget();
                }
                if (first != nullptr && second != nullptr) {
                    sub_140153970(manager, first->m_slotIndex44, second->m_slotIndex44);
                }
            }
        } else if (type == 0x12) {
            if (IsStarting(trig)) {
                SetLockTarget(ViewOf(this), nullptr);
                sub_1400d6f60(ViewOf(this));
            }
        } else if (type == 0x13 || type == 0x14) {
            if (IsStarting(trig)) {
                sub_1400c44b0(ViewOf(this), static_cast<int>(item->m_param0c), type == 0x13);
            }
        } else if (type == 0x57) {
            if (IsStarting(trig)) {
                int partSet = static_cast<int>(item->m_param10);
                if (ViewOf(this)->GetStats()->m_value10 == 0x32) {
                    partSet = static_cast<int>(item->m_param0c);
                }
                sub_1400c44b0(ViewOf(this), partSet, 0);
            }
        } else if (type == 0x15) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                ViewOf(this)->Disappear1F8();
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->Appear200(0);
                break;
            }
        } else if (type == 0x16) {
            // Stamina for each frame: positive is taken, negative is given.
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                if (sub_1400d0210(ViewOf(this)) != 0 && sub_1400cffe0(ViewOf(this)) == 0) {
                    const float passed = FixedToFloat(GetPassedFrames(this, trig, curFrame, item->m_hdr));
                    float amount = passed > 0.0f ? passed : 0.0f;
                    if (item->m_param0c > 0.0f) {
                        amount *= item->m_param0c;
                        ViewOf(this)->TakeStaminaDamage278(amount, ViewOf(this), -1, -1, -1);
                    } else if (item->m_param0c < 0.0f) {
                        amount *= item->m_param0c;
                        float gain = -amount;
                        if (ViewOf(this)->GetFormKind() == 4 || ViewOf(this)->GetFormKind() == 5 ||
                            ViewOf(this)->GetFormKind() == 6) {
                            gain = 0.0f;
                        }
                        MobView* mob = ViewOf(this);
                        if (mob->GetStats()->m_factor0c4 <= 0.0f) {
                            gain = 0.0f;
                        }
                        MobStatsB0 changed = *mob->GetStats();
                        if (gain + mob->GetStats()->m_hp0bc < mob->GetStats()->m_factor0c0) {
                            changed.m_hp0bc = gain + mob->GetStats()->m_hp0bc;
                        } else {
                            changed.m_hp0bc = mob->GetStats()->m_factor0c0;
                        }
                        *mob->GetStats() = changed;
                    }
                }
                break;
            }
        } else if (type == 0x17) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                ViewOf(this)->m_flags54 |= 0x10000000u;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags54 &= ~0x10000000u;
                break;
            }
        } else if (type == 0x18) {
            if (IsStarting(trig)) {
                sub_1400c0e00(ViewOf(this), item->m_param0c);
            }
        } else if (type == 0x19) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                sub_1400c2ee0(ViewOf(this), 1, 0, item->m_param0c);
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                sub_1400c2ee0(ViewOf(this), 0, 0, 0.0f);
                break;
            }
        } else if (type == 0x1a) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                sub_1400c2f10(ViewOf(this), 1, item->m_param0c);
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                sub_1400c2f10(ViewOf(this), 0, 0.0f);
                break;
            }
        } else if (type == 0x29) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                ViewOf(this)->m_flags58 |= 0x100000u;
                ViewOf(this)->m_flags60 |= 0x1000u;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags58 &= ~0x100000u;
                ViewOf(this)->m_flags60 &= ~0x1000u;
                break;
            }
        } else if (type == 0x1b) {
            if (IsStarting(trig)) {
                void* events = sub_140064940();
                if (events != nullptr) {
                    int id = ViewOf(this)->m_slotIndex44;
                    if (sub_140086cb0(g_battleManager_1415681c0) != 0) {
                        id = ViewOf(this)->m_value2300;
                    }
                    const int voice = sub_1400c8840(ViewOf(this));
                    sub_1400687b0(events, id, ViewOf(this), voice);
                }
            }
        } else if (type == 0x1c) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                sub_1400d9db0(ViewOf(this), 1);
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                sub_1400d9db0(ViewOf(this), 0);
                break;
            }
        } else if (type == 0x1d) {
            // The action that follows a counter.
            if (IsStarting(trig)) {
                MobView* mob = ViewOf(this);
                const int arg = static_cast<int>(item->m_param10);
                mob->m_action63e0 = mob->m_action11d0.GetCurrentBacBaseId() + static_cast<int>(item->m_param0c);
                ViewOf(this)->m_skillSlot63e4 = m_activeSkillSlot364;
                sub_1400d86c0(ViewOf(this), arg);
            }
        } else if (type == 0x1e) {
            if (IsStarting(trig)) {
                sub_1400c4570(ViewOf(this), 0x43);
            }
        } else if (type == 0x1f) {
            if (IsStarting(trig)) {
                sub_1400c4570(ViewOf(this), 0x44);
            }
        } else if (type == 0x20) {
            if (IsStarting(trig)) {
                sub_1400c4570(ViewOf(this), 0x45);
            }
        } else if (type == 0x21) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                ViewOf(this)->m_flags58 |= 0x800u;
                sub_1400d9910(ViewOf(this));
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags58 &= ~0x800u;
                sub_1400d5630(ViewOf(this));
                break;
            }
        } else if (type == 0x23) {
            // Darkens the stage.
            if (item->m_param0c >= 1.0f && !(ViewOf(this)->m_flagsB0 & 0x10)) {
                return;
            }
            if (GetBattlePostEffect() != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                    ViewOf(this)->m_sub6430.ClearDarkness();
                    ViewOf(this)->m_sub6430.m_unk18 = 1;
                    break;
                case BAC_TRIGGER_EXIT:
                    ViewOf(this)->m_sub6430.m_unk18 = 0;
                    break;
                }
            }
        } else if (type == 0x4b) {
            if (item->m_param18 >= 1.0f && !(ViewOf(this)->m_flagsB0 & 0x10)) {
                return;
            }
            if (GetBattlePostEffect() != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER: {
                    MobDarkness darkness;
                    darkness.m_active00 = 1;
                    darkness.m_value04 = item->m_param0c;
                    darkness.m_value08 = item->m_param10;
                    darkness.m_kind0c = item->m_param14 > 0.0f ? 1 : 0;
                    MobView* mob = ViewOf(this);
                    mob->m_sub6430.m_unk18 = 1;
                    mob->m_sub6430.Darkness() = darkness;
                    break;
                }
                case BAC_TRIGGER_EXIT: {
                    MobView* mob = ViewOf(this);
                    mob->m_sub6430.m_unk18 = 0;
                    mob->m_sub6430.ClearDarkness();
                    break;
                }
                }
            }
        } else if (type == 0x24) {
            if (GetBattlePostEffect() != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                    ViewOf(this)->m_sub6430.m_unk1c = 1;
                    switch (ViewOf(this)->GetFormKind()) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 8:
                    case 9:
                        ViewOf(this)->m_sub6430.m_unkac = 80.0f;
                        break;
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                        ViewOf(this)->m_sub6430.m_unkac = 15.0f;
                        break;
                    default:
                        ViewOf(this)->m_sub6430.m_unkac = 15.0f;
                        break;
                    }
                    break;
                case BAC_TRIGGER_EXIT:
                    ViewOf(this)->m_sub6430.m_unk1c = 0;
                    ViewOf(this)->m_sub6430.m_unkac = 15.0f;
                    break;
                }
            }
        } else if (type == 0x25) {
            // Goes on with another action when its last shot of a kind is the one of the skill.
            if (IsStarting(trig)) {
                MobView* mob = ViewOf(this);
                const int bank = static_cast<int>(item->m_param10);
                const int id = static_cast<int>(item->m_param14);
                const int action = mob->m_action11d0.GetCurrentBacBaseId() + static_cast<int>(item->m_param0c);
                ShotManagerView* shots = g_shotManager_14157f960;
                const int count = sub_14025d620(shots, bank, id, mob);
                if (count > 0) {
                    ShotActorView* last = sub_14025d5c0(shots, bank, id, ViewOf(this), count - 1);
                    if (last != nullptr && last == sub_1400f6a30(ViewOf(this), m_activeSkillSlot364)) {
                        sub_1400c3be0(ViewOf(this), action);
                        MobBodyView* body = static_cast<MobBodyView*>(vf42());
                        if (body != nullptr) {
                            body->Update28(0.0f);
                        }
                        const int slot = m_activeSkillSlot364;
                        if (static_cast<unsigned int>(slot) <= 8u) {
                            MobShotSlot& shot = ViewOf(this)->m_shots18a0[slot];
                            shot.m_shown08 = shot.m_shot00;
                        }
                    }
                }
            }
        } else if (type == 0x26) {
            ShotManagerView* shots = g_shotManager_14157f960;
            if (IsStarting(trig)) {
                const int bank = static_cast<int>(item->m_param10);
                const int id = static_cast<int>(item->m_param14);
                if (item->m_param18 >= 1.0f) {
                    sub_14025d810(shots, bank, id, ViewOf(this),
                                  item->m_param0c, item->m_param1c);
                } else {
                    sub_14025d760(shots, bank, id, ViewOf(this),
                                  item->m_param0c, item->m_param1c);
                }
            }
        } else if (type == 0x27) {
            // Keeps the animation in step with the fighter that throws it.
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT: {
                MobThrowLink* link = &ViewOf(this)->m_throwLinkA10;
                if (link != nullptr && link->m_owner10 != nullptr) {
                    MobView* owner = link->m_owner10;
                    MobBodyView* body = static_cast<MobBodyView*>(vf42());
                    if (body != nullptr) {
                        MobBodyAnimSeqHolder* seq = body->GetAnimSeqHolder(-1);
                        if (seq != nullptr) {
                            m_frameD0 = owner->m_action11d0.m_frameD0;
                            sub_14028b8f0(seq, FixedToFloat(m_frameD0));
                        }
                    }
                }
                break;
            }
            }
        } else if (type == 0x28) {
            // Hides the others while the camera of the action runs.
            if (sub_140155f80(manager) != 0) {
                continue;
            }
            if (sub_1400d0230(ViewOf(this)) == 0) {
                if (trig == BAC_TRIGGER_EXIT && (ViewOf(this)->m_flags5c & 0x20000u)) {
                    for (int j = 0; j < 14; ++j) {
                        MobView* mob = GetMobAt(manager, j);
                        if (mob != nullptr && mob != ViewOf(this)) {
                            mob->m_flags74 &= ~0x10u;
                        }
                    }
                    ViewOf(this)->m_flags5c &= ~0x20000u;
                }
                continue;
            }
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                for (int j = 0; j < 14; ++j) {
                    MobView* mob = GetMobAt(manager, j);
                    if (mob != nullptr && mob != ViewOf(this)) {
                        SetFlag(mob->m_flags74, 0x10u, sub_1400b9260(g_battleCamMgr_14157f168, 0) == 2);
                    }
                }
                ViewOf(this)->m_flags5c |= 0x20000u;
                break;
            case BAC_TRIGGER_EXIT:
                for (int j = 0; j < 14; ++j) {
                    MobView* mob = GetMobAt(manager, j);
                    if (mob != nullptr && mob != ViewOf(this)) {
                        mob->m_flags74 &= ~0x10u;
                    }
                }
                ViewOf(this)->m_flags5c &= ~0x20000u;
                break;
            }
        } else if (type == 0x2a) {
            if (IsStarting(trig)) {
                MobBodyView* body = static_cast<MobBodyView*>(vf42());
                if (body != nullptr) {
                    int partSet = static_cast<int>(item->m_param0c);
                    if (partSet < 0) {
                        partSet = ViewOf(this)->GetStats()->m_bodyPartSet14;
                    }
                    body->ChangePartSet1D0(partSet, 1, static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_duration02)));
                }
            }
        } else if (type == 0x2b) {
            // Aims at the nearest enemy or, when asked to, at the nearest object of a quest.
            if (ViewOf(this) == nullptr) {
                continue;
            }
            float range = item->m_param0c * item->m_param0c;
            const int withObjects = static_cast<int>(item->m_param10);
            MapObject* nearestObject = nullptr;
            int nearestIndex = -1;
            MobView* nearest = FindNearestEnemy(this, manager, range);
            if (withObjects != 0) {
                QuestTargetView* quest = g_questTargets_1415827e8;
                if (quest != nullptr) {
                    MapWorld* map = static_cast<int>(g_actionAuxEnd_141587a60 - g_actionAuxBegin_141587a58) > 0
                                        ? static_cast<MapWorld*>(g_actionAuxBegin_141587a58[0])
                                        : nullptr;
                    if (map != nullptr) {
                        for (int j = 0, count = static_cast<int>(quest->m_objectsAa0.size()); j < count; ++j) {
                            const int index = j >= 0 && j < static_cast<int>(quest->m_objectsAa0.size())
                                                  ? quest->m_objectsAa0[j]
                                                  : -1;
                            MapObject* object = map->GetObject(index);
                            if (object == nullptr || object->m_unknown020 == 0 || object->IsShown() == 0 ||
                                sub_140269b00(quest, object) != 0) {
                                continue;
                            }
                            const float distance =
                                LengthSquared(Subtract(ViewOf(this)->m_center430, object->m_matrix.Row(3)));
                            if (distance < range) {
                                range = distance;
                                nearestObject = object;
                                nearestIndex = index;
                                nearest = nullptr;
                            }
                        }
                    }
                }
            }
            if (nearest != nullptr) {
                ViewOf(this)->GetTarget()->Clear();
                sub_140078380(ViewOf(this), nearest, 0);
            } else if (nearestObject != nullptr) {
                ViewOf(this)->GetTarget()->Clear();
                sub_1400d9d80(ViewOf(this), nearestObject, nearestIndex);
            }
        } else if (type == 0x2c) {
            if (IsStarting(trig)) {
                MobPhysicsView* physics = static_cast<MobPhysicsView*>(ViewOf(this)->m_unk4e0);
                if (physics != nullptr && physics->GetKind() == 2) {
                    sub_1401412d0(physics, static_cast<int>(item->m_param0c), 0);
                }
            }
        } else if (type == 0x2d) {
            if (IsStarting(trig)) {
                MobPhysicsView* physics = static_cast<MobPhysicsView*>(ViewOf(this)->m_unk4e0);
                if (physics != nullptr && physics->GetKind() == 2) {
                    sub_140141240(physics, static_cast<int>(item->m_param0c));
                }
            }
        } else if (type == 0x2e) {
            if (IsStarting(trig)) {
                MobPhysicsView* physics = static_cast<MobPhysicsView*>(ViewOf(this)->m_unk4e0);
                if (physics != nullptr && physics->GetKind() == 2) {
                    const int part = static_cast<int>(item->m_param0c);
                    if (part == 0) {
                        for (int j = 0; j < 14; ++j) {
                            MobView* mob = GetMobAt(manager, j);
                            if (mob != nullptr && mob != ViewOf(this) && mob->IsProjectileBlocked208() == 0) {
                                sub_1400ef740(mob, ViewOf(this)->m_slotIndex44);
                            }
                        }
                    }
                    sub_140141280(physics, part);
                }
            }
        } else if (type == 0x2f) {
            // Hides those who have no part in a throw from the picture of those who do, and the other way round.
            MobThrowLink* link = &ViewOf(this)->m_throwLinkA10;
            if (link != nullptr) {
                MobView* owner = link->m_owner10;
                MobView* partner = link->m_partner20;
                int watched = 0;
                if (owner == sub_1400b9210(g_battleCamMgr_14157f168) ||
                    partner == sub_1400b9210(g_battleCamMgr_14157f168)) {
                    watched = 1;
                }
                for (int j = 0; j < 14; ++j) {
                    MobView* mob = GetMobAt(manager, j);
                    if (mob == nullptr) {
                        continue;
                    }
                    int takesPart = 0;
                    if (mob == owner || mob == partner) {
                        takesPart = 1;
                    }
                    switch (trig) {
                    case BAC_TRIGGER_ENTER:
                        if (watched != takesPart) {
                            mob->m_flags74 |= 0x20u;
                        }
                        break;
                    case BAC_TRIGGER_EXIT:
                        if (watched != takesPart) {
                            mob->m_flags74 &= ~0x20u;
                        }
                        break;
                    }
                }
            }
        } else if (type == 0x30) {
            MobView* mob = ViewOf(this);
            if (mob == sub_1400b9210(g_battleCamMgr_14157f168) && sub_1400d0210(mob) != 0) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                    sub_140157cc0(manager, 0);
                    break;
                case BAC_TRIGGER_EXIT:
                    sub_140157cc0(manager, 1);
                    break;
                }
            }
        } else if (type == 0x31) {
            // Gives a share of the health, in percent, over the time of the item.
            switch (trig) {
            case BAC_TRIGGER_STAY: {
                float share = 1.0f;
                const float health = ViewOf(this)->GetStats()->m_factor054 * item->m_param0c;
                const std::uint16_t duration = item->m_hdr.m_duration02;
                if (duration != 0) {
                    share = 1.0f / static_cast<float>(duration);
                }
                const float gain = Common::GetFrameRateRatio() * share * health * 0.01f;
                sub_1400c0e00(ViewOf(this), gain);
                break;
            }
            case BAC_TRIGGER_EXIT: {
                const float now = FixedToFloat(curFrame) - Common::GetNominalFrameRate() * m_deltaTime3c8;
                const std::uint16_t duration = item->m_hdr.m_duration02;
                const float rest =
                    static_cast<float>(static_cast<std::uint16_t>(item->m_hdr.m_startTime00) + duration) - now;
                if (rest > 0.0f) {
                    float share = 1.0f;
                    const float health = ViewOf(this)->GetStats()->m_factor054 * item->m_param0c;
                    if (duration != 0) {
                        share = 1.0f / static_cast<float>(duration);
                    }
                    sub_1400c0e00(ViewOf(this), share * rest * health * 0.01f);
                }
                break;
            }
            }
        } else if (type == 0x35) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY: {
                float value = item->m_param0c;
                if (value < 0.0f) {
                    value = 0.0f;
                } else if (value > 1.0f) {
                    value = 1.0f;
                }
                m_unk380 = value;
                break;
            }
            case BAC_TRIGGER_EXIT:
                m_unk380 = -1.0f;
                break;
            }
        } else if (type == 0x36) {
            if (IsStarting(trig)) {
                typedef void (*Callback)(float, float, float, float, float, void*);
                Callback callback = reinterpret_cast<Callback>(m_unk3b0);
                if (callback != nullptr) {
                    callback(item->m_param0c, item->m_param10, item->m_param14, item->m_param18, item->m_param1c, m_unk3b8);
                }
            }
        } else if (type == 0x37) {
            if (IsStarting(trig)) {
                const float rest = item->m_param0c - static_cast<float>(static_cast<std::int16_t>(curFrame >> 16) -
                                                                        static_cast<std::uint16_t>(item->m_hdr.m_startTime00));
                if (rest > 0.0f) {
                    ViewOf(this)->m_frames1e98 = rest;
                }
            }
        } else if (type == 0x38) {
            if (IsStarting(trig)) {
                MobView* target = ViewOf(this)->GetLockTarget();
                if (target != nullptr) {
                    target->m_flags68 &= ~0x20u;
                }
            }
        } else if (type == 0x39) {
            // Splits the picture.
            switch (trig) {
            case BAC_TRIGGER_ENTER: {
                BattleCameraManagerView* camera = g_battleCamMgr_14157f168;
                if (camera != nullptr && sub_1400b93e0(camera, ViewOf(this)) != 0 && sub_1400d0230(ViewOf(this)) != 0) {
                    sub_1400b9a90(camera, item->m_param0c, item->m_param10, item->m_param14, item->m_param18, item->m_param1c);
                }
                break;
            }
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT: {
                BattleCameraManagerView* camera = g_battleCamMgr_14157f168;
                if (camera != nullptr && sub_1400b93e0(camera, ViewOf(this)) != 0 && sub_1400d0230(ViewOf(this)) != 0) {
                    sub_1400b9bc0(camera);
                }
                break;
            }
            }
        } else if (type == 0x3a) {
            if (sub_140120520(ViewOf(this)) != 0) {
                sub_14014bbf0(&manager->m_combination4dc8, 2);
            }
        } else if (type == 0x3b) {
            if (sub_140120520(ViewOf(this)) != 0) {
                sub_14014bbf0(&manager->m_combination4dc8, 4);
            }
        } else if (type == 0x3c) {
            if (trig == BAC_TRIGGER_ENTER) {
                sub_140109b40(ViewOf(this)->m_throwCtrlB10, static_cast<std::uint16_t>(item->m_hdr.m_startTime00),
                              static_cast<std::uint16_t>(item->m_hdr.m_duration02), item->m_param0c);
            }
        } else if (type == 0x3e) {
            if (IsStarting(trig)) {
                sub_140109a80(ViewOf(this)->m_throwCtrlB10, item->m_param0c);
            }
        } else if (type == 0x3f) {
            if (IsStarting(trig)) {
                sub_14021f250(g_overlimitEvent_14157fa08, ViewOf(this));
            }
        } else if (type == 0x40) {
            if (ViewOf(this) == nullptr) {
                continue;
            }
            MobView* target = nullptr;
            if (sub_1401205d0(ViewOf(this)) != 0) {
                target = sub_1401074e0(ViewOf(this)->m_throwCtrlB10);
            }
            if (target == nullptr) {
                float range = item->m_param0c * item->m_param0c;
                target = FindNearestEnemy(this, manager, range);
            }
            if (target != nullptr) {
                sub_140078380(ViewOf(this), target, 0);
            }
        } else if (type == 0x41) {
            if (IsStarting(trig)) {
                MobView* target = ViewOf(this)->GetLockTarget();
                if (target != nullptr) {
                    sub_1400d4a20(target, ViewOf(this));
                }
            }
        } else if (type == 0x42) {
            // As 0x2f, for the three of a combination skill.
            if (sub_140120520(ViewOf(this)) != 0) {
                MobView* first = sub_140107470(ViewOf(this)->m_throwCtrlB10);
                MobView* second = sub_1401074a0(ViewOf(this)->m_throwCtrlB10);
                MobView* target = sub_1401074e0(ViewOf(this)->m_throwCtrlB10);
                int watched = 0;
                if (first == sub_1400b9210(g_battleCamMgr_14157f168) ||
                    second == sub_1400b9210(g_battleCamMgr_14157f168) ||
                    target == sub_1400b9210(g_battleCamMgr_14157f168)) {
                    watched = 1;
                }
                for (int j = 0; j < 14; ++j) {
                    MobView* mob = GetMobAt(manager, j);
                    if (mob == nullptr) {
                        continue;
                    }
                    int takesPart = 0;
                    if (mob == first || mob == second || mob == target) {
                        takesPart = 1;
                    }
                    switch (trig) {
                    case BAC_TRIGGER_ENTER:
                        if (watched != takesPart) {
                            mob->m_flags74 |= 0x40u;
                        }
                        break;
                    case BAC_TRIGGER_EXIT:
                        if (watched != takesPart) {
                            mob->m_flags74 &= ~0x40u;
                        }
                        break;
                    }
                }
            }
        } else if (type == 0x43) {
            MobView* mob = ViewOf(this);
            if (mob != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                case BAC_TRIGGER_STAY:
                    sub_1400d7110(mob, item->m_param0c);
                    ViewOf(this)->m_flags5c |= 0x100u;
                    break;
                case BAC_TRIGGER_EXIT:
                    mob->m_flags5c &= ~0x100u;
                    break;
                }
            }
        } else if (type == 0x58) {
            MobView* mob = ViewOf(this);
            if (mob != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                case BAC_TRIGGER_STAY:
                    sub_1400d9d30(mob, static_cast<int>(item->m_param0c), static_cast<int>(item->m_param10),
                                  static_cast<int>(item->m_param14));
                    ViewOf(this)->m_flags5c |= 0x1000000u;
                    break;
                case BAC_TRIGGER_EXIT:
                    mob->m_flags5c &= ~0x1000000u;
                    break;
                }
            }
        } else if (type == 0x44) {
            // Damage in percent of the full health.
            MobView* mob = ViewOf(this);
            if (mob != nullptr && IsStarting(trig) && (mob->m_state15c0 != 0x50 || !(mob->m_flags60 & 0x20u))) {
                const float damage = mob->GetStats()->m_factor054 * item->m_param0c * 0.01f;
                sub_1400c6ae0(mob, fabsf(damage), 0.0f, 0, damage < 0.0f ? 1 : 0, 0, 1);
            }
        } else if (type == 0x45) {
            if (sub_140120520(ViewOf(this)) != 0) {
                sub_140109d90(ViewOf(this)->m_throwCtrlB10, 1);
            }
        } else if (type == 0x46) {
            if (sub_140120520(ViewOf(this)) != 0) {
                sub_140109d90(ViewOf(this)->m_throwCtrlB10, 0);
            }
        } else if (type == 0x47) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                ViewOf(this)->m_flags5c |= 0x200u;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags5c &= ~0x200u;
                break;
            }
        } else if (type == 0x48) {
            void* physics = ViewOf(this)->m_unk4e0;
            if (physics != nullptr) {
                sub_140140210(physics, 1);
            }
        } else if (type == 0x49) {
            void* physics = ViewOf(this)->m_unk4e0;
            if (physics != nullptr) {
                sub_140140210(physics, 0);
            }
        } else if (type == 0x4a) {
            // Seals the running skill for a while.
            if (IsStarting(trig) && item->m_param0c > 0.0f) {
                void* seal = ViewOf(this)->m_skillSeal11c0;
                if (seal != nullptr) {
                    const int slot = ViewOf(this)->GetSkillSlot();
                    const int arg = sub_1400c8770(ViewOf(this));
                    sub_140115050(seal, slot, item->m_param0c, arg);
                }
            }
        } else if (type == 0x4c) {
            if (IsStarting(trig)) {
                void* events = sub_140064940();
                if (events != nullptr) {
                    int id = ViewOf(this)->m_slotIndex44;
                    if (sub_140086cb0(g_battleManager_1415681c0) != 0) {
                        id = ViewOf(this)->m_value2300;
                    }
                    sub_1400687b0(events, id, ViewOf(this), static_cast<int>(item->m_param0c));
                }
            }
        } else if (type == 0x4e) {
            if (IsStarting(trig)) {
                if (static_cast<int>(item->m_param18) == 0) {
                    sub_1400deff0(ViewOf(this), static_cast<int>(item->m_param0c), static_cast<int>(item->m_param10),
                                  static_cast<int>(item->m_param14));
                } else {
                    sub_1400df080(ViewOf(this), static_cast<int>(item->m_param0c), static_cast<int>(item->m_param10));
                }
            }
        } else if (type == 0x4f) {
            if (IsStarting(trig)) {
                const Eva::EmVector dir = Negate(ViewOf(this)->m_dir1cd0);
                sub_1400d8e90(ViewOf(this), &dir, 1);
            }
        } else if (type == 0x50) {
            if (IsStarting(trig)) {
                ViewOf(this)->m_throwLinkA10.m_valueD8 = 0;
                ViewOf(this)->m_throwLinkA10.m_valueD4 = item->m_param0c;
                ViewOf(this)->m_value1e48 = item->m_param10;
                sub_1400d9610(ViewOf(this), 1);
                sub_1400d95e0(ViewOf(this), item->m_param14);
            }
        } else if (type == 0x51) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                ViewOf(this)->m_flags5c |= 0x40000u;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags5c &= ~0x40000u;
                break;
            }
        } else if (type == 0x52) {
            if (IsStarting(trig) && ViewOf(this)->m_command4e8 != nullptr) {
                const MobSkillSlotView* skill = static_cast<const MobSkillSlotView*>(GetActiveSkillData());
                if (skill != nullptr) {
                    const std::uint16_t id = skill->m_id0a;
                    const std::uint16_t skillType = skill->m_type36;
                    MobView* mob = ViewOf(this);
                    mob->m_skill6688.m_type00 = skillType;
                    mob->m_skill6688.m_id02 = id;
                    ViewOf(this)->m_flags5c |= 0x80000u;
                }
            }
        } else if (type == 0x53) {
            if (IsStarting(trig) && ViewOf(this)->m_command4e8 != nullptr) {
                if (GetActiveSkillData() != nullptr) {
                    ViewOf(this)->m_skill6688.Clear();
                    ViewOf(this)->m_flags5c &= ~0x80000u;
                }
            }
        } else if (type == 0x54) {
            if (IsStarting(trig)) {
                ViewOf(this)->m_throwLinkA10.m_valueD8 = 1;
                ViewOf(this)->m_throwLinkA10.m_valueD4 = item->m_param0c;
            }
        } else if (type == 0x55) {
            // Another aura while the item runs.
            switch (trig) {
            case BAC_TRIGGER_ENTER:
                sub_140102370(ViewOf(this)->m_auraCtrlA00, static_cast<int>(item->m_param0c), static_cast<int>(item->m_param10));
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                if ((ViewOf(this)->m_flagsB0 & 0x10) ||
                    static_cast<const AuraView*>(ViewOf(this)->m_auraCtrlA00)->m_value0c >= 0) {
                    sub_140102380(ViewOf(this)->m_auraCtrlA00);
                }
                break;
            }
        } else if (type == 0x56) {
            const int slot = m_activeSkillSlot364;
            if (static_cast<unsigned int>(slot) <= 8u) {
                MobShotSlot& shot = ViewOf(this)->m_shots18a0[slot];
                shot.m_shown08 = shot.m_shot00;
            }
        } else if (type == 0x59) {
            if (IsStarting(trig)) {
                MobView* owner = ViewOf(this)->m_throwLinkA10.m_owner10;
                ViewOf(this)->GetTarget()->Clear();
                sub_140078380(ViewOf(this), owner, 0);
            }
        } else if (type == 0x5a) {
            // Hides those who have no part in a throw while the camera is on it.
            MobThrowLink* link = &ViewOf(this)->m_throwLinkA10;
            if (link != nullptr) {
                MobView* owner = link->m_owner10;
                MobView* partner = link->m_partner20;
                if (owner != sub_1400b9210(g_battleCamMgr_14157f168) && partner != sub_1400b9210(g_battleCamMgr_14157f168)) {
                    continue;
                }
                for (int j = 0; j < 14; ++j) {
                    MobView* mob = GetMobAt(manager, j);
                    if (mob == nullptr) {
                        continue;
                    }
                    int takesPart = 0;
                    if (mob == owner || mob == partner) {
                        takesPart = 1;
                    }
                    switch (trig) {
                    case BAC_TRIGGER_ENTER:
                        if (takesPart == 0) {
                            mob->m_flags74 |= 0x80u;
                        }
                        break;
                    case BAC_TRIGGER_EXIT:
                        if (takesPart == 0) {
                            mob->m_flags74 &= ~0x80u;
                        }
                        break;
                    }
                }
            }
        } else if (type == 0x5b) {
            MobView* mob = ViewOf(this);
            if (mob == sub_1400b9210(g_battleCamMgr_14157f168) && sub_1400d0210(mob) != 0) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                    Common::Scene::GetInstancePtr()->EnableNotDrawFog(1);
                    break;
                case BAC_TRIGGER_EXIT:
                case BAC_TRIGGER_ENTER_AND_EXIT:
                    Common::Scene::GetInstancePtr()->EnableNotDrawFog(0);
                    break;
                }
            }
        } else if (type == 0x5c) {
            if (IsStarting(trig)) {
                ViewOf(this)->m_flags5c |= 0x80000000u;
            }
        } else if (type == 0x5d) {
            if (IsStarting(trig)) {
                ViewOf(this)->m_flags5c &= ~0x80000000u;
            }
        } else if (type == 0x5e) {
            switch (trig) {
            case BAC_TRIGGER_ENTER:
                ViewOf(this)->m_flags60 |= 1u;
                break;
            case BAC_TRIGGER_EXIT:
            case BAC_TRIGGER_ENTER_AND_EXIT:
                ViewOf(this)->m_flags60 &= ~1u;
                break;
            }
        } else if (type == 0x5f) {
            MobView* mob = ViewOf(this);
            if (mob != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                case BAC_TRIGGER_STAY: {
                    float percent = item->m_param10;
                    if (percent < 0.0f) {
                        percent = 0.0f;
                    } else if (percent > 100.0f) {
                        percent = 100.0f;
                    }
                    sub_1400d7110(mob, item->m_param0c);
                    sub_1400d7100(ViewOf(this), percent);
                    ViewOf(this)->m_flags60 |= 0x10u;
                    break;
                }
                case BAC_TRIGGER_EXIT:
                    mob->m_flags60 &= ~0x10u;
                    break;
                }
            }
        } else if (type == 0x60) {
            if (IsStarting(trig)) {
                void* events = sub_140064940();
                if (events != nullptr) {
                    sub_1400653c0(events, ViewOf(this), 0x61, -1, -1);
                }
            }
        } else if (type == 0x61) {
            // Hides the fighter itself while its own camera is a certain one.
            if (sub_140155f80(manager) != 0) {
                continue;
            }
            if (sub_1400d0230(ViewOf(this)) == 0) {
                if (trig == BAC_TRIGGER_EXIT && (ViewOf(this)->m_flags60 & 0x80u)) {
                    ViewOf(this)->m_flags74 &= ~0x2000u;
                    ViewOf(this)->m_flags60 &= ~0x80u;
                }
                continue;
            }
            switch (trig) {
            case BAC_TRIGGER_ENTER:
            case BAC_TRIGGER_STAY:
                if (sub_1400b9260(g_battleCamMgr_14157f168, 0) == 2) {
                    ViewOf(this)->m_flags74 |= 0x2000u;
                    ViewOf(this)->m_flags60 |= 0x80u;
                } else {
                    ViewOf(this)->m_flags74 &= ~0x2000u;
                    ViewOf(this)->m_flags60 |= 0x80u;
                }
                break;
            case BAC_TRIGGER_EXIT:
                ViewOf(this)->m_flags74 &= ~0x2000u;
                ViewOf(this)->m_flags60 &= ~0x80u;
                break;
            }
        } else if (type == 0x62) {
            // Goes on with another action once a sum has grown enough.
            switch (trig) {
            case BAC_TRIGGER_ENTER:
                sub_1400d5590(ViewOf(this));
                break;
            case BAC_TRIGGER_STAY:
                if (sub_1400d0210(ViewOf(this)) != 0 && sub_1400c7fd0(ViewOf(this)) >= item->m_param0c) {
                    MobView* mob = ViewOf(this);
                    sub_1400c3be0(mob, static_cast<int>(static_cast<float>(mob->m_action11d0.GetCurrentBacBaseId()) +
                                                        item->m_param10));
                    MobBodyView* body = static_cast<MobBodyView*>(vf42());
                    if (body != nullptr) {
                        body->Update28(0.0f);
                    }
                }
                break;
            }
        } else if (type == 0x63) {
            if (IsStarting(trig)) {
                const float rest = item->m_param0c - static_cast<float>(static_cast<std::int16_t>(curFrame >> 16) -
                                                                        static_cast<std::uint16_t>(item->m_hdr.m_startTime00));
                if (rest > 0.0f) {
                    const int kind = static_cast<int>(item->m_param10);
                    MobView* mob = ViewOf(this);
                    mob->m_frames1ea0 = rest;
                    mob->m_kind1e9c = kind;
                }
            }
        } else if (type == 0x64) {
            MobView* mob = ViewOf(this);
            if (mob != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                case BAC_TRIGGER_STAY:
                    sub_1400d9d10(mob, static_cast<int>(item->m_param0c), static_cast<int>(item->m_param10),
                                  static_cast<int>(item->m_param14));
                    ViewOf(this)->m_flags60 |= 0x100u;
                    break;
                case BAC_TRIGGER_EXIT:
                    mob->m_flags60 &= ~0x100u;
                    break;
                }
            }
        } else if (type == 0x65) {
            // As 0x5f, in one form only.
            MobView* mob = ViewOf(this);
            if (mob != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                case BAC_TRIGGER_STAY:
                    if (static_cast<int>(item->m_param14) == mob->GetFormKind()) {
                        float percent = item->m_param10;
                        if (percent < 0.0f) {
                            percent = 0.0f;
                        } else if (percent > 100.0f) {
                            percent = 100.0f;
                        }
                        sub_1400d7110(ViewOf(this), item->m_param0c);
                        sub_1400d7100(ViewOf(this), percent);
                        ViewOf(this)->m_flags60 |= 0x200u;
                    }
                    break;
                case BAC_TRIGGER_EXIT:
                    mob->m_flags60 &= ~0x200u;
                    break;
                }
            }
        } else if (type == 0x66) {
            if (ViewOf(this) == nullptr) {
                continue;
            }
            const int player = sub_140092050(&manager->m_unk7c);
            if (static_cast<unsigned int>(player) < 14u) {
                MobView* own = manager->m_mobs3a58[player];
                if (own != nullptr && ViewOf(this)->m_slotIndex44 == own->m_slotIndex44) {
                    MobView* shown = sub_1400b9210(g_battleCamMgr_14157f168);
                    if (shown != nullptr && ViewOf(this)->m_slotIndex44 == shown->m_slotIndex44 && IsStarting(trig)) {
                        const int value = sub_1400c98d0(ViewOf(this));
                        if (value != -1) {
                            const int id = sub_140086cb0(manager) != 0 ? ViewOf(this)->m_value2300 : ViewOf(this)->m_slotIndex44;
                            sub_14006cd50(300, id);
                            if (manager->m_unk4a60 != nullptr) {
                                sub_1401eb170(manager->m_unk4a60, ViewOf(this)->m_slotIndex44, value);
                            }
                        }
                        sub_1400d9de0(ViewOf(this), -1);
                    }
                }
            }
        } else if (type == 0x67) {
            MobView* mob = ViewOf(this);
            if (mob != nullptr) {
                switch (trig) {
                case BAC_TRIGGER_ENTER:
                case BAC_TRIGGER_STAY:
                case BAC_TRIGGER_ENTER_AND_EXIT:
                    mob->m_flags60 |= 0x4000u;
                    break;
                case BAC_TRIGGER_EXIT:
                    mob->m_flags60 &= ~0x4000u;
                    break;
                }
            }
        } else if (type == 0x68) {
            // Turns the two of a throw to each other.
            if (IsStarting(trig) && sub_140120bd0(ViewOf(this)) != 0) {
                MobView* mob = ViewOf(this);
                MobView* owner = mob->m_throwLinkA10.m_owner10;
                MobView* partner = mob->m_throwLinkA10.m_partner20;
                if (owner != nullptr && partner != nullptr) {
                    Eva::EmVector dir = mob->m_dir1cd0;
                    if (owner->m_slotIndex44 == mob->m_slotIndex44) {
                        Eva::EmVector from;
                        Eva::EmVector to;
                        const Eva::EmVector* start = sub_1400c8550(owner, &from);
                        dir.v = _mm_sub_ps(sub_1400c8550(partner, &to)->v, start->v);
                    } else {
                        Eva::EmVector from;
                        Eva::EmVector to;
                        const Eva::EmVector* start = sub_1400c8550(partner, &from);
                        dir.v = _mm_sub_ps(sub_1400c8550(owner, &to)->v, start->v);
                    }
                    sub_140077b10(&dir);
                    ViewOf(this)->m_value8c = 1;
                    sub_1400d8e90(ViewOf(this), &dir, 1);
                }
            }
        } else if (type == 0x69) {
            if (IsStarting(trig)) {
                ViewOf(this)->m_flags60 |= 0x80000u;
            }
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
