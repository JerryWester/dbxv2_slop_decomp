#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;
class MobAction;
struct HitShape;
struct HitResultEntry;

// ============================================================================
// BAC (Battle Action) binary format structures and flag semantics
// ============================================================================

// Entry header shared by every BAC type item (8 bytes).
// Evaluated by MobAction::CheckBacEntryCondition (0x1400ee660) + sub_1400bdc10.
enum BacConditionFlag : std::uint16_t {
    BAC_COND_SELF_FLAGB0_SET     = 0x0001u,  // Require (mob->m_flagsB0 & 1) != 0
    BAC_COND_SELF_FLAGB0_CLEAR   = 0x0002u,  // Require (mob->m_flagsB0 & 1) == 0
    BAC_COND_LOCAL_OR_CAM_FOCUS  = 0x0004u,  // Require local/camera focus check (mob->m_flags64 & 0x10)
    BAC_COND_TARGET_FLAGB0_SET   = 0x0008u,  // Require throw/grab partner (mob+0xb10) has (flagsB0 & 1) != 0
    BAC_COND_TARGET_FLAGB0_CLEAR = 0x0010u,  // Require throw/grab partner (mob+0xb10) has (flagsB0 & 1) == 0
};

// Return value of MobAction::CheckBacEntryCondition (0x1400ee660) / sub_1400bdc10.
enum BacTriggerState : int {
    BAC_TRIGGER_INACTIVE       = -1,  // Outside window or condition failed
    BAC_TRIGGER_ENTER          = 0,   // Window [start, start+duration) entered this tick
    BAC_TRIGGER_STAY           = 1,   // Continuing inside active window
    BAC_TRIGGER_EXIT           = 2,   // Window exited this tick
    BAC_TRIGGER_ENTER_AND_EXIT = 3,   // Single-step enter and exit on the same tick
};

// BAC Type 0x07 (BcmCallback) cancel-category bitmask.
// Each bit maps to one of the 20 CancelRange vectors in MobAction::m_cancelWindows180[20]
// (see MobAction::GetCancelWindowList 0x1400f4c90 and vf12 0x1400f8130; bits 5 & 6 unused).
enum BacCancelFlag : std::uint32_t {
    BAC_CANCEL_BIT_00 = 1u << 0,   // slot 0  (+0x180)
    BAC_CANCEL_BIT_01 = 1u << 1,   // slot 1  (+0x198)
    BAC_CANCEL_BIT_02 = 1u << 2,   // slot 2  (+0x1b0)
    BAC_CANCEL_BIT_03 = 1u << 3,   // slot 3  (+0x1c8)
    BAC_CANCEL_BIT_04 = 1u << 4,   // slot 4  (+0x1e0)
    BAC_CANCEL_BIT_07 = 1u << 7,   // slot 5  (+0x1f8)
    BAC_CANCEL_BIT_08 = 1u << 8,   // slot 6  (+0x210)
    BAC_CANCEL_BIT_09 = 1u << 9,   // slot 7  (+0x228)
    BAC_CANCEL_BIT_10 = 1u << 10,  // slot 8  (+0x240)
    BAC_CANCEL_BIT_11 = 1u << 11,  // slot 9  (+0x258)
    BAC_CANCEL_BIT_12 = 1u << 12,  // slot 10 (+0x270)
    BAC_CANCEL_BIT_13 = 1u << 13,  // slot 11 (+0x288)
    BAC_CANCEL_BIT_14 = 1u << 14,  // slot 12 (+0x2a0)
    BAC_CANCEL_BIT_15 = 1u << 15,  // slot 13 (+0x2b8)
    BAC_CANCEL_BIT_16 = 1u << 16,  // slot 14 (+0x2d0)
    BAC_CANCEL_BIT_17 = 1u << 17,  // slot 15 (+0x2e8)
    BAC_CANCEL_BIT_18 = 1u << 18,  // slot 16 (+0x300)
    BAC_CANCEL_BIT_19 = 1u << 19,  // slot 17 (+0x318)
    BAC_CANCEL_BIT_20 = 1u << 20,  // slot 18 (+0x330)
    BAC_CANCEL_BIT_21 = 1u << 21,  // slot 19 (+0x348)
};

// BAC Type IDs dispatched by MobAction vtable slots [4]..[40] (0x140f6d148):
//   0x00 Animation              -> vf04 (0x1400fa6d0), stride 0x24
//   0x01 Hitbox                 -> vf05 (0x1400f7110), stride 0x40
//   0x02 Movement               -> vf06 (0x1400faad0), stride 0x24 (applies via vf07 0x1400f5a20)
//   0x03 Invulnerability        -> vf08 (0x1400fa070), stride 0x0c
//   0x04 TimeScale              -> vf09 (0x1400faa30), stride 0x0c (via ComputeTimeScale 0x1400f5110)
//   0x05 Tracking               -> vf10 (0x1400f9ed0), stride 0x10
//   0x06 ChargeControl A        -> vf11 (0x1400f8930), stride 0x10 (writes Mob->m_chargeA +0x9f0)
//   0x07 BcmCallback/Cancel     -> vf12 (0x1400f8130), stride 0x0c (populates m_cancelWindows180[20])
//   0x08 Effect (VFX)           -> vf13 (0x1400f9110), stride 0x30
//   0x09 Projectile (BSA Shot)  -> vf15 (0x1400fc290), stride 0x40 (spawns via Shot::Manager 0x14025d420)
//   0x0a Camera                 -> vf16 (0x1400f7d50), stride 0x4c
//   0x0b Sound                  -> vf17 (0x1400fc500), stride 0x10
//   0x0c Targeting/ColFlags     -> vf19 (0x1400f9d30), stride 0x0c (toggles Mob+0x54 bits 0x10/0x20)
//   0x0d PartInvisibility       -> vf20 (0x1400fbb30), stride 0x0c (calls MobBody::vf(0x378))
//   0x0e MobStatusFlags         -> vf18 (0x1400fb990), stride 0x0c (toggles Mob+0x54 bits 0x100000..0x1000000)
//   0x0f Functions (Type15)     -> vf21 (0x1400fc860, main switch 0x02..0x58+), vf22..vf26 sub-passes, stride 0x20
//   0x10 PostEffect             -> vf14 (0x1400fbcb0), stride 0x20
//   0x11 ThrowHandler           -> vf27 (0x1400fa170), stride 0x20
//   0x12 Physics                -> vf28 (0x1400fbfd0), stride 0x20
//   0x13 AuraEffect             -> vf29 (0x1400f7b40), stride 0x10
//   0x14 HomingMovement         -> vf30 (0x1400f8a40), stride 0x30
//   0x15 EyeMovement/FaceAnim   -> vf31 (0x1400f9920), stride 0x20
//   0x16 SpecialEffect/Type16   -> vf32 (0x1400fae20)
//   0x17 TransparencyEffect2    -> vf33 (0x140100b70)
//   0x18 DualSkillHandler       -> vf34 (0x1400f8c10)
//   0x19 ChargeControl B        -> vf35 (0x1400f8820), stride 0x10 (writes Mob->m_chargeB +0x9f8)
//   0x1b ExtendedType1B         -> vf36 (0x1400f9a60)
//   0x1c ExtendedType1C         -> vf37 (0x140100980)
//   0x1d ExtendedType1D         -> vf38 (0x1400fa420)
//   0x1e MobParam/CameraParam   -> vf39 (0x1400f7c40), stride 0x30
//   0x1f ExtendedType1F         -> vf40 (0x1400f8f40)
enum BacTypeId : int {
    BAC_TYPE_ANIMATION         = 0x00,
    BAC_TYPE_HITBOX            = 0x01,
    BAC_TYPE_MOVEMENT          = 0x02,
    BAC_TYPE_INVULNERABILITY   = 0x03,
    BAC_TYPE_TIMESCALE         = 0x04,
    BAC_TYPE_TRACKING          = 0x05,
    BAC_TYPE_CHARGE_A          = 0x06,
    BAC_TYPE_BCM_CALLBACK      = 0x07,
    BAC_TYPE_EFFECT            = 0x08,
    BAC_TYPE_PROJECTILE        = 0x09,
    BAC_TYPE_CAMERA            = 0x0a,
    BAC_TYPE_SOUND             = 0x0b,
    BAC_TYPE_TARGET_COL_FLAGS  = 0x0c,
    BAC_TYPE_PART_INVISIBILITY = 0x0d,
    BAC_TYPE_MOB_STATUS_FLAGS  = 0x0e,
    BAC_TYPE_FUNCTION          = 0x0f,
    BAC_TYPE_POST_EFFECT       = 0x10,
    BAC_TYPE_THROW_HANDLER     = 0x11,
    BAC_TYPE_PHYSICS           = 0x12,
    BAC_TYPE_AURA_EFFECT       = 0x13,
    BAC_TYPE_HOMING_MOVEMENT   = 0x14,
    BAC_TYPE_EYE_MOVEMENT      = 0x15,
    BAC_TYPE_SPECIAL_16        = 0x16,
    BAC_TYPE_TRANSPARENCY_2    = 0x17,
    BAC_TYPE_DUAL_SKILL        = 0x18,
    BAC_TYPE_CHARGE_B          = 0x19,
    BAC_TYPE_EXT_1B            = 0x1b,
    BAC_TYPE_EXT_1C            = 0x1c,
    BAC_TYPE_EXT_1D            = 0x1d,
    BAC_TYPE_MOB_PARAM_1E      = 0x1e,
    BAC_TYPE_EXT_1F            = 0x1f,
};

struct BacItemHeader {
    std::int16_t m_startTime00;     // +0x00 (in 60fps frames)
    std::int16_t m_duration02;      // +0x02 (in 60fps frames)
    std::uint16_t m_unk04;          // +0x04
    std::uint16_t m_condFlags06;    // +0x06 (BacConditionFlag bitmask)
};
static_assert(sizeof(BacItemHeader) == 0x08, "BacItemHeader size");

struct BacTypeList {
    std::uint16_t m_type00;         // +0x00 (BacTypeId)
    std::int16_t m_count02;         // +0x02
    std::uint32_t m_dataOffset04;   // +0x04 (relative to BacFile base; resolved by sub_140195cf0)
};
static_assert(sizeof(BacTypeList) == 0x08, "BacTypeList size");

struct BacEntry {
    std::uint32_t m_flags00;        // +0x00 (bit 31 set => empty/unused entry)
    std::int16_t m_typeListCount04; // +0x04
    std::uint16_t m_unk06;          // +0x06
    std::uint64_t m_typeListOff08;  // +0x08
};
static_assert(sizeof(BacEntry) == 0x10, "BacEntry size");

struct BacFile {
    unsigned char m_pad00[0x08];
    int m_entryCount08;             // +0x08
    unsigned char m_pad0c[0x38];
    float m_defaultBlendTime44;     // +0x44 (used by MobAction::Reset when slot 4 is present)
};

// BAC Type 0x00: Animation (0x24 bytes)
struct BacType00Animation {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_eanType08;       // +0x08 (-2 = char/skill EAN, 9 = special, etc.)
    std::int16_t m_eanIndex0a;      // +0x0a
    std::uint32_t m_flags0c;        // +0x0c (0x10000 = stop/reset layer)
    std::int16_t m_frameStart10;    // +0x10
    std::int16_t m_frameEnd12;      // +0x12 (-1 = auto from AnimationSequencer::GetAnimationFrameNum - 1)
    std::int16_t m_frameLoop14;     // +0x14
    std::uint16_t m_unk16;          // +0x16
    float m_speed18;                // +0x18
    float m_blendWeight1c;          // +0x1c
    float m_blendTime20;            // +0x20
};
static_assert(sizeof(BacType00Animation) == 0x24, "BacType00Animation size");

// BAC Type 0x01: Hitbox (0x40 bytes)
// Links directly to BDM damage resolution (vf05 0x1400f7110 -> HitManager).
struct BacType01Hitbox {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_bdmEntryId08;   // +0x08 (BDM table entry index)
    std::uint16_t m_hitboxFlags0a;  // +0x0a (0x1=grabbed, 0x2/0x10/0x20/0x100/0x800/0x1000=faction, 0x8=sensor, 0x80=target body, 0x2000=once)
    std::uint16_t m_damageMax12_0c; // +0x0c
    std::uint16_t m_unk0e;          // +0x0e
    std::uint16_t m_unk10;          // +0x10
    std::uint8_t m_shapeFlags12;    // +0x12 (low nibble 3..5 = box/capsule/cyl; bit 0x10 = lock-target track)
    std::uint8_t m_bdmBank13;       // +0x13 (0=CMN BDM, 1=char BDM, 2=skill BDM at Mob+0x500)
    std::uint16_t m_unk14;          // +0x14
    std::uint16_t m_boneIndex16;    // +0x16 (0=root transform, else MobBody::vf(0x240)(boneIndex))
    float m_params18[10];           // +0x18..+0x3f (position, size, min/max bounds)
};
static_assert(sizeof(BacType01Hitbox) == 0x40, "BacType01Hitbox size");

// BAC Type 0x02: Movement (0x24 bytes)
struct BacType02Movement {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint32_t m_flags08;        // +0x08 (low nibble == 8 => trigger only on BAC_TRIGGER_ENTER)
    float m_velX0c;                 // +0x0c
    float m_velY10;                 // +0x10
    float m_velZ14;                 // +0x14
    float m_accelX18;               // +0x18 (integrated by elapsed_sec * 60.0f)
    float m_accelY1c;               // +0x1c
    float m_accelZ20;               // +0x20
};
static_assert(sizeof(BacType02Movement) == 0x24, "BacType02Movement size");

// BAC Type 0x03: Invulnerability (0x0c bytes)
struct BacType03Invulnerability {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_invulnType08;    // +0x08 (passed to Mob::vf(0x270); -1 on exit)
    std::uint16_t m_invulnFlags0a;  // +0x0a
};
static_assert(sizeof(BacType03Invulnerability) == 0x0c, "BacType03Invulnerability size");

// BAC Type 0x04: TimeScale (0x0c bytes)
struct BacType04TimeScale {
    BacItemHeader m_hdr;            // +0x00..+0x07
    float m_timeScale08;            // +0x08 (negative => smooth clamp to end frame)
};
static_assert(sizeof(BacType04TimeScale) == 0x0c, "BacType04TimeScale size");

// BAC Type 0x05: Tracking (0x10 bytes)
struct BacType05Tracking {
    BacItemHeader m_hdr;            // +0x00..+0x07
    float m_rate08;                 // +0x08 -> MobAction::m_trackingRate148
    std::uint8_t m_mode0c;          // +0x0c -> MobAction::m_trackingMode14c
    std::uint8_t m_flags0d;         // +0x0d -> MobAction::m_trackingFlags150
    std::uint16_t m_pad0e;          // +0x0e
};
static_assert(sizeof(BacType05Tracking) == 0x10, "BacType05Tracking size");

// BAC Type 0x06 / 0x19: ChargeControl A/B (0x10 bytes)
struct BacType06Charge {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_mode08;         // +0x08 (1 => sets charge->flags10 |= 2)
    std::uint16_t m_param0a;        // +0x0a -> charge->param2c
    std::int16_t m_loopFrame0c;     // +0x0c -> charge->loopFrame20 (<< 16)
    std::uint16_t m_unk0e;          // +0x0e
};
static_assert(sizeof(BacType06Charge) == 0x10, "BacType06Charge size");

// BAC Type 0x07: BcmCallback / Cancel Flags (0x0c bytes)
struct BacType07BcmCallback {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint32_t m_cancelFlags08;  // +0x08 (BacCancelFlag bitmask)
};
static_assert(sizeof(BacType07BcmCallback) == 0x0c, "BacType07BcmCallback size");

// BAC Type 0x08: Effect (0x30 bytes)
struct BacType08Effect {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_bank08;          // +0x08 (1 = character, 3 = running skill, 0xa = common)
    std::uint16_t m_bone0a;         // +0x0a
    int m_skillId0c;                // +0x0c (used when the bank is no running skill)
    int m_effectId10;               // +0x10
    float m_posX14;                 // +0x14 (relative to the bone)
    float m_posY18;                 // +0x18
    float m_posZ1c;                 // +0x1c
    float m_rotX20;                 // +0x20
    float m_rotY24;                 // +0x24
    float m_rotZ28;                 // +0x28
    std::uint32_t m_flags2c;        // +0x2c (0x1 = off, 0x2 = tilted, 0x4 = at the target, 0x8 = allow on replay,
                                    //        0x10 = only when shown, 0x20 = one side of a versus picture,
                                    //        0x40 = only for the camera subject or its partner, 0x80 = only local)
};
static_assert(sizeof(BacType08Effect) == 0x30, "BacType08Effect size");

// BAC Type 0x09: Projectile / BSA Shot spawn (0x40 bytes)
struct BacType09Projectile {
    BacItemHeader m_hdr;            // +0x00..+0x07
    int m_bsaEntryId08;             // +0x08
    unsigned char m_pad0c[0x20];    // +0x0c..+0x2b
    std::int8_t m_shotBank2c;       // +0x2c (0 => notifies HUD/system sub_140179750)
    std::uint8_t m_unk2d;           // +0x2d
    std::uint8_t m_spawnFlags2e;    // +0x2e (0x1=register on skill slot, 0x4=battleMgr reg, 0x8=allow replay, 0x10=all enemies)
    std::uint8_t m_unk2f;           // +0x2f
    unsigned char m_pad30[0x04];    // +0x30..+0x33
    std::uint8_t m_maxActive34;     // +0x34 (max simultaneous active shots checked via sub_14025d620)
    unsigned char m_pad35[0x0b];    // +0x35..+0x3f
};
static_assert(sizeof(BacType09Projectile) == 0x40, "BacType09Projectile size");

// BAC Type 0x0a: Camera (0x4c bytes)
struct BacType0ACamera {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_cameraType08;   // +0x08
    unsigned char m_pad0a[0x40];    // +0x0a..+0x49 (read by the camera manager)
    std::uint16_t m_flags4a;        // +0x4a (0x1 = also for other fighters, 0x4 = pass the target, 0x1000 = has a type 0x1a item)
};
static_assert(sizeof(BacType0ACamera) == 0x4c, "BacType0ACamera size");

// BAC Type 0x0b: Sound (0x10 bytes)
struct BacType0BSound {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_kind08;         // +0x08 (which cue sheet, see MobSound::Play)
    std::uint16_t m_flags0a;        // +0x0a (0x2 = until the end of the item, 0x4 = one of several at random,
                                    //        0x20 = only while charging, 0x200 = stop all, 0x400 = stop this one)
    int m_cue0c;                    // +0x0c
};
static_assert(sizeof(BacType0BSound) == 0x10, "BacType0BSound size");

// BAC Type 0x0c: Targeting / Collision Flags (0x0c bytes)
struct BacType0CTargetColFlags {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint32_t m_flags08;        // +0x08 (0x1->Mob+0x54 bit 0x20, 0x2->bit 0x10, 0x4/0x8->sub_1402a02a0)
};
static_assert(sizeof(BacType0CTargetColFlags) == 0x0c, "BacType0CTargetColFlags size");

// BAC Type 0x0d: PartInvisibility (0x0c bytes)
struct BacType0DPartInvisibility {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_partId08;        // +0x08
    std::uint16_t m_visMode0a;      // +0x0a (0 => hide on enter & restore on reset, 1 => show)
};
static_assert(sizeof(BacType0DPartInvisibility) == 0x0c, "BacType0DPartInvisibility size");

// BAC Type 0x0e: MobStatusFlags (0x0c bytes)
struct BacType0EMobStatusFlags {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint32_t m_flags08;        // +0x08 (bits 0..4 map to Mob+0x54 bits 0x100000..0x1000000)
};
static_assert(sizeof(BacType0EMobStatusFlags) == 0x0c, "BacType0EMobStatusFlags size");

// BAC Type 0x0f: Functions (0x20 bytes)
// Dispatched across vf21 (0x1400fc860: funcType 0x02, 0x04, 0x06..0x21, 0x23..0x31, 0x35..0x3c, 0x3e..0x58+),
// vf22 (0x1401005a0), vf23 (funcType 1 -> m_flags20 |= 2), vf24 (funcType 5 -> mob+c8a70 vf40),
// vf25 (0x1401003d0), vf26 (funcType 0x4d -> loop/skip range m_loopActive128..m_loopParam13c).
struct BacType0FFunction {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_funcType08;     // +0x08
    std::uint16_t m_unk0a;          // +0x0a
    float m_param0c;                // +0x0c
    float m_param10;                // +0x10
    float m_param14;                // +0x14
    float m_param18;                // +0x18
    float m_param1c;                // +0x1c
};
static_assert(sizeof(BacType0FFunction) == 0x20, "BacType0FFunction size");

// BAC Type 0x11: ThrowHandler (0x20 bytes)
// Binds the thrown partner to a bone of the thrower and picks the follow-up action.
struct BacType11Throw {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint32_t m_flags08;        // +0x08 (0x1/0x2 = bind slot 0/1, 0x380 = follow-up action, 0x800 = release, 0x200000)
    std::uint16_t m_bone0c;         // +0x0c
    std::uint16_t m_bone0e;         // +0x0e
    std::int16_t m_actionId10;      // +0x10 (relative to the running BAC bank, negative = none)
    std::int16_t m_unk12;           // +0x12
    float m_offsetX14;              // +0x14
    float m_offsetY18;              // +0x18
    float m_offsetZ1c;              // +0x1c
};
static_assert(sizeof(BacType11Throw) == 0x20, "BacType11Throw size");

// BAC Type 0x12: Physics (0x20 bytes)
// Drives the simulated parts (hair, cloth) of the body.
struct BacType12Physics {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint8_t m_kind08;          // +0x08 (0 = disable for the duration, 1 = push, 2 = set parameters)
    std::uint8_t m_flags09;         // +0x09 (kind 2: 0x1 = passed on, 0x2 = restore, 0x4 = Mob+0x60 bit 0x40)
    std::uint16_t m_partId0a;       // +0x0a
    union {
        struct {                    // kind 1
            float m_forceX0c;       // +0x0c
            float m_forceY10;       // +0x10
            float m_forceZ14;       // +0x14
            float m_strength18;     // +0x18
        };
        std::int16_t m_params0c[4]; // +0x0c (kind 2)
    };
    std::uint32_t m_unk1c;          // +0x1c
};
static_assert(sizeof(BacType12Physics) == 0x20, "BacType12Physics size");

// BAC Type 0x13: AuraEffect (0x10 bytes)
struct BacType13AuraEffect {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_auraType08;     // +0x08
    std::uint16_t m_flags0a;        // +0x0a (bit 0x8 = allow on replay)
    std::uint32_t m_unk0c;          // +0x0c
};
static_assert(sizeof(BacType13AuraEffect) == 0x10, "BacType13AuraEffect size");

// BAC Type 0x14: HomingMovement (0x30 bytes)
struct BacType14HomingMovement {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_homingType08;   // +0x08
    std::uint16_t m_flags0a;        // +0x0a (bit 0x2 = continuous, stops on Exit via sub_1400d55c0)
    float m_speed0c;                // +0x0c
    int m_unk10;                    // +0x10
    float m_offsetX14;              // +0x14
    float m_offsetY18;              // +0x18
    float m_offsetZ1c;              // +0x1c
    int m_unk20;                    // +0x20
    int m_unk24;                    // +0x24
    unsigned char m_pad28[0x08];    // +0x28..+0x2f
};
static_assert(sizeof(BacType14HomingMovement) == 0x30, "BacType14HomingMovement size");

// BAC Type 0x15: EyeMovement / FaceAnim (0x20 bytes)
struct BacType15EyeMovement {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint16_t m_faceType08;     // +0x08
    std::uint16_t m_flags0a;        // +0x0a (bit 0x1 = allow on replay)
    std::uint16_t m_arg0c;          // +0x0c
    std::uint16_t m_arg0e;          // +0x0e
    int m_arg10;                    // +0x10
    int m_arg14;                    // +0x14
    float m_arg18;                  // +0x18
    float m_arg1c;                  // +0x1c
};
static_assert(sizeof(BacType15EyeMovement) == 0x20, "BacType15EyeMovement size");

// BAC Type 0x16: moves the fighter to a point of the stage or to the target (0x30 bytes)
struct BacType16MoveTo {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_target08;        // +0x08 (0 = named point in the GBB mode, 1 = target, 2 = nearest object with a matching name)
    std::int16_t m_mode0a;          // +0x0a (0 = by steps, 1 = arrive at the end of the item)
    float m_step0c;                 // +0x0c (mode 0)
    char m_name10[0x20];            // +0x10
};
static_assert(sizeof(BacType16MoveTo) == 0x30, "BacType16MoveTo size");

// BAC Type 0x18: hands of two fighters in a combination skill (0x38 bytes)
struct BacType18DualSkill {
    struct Side {
        std::uint16_t m_bone00;
        std::int16_t m_kind02;      // 0 = off, 1..3
        std::uint16_t m_unk04;
        std::uint16_t m_pad06;
        float m_offsetX08;
        float m_offsetY0c;
        float m_offsetZ10;
    };
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::uint32_t m_flags08;        // +0x08 (0x1/0x2 = side, 0x4, 0x8, 0x200, 0x400, 0x30000)
    Side m_sides0c[2];              // +0x0c
    std::int16_t m_unk34;           // +0x34
    std::int16_t m_unk36;           // +0x36
};
static_assert(sizeof(BacType18DualSkill) == 0x38, "BacType18DualSkill size");

// BAC Type 0x1a: goes with a camera item of the same start time (0x50 bytes)
struct BacType1ACameraExtra {
    BacItemHeader m_hdr;            // +0x00..+0x07
    unsigned char m_pad08[0x48];    // +0x08..+0x4f
};
static_assert(sizeof(BacType1ACameraExtra) == 0x50, "BacType1ACameraExtra size");

// BAC Type 0x1b: stops the effect and the shots of a skill (0x18 bytes)
struct BacType1BStopEffect {
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_id08;            // +0x08
    std::int16_t m_bank0a;          // +0x0a
    std::int16_t m_effectId0c;      // +0x0c
    std::uint16_t m_frames0e;       // +0x0e
    std::uint32_t m_flags10;        // +0x10 (0x1 = with the options 0x4, 0x8, 0x10)
    std::uint32_t m_unk14;          // +0x14
};
static_assert(sizeof(BacType1BStopEffect) == 0x18, "BacType1BStopEffect size");

// BAC Type 0x1d: four numbers of a material of the body (0x3c bytes)
struct BacType1DMaterial {
    struct Value {
        float m_values[4];
    };
    BacItemHeader m_hdr;            // +0x00..+0x07
    std::int16_t m_unk08;           // +0x08 (-1 = nothing)
    std::int16_t m_unk0a;           // +0x0a (-1 = nothing)
    std::int16_t m_unk0c;           // +0x0c (-1 = nothing)
    std::int16_t m_pad0e;           // +0x0e
    Value m_from10;                 // +0x10
    Value m_to20;                   // +0x20
    unsigned char m_pad30[0x0c];    // +0x30..+0x3b
};
static_assert(sizeof(BacType1DMaterial) == 0x3c, "BacType1DMaterial size");

// BAC Type 0x1f: registered with the fighter while it runs (0x40 bytes)
struct BacType1F {
    BacItemHeader m_hdr;            // +0x00..+0x07
    unsigned char m_pad08[0x38];    // +0x08..+0x3f
};
static_assert(sizeof(BacType1F) == 0x40, "BacType1F size");

// BAC Type 0x1e: MobParam (0x30 bytes)
struct BacType1EMobParam {
    BacItemHeader m_hdr;            // +0x00..+0x07
    float m_value08;                // +0x08
    unsigned char m_pad0c[0x24];    // +0x0c..+0x2f
};
static_assert(sizeof(BacType1EMobParam) == 0x30, "BacType1EMobParam size");

// One cancel window of the running action, in whole frames: [start, end).
struct CancelRange {
    int m_start;
    int m_end;
};
typedef std::vector<CancelRange> CancelRangeVector;

// ============================================================================
// XG::Game::Battle::MobAction (vtable 0x140f6d148, 43 virtual slots, 0x3f0 B)
// Embedded at Mob + 0x11d0; base class of ShenronAction (0x408 B).
// Non-virtual destructor at 0x1400edbe0.
// ============================================================================
class MobAction {
public:
    MobAction();   // 0x1400ed660
    ~MobAction();  // 0x1400edbe0

    // 43 virtual slots [0]..[42] (vtable 0x140f6d148):
    virtual void vf00();                                   // [0]  0x1400eecd0 SyncBodyToEndFrame
    virtual int vf01();                                    // [1]  0x1400f4ba0 GetStartFrame
    virtual int vf02();                                    // [2]  0x1400f4ad0 GetEndFrame
    virtual void vf03(void (MobAction::*method)());        // [3]  0x1400f6c20 InvokeTypeHandler
    virtual void vf04();                                   // [4]  0x1400fa6d0 Type 0x00 Animation
    virtual void vf05();                                   // [5]  0x1400f7110 Type 0x01 Hitbox
    virtual void vf06();                                   // [6]  0x1400faad0 Type 0x02 Movement
    virtual void vf07(const BacType02Movement* mv, int dt);// [7]  0x1400f5a20 ApplyMovementToMob
    virtual void vf08();                                   // [8]  0x1400fa070 Type 0x03 Invulnerability
    virtual void vf09();                                   // [9]  0x1400faa30 Type 0x04 TimeScale
    virtual void vf10();                                   // [10] 0x1400f9ed0 Type 0x05 Tracking
    virtual void vf11();                                   // [11] 0x1400f8930 Type 0x06 ChargeControl A
    virtual void vf12();                                   // [12] 0x1400f8130 Type 0x07 BcmCallback / CancelFlags
    virtual void vf13();                                   // [13] 0x1400f9110 Type 0x08 Effect
    virtual void vf14();                                   // [14] 0x1400fbcb0 Type 0x10 PostEffect
    virtual void vf15();                                   // [15] 0x1400fc290 Type 0x09 Projectile / BSA Shot
    virtual void vf16();                                   // [16] 0x1400f7d50 Type 0x0a Camera
    virtual void vf17();                                   // [17] 0x1400fc500 Type 0x0b Sound
    virtual void vf18();                                   // [18] 0x1400fb990 Type 0x0e MobStatusFlags
    virtual void vf19();                                   // [19] 0x1400f9d30 Type 0x0c Targeting/ColFlags
    virtual void vf20();                                   // [20] 0x1400fbb30 Type 0x0d PartInvisibility
    virtual void vf21();                                   // [21] 0x1400fc860 Type 0x0f Functions (main switch)
    virtual void vf22();                                   // [22] 0x1401005a0 Type 0x0f sub-pass
    virtual void vf23();                                   // [23] 0x1401007a0 Type 0x0f funcType 1 flag
    virtual void vf24();                                   // [24] 0x140100880 Type 0x0f funcType 5 callback
    virtual void vf25();                                   // [25] 0x1401003d0 Type 0x0f sub-pass
    virtual void vf26();                                   // [26] 0x140100260 Type 0x0f funcType 0x4d loop/skip
    virtual void vf27();                                   // [27] 0x1400fa170 Type 0x11 ThrowHandler
    virtual void vf28();                                   // [28] 0x1400fbfd0 Type 0x12 Physics
    virtual void vf29();                                   // [29] 0x1400f7b40 Type 0x13 AuraEffect
    virtual void vf30();                                   // [30] 0x1400f8a40 Type 0x14 HomingMovement
    virtual void vf31();                                   // [31] 0x1400f9920 Type 0x15 EyeMovement
    virtual void vf32();                                   // [32] 0x1400fae20 Type 0x16 SpecialEffect
    virtual void vf33();                                   // [33] 0x140100b70 Type 0x17 TransparencyEffect2
    virtual void vf34();                                   // [34] 0x1400f8c10 Type 0x18 DualSkillHandler
    virtual void vf35();                                   // [35] 0x1400f8820 Type 0x19 ChargeControl B
    virtual void vf36();                                   // [36] 0x1400f9a60 Type 0x1b
    virtual void vf37();                                   // [37] 0x140100980 Type 0x1c
    virtual void vf38();                                   // [38] 0x1400fa420 Type 0x1d
    virtual void vf39();                                   // [39] 0x1400f7c40 Type 0x1e MobParam
    virtual void vf40();                                   // [40] 0x1400f8f40 Type 0x1f
    virtual void* vf41();                                  // [41] 0x1400f4de0 GetMobBody (const/non-const)
    virtual void* vf42();                                  // [42] 0x1400f4de0 GetMobBody

    // Core lifecycle & action start
    void InitBacSlotTable();                               // 0x1400f5600
    void Reset();                                          // 0x1400f5c00 (nt_awoken_skills_1400F5C00)
    void Clear();                                          // 0x1400ef7e0 (tail jump to Reset)
    void StartAction(int actionId);                        // 0x1400f3da0 (SkillCommand)
    void StartActionThunk(int actionId);                   // 0x1400f41c0 (tail jump to StartAction)

    // Frame / timeline helpers
    int GetFrameAfter(int step, int frame, float* rate) const;  // 0x1400eea90 (GUESS: name)
    int ComputeLocalAnimFrame(int fixedFrame) const;       // 0x1400ee4c0
    int GetCurrentLocalAnimFrame() const;                  // 0x1400ee500
    void AdvanceFrameVoid(float dt);                       // 0x1400ef800
    int AdvanceFrame(float dt);                            // 0x1400f6b10
    void PreviewMovementAtOffset(int fixedOffset);         // 0x1400ef900
    int IsReplayActive() const;                            // 0x1400f59f0
    int IsCurrentAnimFinished();                           // 0x1400ef230
    int IsOnLastAnim() const;                              // 0x1400ef2a0
    int HasActiveAnimEntry();                              // 0x1400ef2c0

    // BAC slot & action table queries
    BacFile* ResolveBacFile(int actionId, int* outLocalIdx) const;  // 0x1400ee540
    int HasActionEntry(int actionId) const;                         // 0x1400ef470
    int HasType0EFlag2(int actionId) const;                         // 0x1400eeff0
    int HasType0FFunc0C(int actionId) const;                        // 0x1400ef0f0
    int GetCurrentBacBaseId() const;                                // 0x1400ee930
    int GetCurrentBacSlotIndex() const;                             // 0x1400ee980
    int GetActiveSkillSlot() const;                                 // 0x1400ee9b0 (nt_xenokit_audio_library_1400EE9B0)
    void* GetActiveSkillData() const;                               // 0x1400eea10 (nt_awoken_skills_1400EEA10)
    int ResolveEanBank(int eanType);                                // 0x1400ee830
    int GetActionTableId(int baseIdx, int offset) const;            // 0x1400eeb80
    int GetActionGroupOffset() const;                               // 0x1400eebc0
    int GetActionChangeCount() const;                               // 0x1400eeca0 (shared_vfunc_1400EECA0)
    int GetSkillSlotBaseId(int skillSlot) const;                    // 0x1400eecb0
    int IsActionAnimFinished(int tableIndex);                       // 0x1400ee620
    int IsCurrentActionInTable(int tableIndex) const;               // 0x1400ef1f0
    int HasLockTargetEntry(int hitboxIdx) const;                    // 0x1400ef3b0
    void SetUnk3A8(int val);                                        // 0x1400ef7f0
    void SaveMobPosAndDir();                                        // 0x1400f64d0

    // Type 0x01 helpers
    void BuildHitShape(const BacType01Hitbox* item, const Eva::EmMatrix* matrix, HitShape* out,
                       int ignoreCostumeScale);                     // 0x1400f6510
    static int GetOrAllocHitId(std::map<int, int>& ids, int key);   // 0x1400f4df0
    static void OnHitboxHit(void* self, const HitResultEntry* hit); // 0x1400f5be0
    __forceinline void SetLockTargetSlot(int hitboxIdx, std::int16_t slot);
    __forceinline std::int16_t GetLockTargetSlot(int hitboxIdx);

    // BAC entry timing + condition-flag evaluator (called by vf04..vf40)
    int CheckBacEntryCondition(int prevFrame, int curFrame, const BacItemHeader* item, int endFrame);  // 0x1400ee660

    // Type 0x04: the speed of the running action between two frames
    float ComputeTimeScale(int prevFrame, int curFrame);           // 0x1400f5110 (GUESS: name)
    void UpdateTracking();                                         // 0x1400f6c90 (GUESS: name)

    // Cancel-window query API (queried by Command / BCM cancel tree)
    CancelRangeVector* GetCancelWindowList(unsigned int flagBit);   // 0x1400f4c90
    int GetCancelWindowCount(unsigned int flagBit);                 // 0x1400f4db0
    const BacEntry* FindSlotEntry(int actionId, BacFile** out) const;  // inline in the two functions with a type flag
    const BacEntry* FindEntry(int actionId, BacFile** out) const;   // inline in StartAction
    const BacType00Animation* FindFirstAnimation();                 // inline in StartAction
    const BacType00Animation* FindLastAnimation();                  // inline in StartAction
    int IsInCancelWindow(unsigned int flagBit, int frame);          // 0x1400f5730

    // Data members (alignof == 16 from EmVector, so m_mob10 starts at +0x10; total size 0x3f0 bytes)
    Mob* m_mob10;                                          // +0x010
    void* m_hitManager18;                                  // +0x018
    std::uint32_t m_flags20;                               // +0x020 (bit 0=replay, bit 1=Type0F fn1, bit 2=anim updated)
    std::uint32_t m_pad24;                                 // +0x024
    BacFile* m_bacSlots28[15];                             // +0x028..+0x09f (0=CMN, 1=char, 2=char2, 5..13=9 skills)
    BacFile* m_overrideBacA0;                              // +0x0a0
    int m_overrideBacBaseIdA8;                             // +0x0a8
    std::uint32_t m_padAC;                                 // +0x0ac
    BacFile* m_curBacFileB0;                               // +0x0b0
    int m_actionIdB8;                                      // +0x0b8 (Mob + 0x1288)
    int m_prevActionIdBC;                                  // +0x0bc
    const BacEntry* m_curBacEntryC0;                       // +0x0c0
    int m_actionChangeCountC8;                             // +0x0c8
    int m_prevFrameCC;                                     // +0x0cc (16.16 fixed-point)
    int m_frameD0;                                         // +0x0d0 (16.16 fixed-point, -1 => use m_fallbackFrameF0)
    int m_curAnimStartD4;                                  // +0x0d4
    const BacType00Animation* m_curAnimD8;                 // +0x0d8
    const BacType00Animation* m_firstAnimE0;               // +0x0e0
    const BacType00Animation* m_lastAnimE8;                // +0x0e8
    int m_fallbackFrameF0;                                 // +0x0f0 (16.16 fixed-point)
    int m_endFrameF4;                                      // +0x0f4 (16.16 fixed-point)
    float m_speedF8;                                       // +0x0f8
    float m_blendTimeFC;                                   // +0x0fc
    int m_replayCount100;                                  // +0x100
    int m_replayStart104;                                  // +0x104
    int m_replayFrame108;                                  // +0x108
    int m_unk10c;                                          // +0x10c
    int m_unk110;                                          // +0x110
    int m_unk114;                                          // +0x114
    int m_unk118;                                          // +0x118
    int m_unk11c;                                          // +0x11c
    int m_unk120;                                          // +0x120
    int m_unk124;                                          // +0x124
    int m_loopActive128;                                   // +0x128 (Type 0x0f funcType 0x4d)
    int m_loopStart12c;                                    // +0x12c
    int m_loopEnd130;                                      // +0x130
    int m_loopCursor134;                                   // +0x134
    int m_loopMode138;                                     // +0x138
    int m_loopParam13c[3];                                 // +0x13c..+0x147
    float m_trackingRate148;                               // +0x148 (Type 0x05)
    int m_trackingMode14c;                                 // +0x14c
    std::uint32_t m_trackingFlags150;                      // +0x150
    unsigned char m_pad154[0x0c];                          // +0x154..+0x15f
    Eva::EmVector m_savedPos160;                           // +0x160
    Eva::EmVector m_savedDir170;                           // +0x170
    CancelRangeVector m_cancelWindows180[20];              // +0x180..+0x35f (Type 0x07 cancel ranges)
    std::uint32_t m_animExtraFlags360;                     // +0x360
    int m_activeSkillSlot364;                              // +0x364 (0..8 or -1)
    std::vector<int> m_hitboxHitCounts368;                        // +0x368..+0x37f
    float m_unk380;                                        // +0x380
    std::uint32_t m_pad384;                                // +0x384
    std::map<int, int> m_hitboxIdMap388;                            // +0x388..+0x397
    std::map<int, int> m_sensorIdMap398;                            // +0x398..+0x3a7
    int m_unk3a8;                                          // +0x3a8
    std::uint32_t m_pad3ac;                                // +0x3ac
    void* m_unk3b0;                                        // +0x3b0
    void* m_unk3b8;                                        // +0x3b8
    int m_unk3c0;                                          // +0x3c0 (1 = no sounds, 2 = no sounds of the kinds 1, 3, 11, 12)
    float m_overrideBlendTime3c4;                          // +0x3c4
    float m_deltaTime3c8;                                  // +0x3c8
    std::uint32_t m_pad3cc;                                // +0x3cc
    std::map<int, int> m_timeScaleMap3d0;                           // +0x3d0..+0x3df
    std::map<int, std::int16_t> m_lockTargetMap3e0;                          // +0x3e0..+0x3ef
};

static_assert(offsetof(MobAction, m_mob10) == 0x010, "MobAction::m_mob10");
static_assert(offsetof(MobAction, m_bacSlots28) == 0x028, "MobAction::m_bacSlots28");
static_assert(offsetof(MobAction, m_actionIdB8) == 0x0b8, "MobAction::m_actionIdB8");
static_assert(offsetof(MobAction, m_frameD0) == 0x0d0, "MobAction::m_frameD0");
static_assert(offsetof(MobAction, m_savedPos160) == 0x160, "MobAction::m_savedPos160");
static_assert(offsetof(MobAction, m_cancelWindows180) == 0x180, "MobAction::m_cancelWindows180");
static_assert(offsetof(MobAction, m_hitboxHitCounts368) == 0x368, "MobAction::m_hitboxHitCounts368");
static_assert(offsetof(MobAction, m_hitboxIdMap388) == 0x388, "MobAction::m_hitboxIdMap388");
static_assert(offsetof(MobAction, m_timeScaleMap3d0) == 0x3d0, "MobAction::m_timeScaleMap3d0");
static_assert(offsetof(MobAction, m_lockTargetMap3e0) == 0x3e0, "MobAction::m_lockTargetMap3e0");
static_assert(sizeof(MobAction) == 0x3f0, "MobAction size");

// Helper for global action-aux pointer array at 0x141587a58 (0x1400f55d0).
void* GetGlobalActionAux(int index);

}  // namespace Battle
}  // namespace Game
}  // namespace XG
