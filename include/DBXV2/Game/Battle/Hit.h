#pragma once
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/NeHit.h"
#include "XG/Heap.h"
#include "XG/MapHelper.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// ---------------------------------------------------------------------------
// BDM (Battle Damage) binary format - recovered from Hit::UnpackNetHitData
// (0x140148340), Hit::CheckBdmNot22 (0x140149120), Hit::ResolveHitOverlap
// (0x140149390), and Mob::vf73 (0x1400d0f70).
//
// Each BDM file contains a header followed by `m_entryCount` entries of stride
// 0x504 bytes (`int32_t m_id` + 10 `BdmSubEntry` records of 0x80 bytes each).
// The 10 sub-entries correspond to defender hit states (standing, airborne,
// guard, ground-bounce, etc.; selected by `Mob::vf74`).
// ---------------------------------------------------------------------------
struct BdmSubEntry {
    uint16_t m_damageType00;      // +0x00 (0x16 = special/cinematic type handled in CheckBdmNot22)
    uint16_t m_damageSecondary02; // +0x02
    uint16_t m_damageAmount04;    // +0x04
    uint16_t m_damageSpecial06;   // +0x06
    uint8_t m_pad08[0x5c];        // +0x08..+0x63
    uint32_t m_flags64;           // +0x64 (bit 27 forwarded to Mob::vf74)
    uint8_t m_pad68[0x18];        // +0x68..+0x7f
};
static_assert(sizeof(BdmSubEntry) == 0x80, "BDM sub-entry stride");

struct BdmEntry {
    int32_t m_id00;               // +0x00 BDM entry ID (matched by linear scan)
    BdmSubEntry m_subEntries[10]; // +0x04 10 hit-state sub-entries (0x500 bytes)
};
static_assert(sizeof(BdmEntry) == 0x504, "BDM entry stride");

struct BdmFile {
    uint32_t m_magic00;            // +0x00 "#BDM"
    uint16_t m_endian04;           // +0x04
    uint16_t m_headerSize06;       // +0x06
    int32_t m_entryCount08;        // +0x08
    uint32_t m_entryTableOffset0c; // +0x0c (must be >= 0x10)

    const BdmEntry* GetEntries() const {
        if (m_entryCount08 <= 0 || m_entryTableOffset0c < 0x10) {
            return nullptr;
        }
        return reinterpret_cast<const BdmEntry*>(
            reinterpret_cast<const uint8_t*>(this) + m_entryTableOffset0c);
    }

    const BdmEntry* FindEntry(int entryId) const {
        const BdmEntry* entries = GetEntries();
        if (!entries) {
            return nullptr;
        }
        for (int i = 0; i < m_entryCount08; ++i) {
            if (entries[i].m_id00 == entryId) {
                return &entries[i];
            }
        }
        return nullptr;
    }
};

// ---------------------------------------------------------------------------
// BSA (Battle Shot Action) binary format - recovered from
// Hit::UnpackNetHitData (0x140148340).
//
// `BsaFile` indexes `BsaEntry` records via a uint32 offset table at
// `+0x14`. Each `BsaEntry` owns a table of 0x10-byte `BsaSection` descriptors
// (`m_type == 3` is the projectile collision/hitbox table, stride 0x40 bytes).
// ---------------------------------------------------------------------------
struct BsaHitboxItem {
    uint8_t m_raw[0x40];
};
static_assert(sizeof(BsaHitboxItem) == 0x40, "BSA type-3 item stride");

struct BsaSection {
    uint8_t m_type00;          // +0x00 (3 = hitbox/collision section)
    uint8_t m_pad01[0x05];     // +0x01
    uint16_t m_itemCount06;    // +0x06
    uint32_t m_pad08;          // +0x08
    uint32_t m_itemOffset0c;   // +0x0c (relative to this BsaSection)
};
static_assert(sizeof(BsaSection) == 0x10, "BSA section descriptor size");

struct BsaEntry {
    uint8_t m_pad00[0x22];
    uint16_t m_sectionCount22;   // +0x22
    uint32_t m_sectionOffset24;  // +0x24 (relative to this BsaEntry)
};

struct BsaFile {
    uint8_t m_pad00[0x12];
    uint16_t m_entryCount12;        // +0x12
    uint32_t m_entryTableOffset14;  // +0x14 (uint32_t offsets relative to BsaFile)
};

// ---------------------------------------------------------------------------
// Collision layers (0x20..0x37; 0x39 = inactive/none) and result categories.
//
// Faction parity is determined by `BattleManager::IsPlayerTeam(mob->m_index44)`
// (0x140156450):
//   Category 0 (main combat):
//     0x20 / 0x22 : melee attack (player / enemy)
//     0x21 / 0x23 : shot/projectile attack (player / enemy)
//     0x34 / 0x35 : auxiliary combat layer pair
//   Category 1 (guard / counter / clash):
//     0x26 / 0x28 : guard/counter melee pair
//     0x27 / 0x29 : guard/counter shot pair
//   Category 2 (special / friendly / grab / environmental):
//     0x2a/0x2b, 0x2c/0x2d, 0x2e/0x2f, 0x30/0x31, 0x32/0x33, 0x36/0x37
//
// What a shot sees (BsaRunner::HandleHit and HandleClash; the flag is the one of
// the hitbox of the action, see MobAction): 0x21/0x23 the body of a fighter,
// 0x26/0x28 the volume of another shot, 0x27/0x29 its own body,
// 0x2a/0x2b (0x100) ends it, 0x2c/0x2d (0x10) absorbs it for ki, 0x2e/0x2f (0x20)
// throws it off its way, 0x30/0x31 (0x800) sends it back, 0x32/0x33 (0x1000)
// catches it.
// ---------------------------------------------------------------------------
enum HitLayer {
    HIT_LAYER_ATTACK_PLAYER       = 0x20,
    HIT_LAYER_SHOT_PLAYER         = 0x21,
    HIT_LAYER_ATTACK_ENEMY        = 0x22,
    HIT_LAYER_SHOT_ENEMY          = 0x23,
    HIT_LAYER_GUARD_PLAYER        = 0x26,
    HIT_LAYER_GUARD_SHOT_PLAYER   = 0x27,
    HIT_LAYER_GUARD_ENEMY         = 0x28,
    HIT_LAYER_GUARD_SHOT_ENEMY    = 0x29,
    HIT_LAYER_SPECIAL_2A          = 0x2a,
    HIT_LAYER_SPECIAL_2B          = 0x2b,
    HIT_LAYER_SPECIAL_2C          = 0x2c,
    HIT_LAYER_SPECIAL_2D          = 0x2d,
    HIT_LAYER_SPECIAL_2E          = 0x2e,
    HIT_LAYER_SPECIAL_2F          = 0x2f,
    HIT_LAYER_SPECIAL_30          = 0x30,
    HIT_LAYER_SPECIAL_31          = 0x31,
    HIT_LAYER_SPECIAL_32          = 0x32,
    HIT_LAYER_SPECIAL_33          = 0x33,
    HIT_LAYER_AUX_34              = 0x34,
    HIT_LAYER_AUX_35              = 0x35,
    HIT_LAYER_SPECIAL_36          = 0x36,
    HIT_LAYER_SPECIAL_37          = 0x37,
    HIT_LAYER_NONE                = 0x39
};

enum BdmBank {
    BDM_BANK_CMN   = 0,  // Mob +0x4f0
    BDM_BANK_CHARA = 1,  // Mob +0x4f8
    BDM_BANK_SKILL = 2,  // Mob +0x500[skillSlot] (0..8)
    BDM_BANK_SHOT  = 3   // Shot::Manager::GetShot(shotOwner, shotIdx)->+0x50->vf04()
};

// Four floats, aligned like Eva::EmVector but copied as integers.
struct __declspec(align(16)) HitVec4 {
    HitVec4() {}
    HitVec4& operator=(const Eva::EmVector& v) {
        return *this = reinterpret_cast<const HitVec4&>(v);
    }
    float x, y, z, w;
};
static_assert(sizeof(HitVec4) == 0x10, "HitVec4 size");

// 0x70-byte geometric primitive shared by HitSensorVolume and HitAttackVolume.
// m_type00: 0 = sphere (center + radius), 1 = capsule (endpoint A + radius +
// axis B-A + vW), 2 = OBB (center + half-extents + 3x3 basis).
struct HitShape {
    HitShape() {}

    int m_type00;          // +0x00 (0 = sphere, 1 = capsule, 2 = box)
    int m_pad04;           // +0x04
    int m_pad08;           // +0x08
    int m_pad0c;           // +0x0c
    HitVec4 m_pos10;       // +0x10 center (sphere/box) or endpoint A (capsule)
    HitVec4 m_size20;      // +0x20 radius (x) or half-extents (xyz)
    HitVec4 m_axisX30;     // +0x30 capsule segment (B-A) or OBB axis X
    HitVec4 m_axisY40;     // +0x40 EmMathConst::vW (capsule) or OBB axis Y
    HitVec4 m_axisZ50;     // +0x50 OBB axis Z
    HitVec4 m_origin60;    // +0x60 EmMathConst::vW (OBB)
};
static_assert(sizeof(HitShape) == 0x70, "HitShape size");

struct HitResultEntry;

// 0xa0-byte hurtbox / sensor volume registered per frame (max 256 in Hit).
struct HitSensorVolume {
    HitSensorVolume() {  // 0x140145600
        std::memset(&m_shape00, 0, sizeof(m_shape00));
        m_callback80 = nullptr;
        m_callbackUserData88 = nullptr;
        m_mob78 = nullptr;
        m_unk90 = 0;
        m_hitId70 = -1;
    }
    explicit HitSensorVolume(const HitShape& shape)
        : m_shape00(shape), m_hitId70(-1), m_mob78(nullptr), m_callback80(nullptr), m_callbackUserData88(nullptr), m_unk90(0) {}
    ~HitSensorVolume() {}

    HitShape m_shape00;             // +0x00..+0x6f
    unsigned int m_hitId70;         // +0x70 (-1 when inactive)
    int m_pad74;                    // +0x74
    Mob* m_mob78;                   // +0x78 owning defender mob
    void (*m_callback80)(void*, const HitResultEntry*);  // +0x80
    void* m_callbackUserData88;     // +0x88
    int m_unk90;                    // +0x90
    int m_pad94;                    // +0x94
    int m_pad98;                    // +0x98
    int m_pad9c;                    // +0x9c
};
static_assert(sizeof(HitSensorVolume) == 0xa0, "HitSensorVolume size");

// What changed in the volume of a body that already exists (HitAttackVolume +0xd4).
enum HitAttackUpdate {
    HIT_ATTACK_NEW_SHAPE = 1,
    HIT_ATTACK_NEW_LAYER = 2,
    HIT_ATTACK_NEW_OWNER = 4,
};

// 0xe0-byte hitbox / attack volume registered per frame (max 256 in Hit).
struct HitAttackVolume {
    HitAttackVolume() : m_callbackUserData88(nullptr) {  // 0x140145800
        std::memset(this, 0, sizeof(*this));
        m_priority70 = -1;
        m_hitId74 = -1;
        m_layer78 = HIT_LAYER_NONE;
        m_bcmEntryIndexA0 = -1;
        m_skillSlotA4 = -1;
        m_unkD8 = -1;
        m_targetMobSlotDA = -1;
        m_isShotDC = 0;
        m_shotOwnerB8 = -1;
        m_shotIndexBC = -1;
        m_unkD0 = 0xffff;
    }
    explicit HitAttackVolume(const HitShape& shape)
        : m_shape00(shape), m_priority70(-1), m_hitId74(-1), m_layer78(HIT_LAYER_NONE), m_ownerMobSlot7c(0),
          m_onHitCallback80(nullptr), m_callbackUserData88(nullptr), m_userPtr90(nullptr), m_bdmBank98(0),
          m_bdmEntryId9c(-1), m_bcmEntryIndexA0(-1), m_skillSlotA4(-1), m_damageScaleA8(0.0f), m_unkAC(0), m_unkAE(0),
          m_unkB0(0), m_unkB2(0), m_hitFlagsB4(0), m_shotOwnerB8(-1), m_shotIndexBC(-1), m_bsaEntryIndexC0(0),
          m_bsaHitboxIndexC4(0), m_unkC8(0), m_unkCC(0), m_unkCE(0), m_unkD0(0xffff), m_padD2(0), m_padD4(0),
          m_padD6(0), m_unkD8(-1), m_targetMobSlotDA(-1), m_isShotDC(0) {}
    ~HitAttackVolume() {}
    uint32_t GetUpdates() const { return reinterpret_cast<const uint32_t&>(m_padD4); }

    HitShape m_shape00;             // +0x00..+0x6f
    int m_priority70;               // +0x70 (-1 default; higher overwrites in QueueHitResult)
    int m_hitId74;                  // +0x74 (-1 default)
    int m_layer78;                  // +0x78 HitLayer (0x39 = HIT_LAYER_NONE)
    int m_ownerMobSlot7c;           // +0x7c Mob::m_index44
    void (*m_onHitCallback80)(void*, const HitResultEntry*);  // +0x80
    void* m_callbackUserData88;     // +0x88
    void* m_userPtr90;              // +0x90 (copied to HitResultEntry +0x58/+0x60)
    int m_bdmBank98;                // +0x98 BdmBank (0=CMN, 1=Chara, 2=Skill, 3=Shot)
    int m_bdmEntryId9c;             // +0x9c BDM entry ID
    int m_bcmEntryIndexA0;          // +0xa0 (-1 default; filled from Command in AddAttack)
    int m_skillSlotA4;              // +0xa4 (-1 default; filled from Command in AddAttack)
    float m_damageScaleA8;          // +0xa8 (filled from attacker->vf28() in AddAttack)
    uint16_t m_unkAC;               // +0xac
    uint16_t m_unkAE;               // +0xae
    uint16_t m_unkB0;               // +0xb0
    uint16_t m_unkB2;               // +0xb2 strength against shots (action), 1 for a deflected shot
    uint32_t m_hitFlagsB4;          // +0xb4 (bit 14: special 0x2a/0x28 flag; bit 15: self-hit only; bit 18: allow self-hit)
    int m_shotOwnerB8;              // +0xb8 (-1 default; BSA shot owner slot)
    int m_shotIndexBC;              // +0xbc (-1 default; BSA shot index)
    int m_bsaEntryIndexC0;          // +0xc0 BSA entry index
    int m_bsaHitboxIndexC4;         // +0xc4 BSA type-3 hitbox index
    int m_unkC8;                    // +0xc8
    uint16_t m_unkCC;               // +0xcc
    uint16_t m_unkCE;               // +0xce
    uint16_t m_unkD0;               // +0xd0 (0xffff in ctor)
    uint16_t m_padD2;               // +0xd2
    uint16_t m_padD4;               // +0xd4, with the next one HitAttackUpdate flags, see GetUpdates
    uint16_t m_padD6;               // +0xd6
    int16_t m_unkD8;                // +0xd8 (-1 default)
    int16_t m_targetMobSlotDA;      // +0xda (-1 = any target, 0xe = invalid/none, >=0 = restricted to slot)
    int m_isShotDC;                 // +0xdc (1 = projectile/shot origin check)
};
static_assert(sizeof(HitAttackVolume) == 0xe0, "HitAttackVolume size");

// 0xe0-byte resolved hit event queued in Hit::m_results[3][256] and consumed
// by Mob::vf73 (0x1400d0f70). Matches MobHitRecord layout in Mob.h.
struct HitResultEntry {
    Eva::EmVector m_hitPos00;       // +0x00 world contact point (xyz packed as fp16 in HitData +0x08..+0x0c)
    Eva::EmVector m_hitDir10;       // +0x10 normalized impact direction (xyz packed as fp16 in HitData +0x0e..+0x12)
    Eva::EmVector m_attackPos20;    // +0x20 attack origin (xyz packed as fp16 in HitData +0x46..+0x4a)
    int m_priority30;               // +0x30 (HitData int16 +0x14)
    int m_defenderLayer34;          // +0x34 HitLayer of hurtbox (HitData uint8 +0x16)
    int m_attackerLayer38;          // +0x38 HitLayer of hitbox (HitData uint8 +0x17)
    int m_pad3c;                    // +0x3c
    Mob* m_defender40;              // +0x40 defender Mob* (HitData uint8 +0x18 = slot)
    Mob* m_attacker48;              // +0x48 attacker Mob* (HitData uint8 +0x19 = slot)
    int m_hitId50;                  // +0x50 unique hit ID (dedup key with m_defender40)
    int m_pad54;                    // +0x54
    void* m_defenderUserPtr58;      // +0x58
    void* m_attackerUserPtr60;      // +0x60 (for BSA shots, points to BsaHitboxItem)
    const BdmFile* m_bdmFile68;     // +0x68 resolved BDM file
    const BdmEntry* m_bdmEntry70;   // +0x70 resolved BDM entry (0x504B)
    const BcmEntry* m_bcmEntry78;   // +0x78 resolved attacker BCM entry (0x70B)
    int m_skillSlot80;              // +0x80 skill slot (HitData int16 +0x20)
    float m_damageScale84;          // +0x84 attacker damage scale (HitData fp16 +0x22)
    uint16_t m_unk88;               // +0x88 (HitData uint16 +0x24)
    uint16_t m_unk8a;               // +0x8a (HitData uint16 +0x26)
    uint16_t m_unk8c;               // +0x8c (HitData uint16 +0x28)
    uint16_t m_unk8e;               // +0x8e m_unkB2 of the attacker (HitData uint16 +0x2a)
    uint32_t m_hitFlags90;          // +0x90 (HitData uint32 +0x2c)
    int m_isGuardSpecial94;         // +0x94 (1 when defenderLayer==0x2a && attackerLayer==0x28)
    int m_isGuardFlag98;            // +0x98 (1 when defender hitFlags bit 14 set)
    int m_bdmBank9c;                // +0x9c BdmBank (HitData int16 +0x1a)
    int m_bdmEntryIdA0;             // +0xa0 BDM entry ID (HitData int16 +0x1c)
    int m_bcmEntryIndexA4;          // +0xa4 BCM entry index (HitData int16 +0x1e)
    int m_shotOwnerA8;              // +0xa8 BSA shot owner (HitData int16 +0x30)
    int m_shotIndexAC;              // +0xac BSA shot index (HitData int16 +0x32)
    int m_bsaEntryIndexB0;          // +0xb0 BSA entry index (HitData int16 +0x34)
    int m_bsaHitboxIndexB4;         // +0xb4 BSA hitbox index (HitData int16 +0x36)
    int m_unkB8;                    // +0xb8 (HitData uint32 +0x38)
    uint16_t m_unkBC;               // +0xbc (HitData uint16 +0x3c)
    uint16_t m_unkBE;               // +0xbe (HitData uint16 +0x3e)
    uint16_t m_unkC0;               // +0xc0
    uint16_t m_unkC2;               // +0xc2
    int m_unkC4;                    // +0xc4 (HitData uint8 +0x44)
    const BcmEntry* m_altBcmEntryC8;// +0xc8 secondary BCM entry (when attacker +0x5c bit 4 set)
    int m_altSkillSlotD0;           // +0xd0 (HitData int16 +0x40)
    int m_altBcmIndexD4;            // +0xd4 (HitData int16 +0x42)
    int m_isShotD8;                 // +0xd8
    int m_unkDC;                    // +0xdc
};
static_assert(sizeof(HitResultEntry) == 0xe0, "HitResultEntry size");

// Wire view of NeHit::HitData (0x4c bytes, packet type 0x52) matching
// Hit::SendNetHit (0x140147c40) and Hit::UnpackNetHitData (0x140148340).
struct HitDataWire {
    NetPacketHead m_head;     // +0x00 (type 0x52, session -1)
    uint16_t m_hitPosX08;     // +0x08 fp16 HitResultEntry +0x00
    uint16_t m_hitPosY0a;     // +0x0a fp16 HitResultEntry +0x04
    uint16_t m_hitPosZ0c;     // +0x0c fp16 HitResultEntry +0x08
    uint16_t m_hitDirX0e;     // +0x0e fp16 HitResultEntry +0x10
    uint16_t m_hitDirY10;     // +0x10 fp16 HitResultEntry +0x14
    uint16_t m_hitDirZ12;     // +0x12 fp16 HitResultEntry +0x18
    int16_t m_priority14;     // +0x14 HitResultEntry +0x30
    uint8_t m_defLayer16;     // +0x16 HitResultEntry +0x34
    uint8_t m_atkLayer17;     // +0x17 HitResultEntry +0x38
    uint8_t m_defSlot18;      // +0x18 defender Mob::m_index44
    uint8_t m_atkSlot19;      // +0x19 attacker Mob::m_index44
    int16_t m_bdmBank1a;      // +0x1a HitResultEntry +0x9c
    int16_t m_bdmEntryId1c;   // +0x1c HitResultEntry +0xa0
    int16_t m_bcmEntryIdx1e;  // +0x1e HitResultEntry +0xa4
    int16_t m_skillSlot20;    // +0x20 HitResultEntry +0x80
    uint16_t m_damageScale22; // +0x22 fp16 HitResultEntry +0x84
    uint16_t m_unk24;         // +0x24 HitResultEntry +0x88
    uint16_t m_unk26;         // +0x26 HitResultEntry +0x8a
    uint16_t m_unk28;         // +0x28 HitResultEntry +0x8c
    uint16_t m_unk2a;         // +0x2a HitResultEntry +0x8e
    uint32_t m_hitFlags2c;    // +0x2c HitResultEntry +0x90
    int16_t m_shotOwner30;    // +0x30 HitResultEntry +0xa8
    int16_t m_shotIndex32;    // +0x32 HitResultEntry +0xac
    int16_t m_bsaEntryIdx34;  // +0x34 HitResultEntry +0xb0
    int16_t m_bsaHitboxIdx36; // +0x36 HitResultEntry +0xb4
    uint32_t m_unk38;         // +0x38 HitResultEntry +0xb8
    uint16_t m_unk3c;         // +0x3c HitResultEntry +0xbc
    uint16_t m_unk3e;         // +0x3e HitResultEntry +0xbe
    int16_t m_altSkillSlot40; // +0x40 HitResultEntry +0xd0
    int16_t m_altBcmIdx42;    // +0x42 HitResultEntry +0xd4
    uint8_t m_unk44;          // +0x44 HitResultEntry +0xc4
    uint8_t m_senderTeam45;   // +0x45 local sender team parity (used to FlipHitLayer on receive)
    uint16_t m_atkPosX46;     // +0x46 fp16 HitResultEntry +0x20
    uint16_t m_atkPosY48;     // +0x48 fp16 HitResultEntry +0x24
    uint16_t m_atkPosZ4a;     // +0x4a fp16 HitResultEntry +0x28
};
static_assert(sizeof(HitDataWire) == sizeof(HitData), "HitDataWire size");

// 0x20-byte queued physics impulse flushed by Hit::FlushImpulses (0x140146520).
struct HitQueuedImpulse {
    HitQueuedImpulse() {}
    HitQueuedImpulse(MapNode* node, const Eva::EmVector& impulse) : m_node00(node), m_impulse10(impulse) {}

    MapNode* m_node00;     // +0x00
    void* m_pad08;         // +0x08
    Eva::EmVector m_impulse10;  // +0x10
};
static_assert(sizeof(HitQueuedImpulse) == 0x20, "HitQueuedImpulse size");

// What the callback of a sensor gets when the fighter touches an object of the map.
struct HitMapContact {
    Eva::EmVector m_pos00;  // +0x00, of the fighter
    Eva::EmVector m_dir10;  // +0x10, to the object
    int m_filter20;         // +0x20
    int m_unk24;            // +0x24
    void* m_unk28;          // +0x28
};
static_assert(sizeof(HitMapContact) == 0x30, "HitMapContact size");

// Opaque Havok physics world wrapper stored at Hit +0x42098.
struct HitHavokWorld {
    uint8_t m_pad00[0x98];
    MapBodyProperties m_properties98;  // +0x98, values of the bodies by key
    uint8_t m_pad99[0xa50 - 0x99];
    XG::Monitor m_lockA50;  // +0xa50
};

// Minimal view of hknpShape used by Hit::BuildShape (0x140147f30) and
// Hit::BuildShapeFromBodyId (0x140148060).
struct HitHavokShape {
    uint8_t m_pad00[0x12];
    uint8_t m_shapeKind12;  // +0x12 (2 = sphere, 3 = capsule)
    uint8_t m_pad13[0x05];
    float m_radius18;       // +0x18 (sphere radius)
    uint8_t m_pad1c[0x44];
    float m_vertexA60[4];   // +0x60 (capsule endpoint B; w = capsule radius)
    float m_vertexB70[4];   // +0x70 (capsule endpoint A)
};

// Minimal view of hknpEventHandlerInput / hknpEvent used by OnHavokEvent (0x140149350).
struct HitHavokEventInput {
    uint8_t m_pad00[0x20];
    int m_bodyIndex20;      // +0x20 (0 or 1)
};

struct HitHavokEvent {
    uint8_t m_pad00[0x08];
    uint32_t m_bodyIds08[2]; // +0x08 body A / body B
    uint8_t m_pad10;         // +0x10
    uint8_t m_status11;      // +0x11 (0 triggers overlap dispatch)
};

// ---------------------------------------------------------------------------
// XG::Game::Battle::Hit : XG::Singleton<Hit>
// Vtable: 0x140f73de8 (Singleton<Hit> vtable: 0x140f73dd8)
// Singleton instance pointer: 0x1415683c0
// Size: 0x421c0 bytes
//
// Central per-frame collision & BDM hit resolution manager. Collects attack
// hitboxes (`AddAttack`) and defender hurtboxes (`AddSensor`), dispatches
// Havok overlap events, unpacks remote `NeHit` packets (`ProcessReceivedNetHits`),
// deduplicates/prioritizes results across 3 categories (`QueueHitResult`), and
// provides team-aware collision layer and BCM/BDM lookup helpers.
// ---------------------------------------------------------------------------
class Hit : public XG::Singleton<Hit> {
public:
    Hit();            // 0x140145640
    ~Hit() override;  // 0x140145ea0

    void AddSensor(const HitSensorVolume& sensor);             // 0x140145fe0
    void AddAttack(const HitAttackVolume& attack, int fillFromMob); // 0x1401460f0
    void QueueHitResult(int category, const HitResultEntry& entry); // 0x140146350
    void FlushImpulses();                                      // 0x140146520
    void ProcessReceivedNetHits();                             // 0x140146590

    void DisconnectHavok();                                    // 0x1401471c0
    static unsigned int AllocHitId();                          // 0x140147230
    static int GetHitLayerCategory(int layer);                 // 0x1401472f0

    // Team-aware collision layer selectors (all query BattleManager::IsPlayerTeam).
    static int GetAttackLayer(const Mob* mob);                 // 0x140147360 (0x20 / 0x22)
    static int GetAuxLayer34_35(const Mob* mob);               // 0x140147390 (0x34 / 0x35)
    static int GetShotAttackLayer(const Mob* mob);             // 0x1401473b0 (0x21 / 0x23)
    static int GetDefendLayer(const Mob* mob);                 // 0x1401473e0 (0x22 / 0x20)
    static int GetShotDefendLayer(const Mob* mob);             // 0x140147410 (0x23 / 0x21)
    static int GetSpecialLayer2C_2D(const Mob* mob);           // 0x140147440 (0x2c / 0x2d)
    static int GetGuardAttackLayer(const Mob* mob);            // 0x140147460 (0x26 / 0x28)
    static int GetSpecialLayer32_33(const Mob* mob);           // 0x140147490 (0x32 / 0x33)
    static int GetSpecialLayer30_31(const Mob* mob);           // 0x1401474b0 (0x30 / 0x31)
    static int GetSpecialLayer2A_2B(const Mob* mob);           // 0x1401474d0 (0x2a / 0x2b)
    static int GetGuardShotLayer(const Mob* mob);              // 0x1401474f0 (0x27 / 0x29)
    static int GetSpecialLayer2E_2F(const Mob* mob);           // 0x140147520 (0x2e / 0x2f)
    static int GetGuardDefendLayer(const Mob* mob);            // 0x140147540 (0x28 / 0x26)
    static int GetSpecialLayer36_37(const Mob* mob);           // 0x140147570 (0x36 / 0x37)

    void Init(int mode, HitHavokWorld* world);                 // 0x140147590
    void ResetAll();                                           // 0x140147760
    void ResetFrame();                                         // 0x1401478a0
    void ClearResults();                                       // 0x1401479b0 (GUESS: name)
    int GetResultCount(int category) const { return m_resultCount18068[category]; }
    const HitResultEntry* GetResults(int category) const { return m_results18080[category]; }
    void ForgetMob(Mob* mob);                                  // 0x1401479e0
    void SendNetHit(const HitResultEntry* entry);              // 0x140147c40

    static void BuildShape(HitShape* out, const HitHavokShape* shape,
                           const Eva::EmMatrix* xform);        // 0x140147f30
    static void BuildShapeFromBodyId(HitShape* out, uint32_t bodyId); // 0x140148060
    static int UnpackNetHitData(const HitData* src, HitResultEntry* dst); // 0x140148340

    static const BcmEntry* LookupBcmEntry(Mob* attacker, int skillSlot, int entryIdx); // 0x140148ec0
    static const BdmFile* ResolveBdmFile(Mob* attacker, int bdmBank, int skillSlot,
                                         int shotOwner, int shotIdx); // 0x140148f30
    static int FlipHitLayer(int layer);                        // 0x140148fe0
    int CheckBdmNot22(const HitResultEntry* entry);            // 0x140149120
    void OnHavokEvent(const HitHavokEventInput& input, const HitHavokEvent& ev); // 0x140149350
    void ResolveHitOverlap(const uint32_t& defenderBody, const uint32_t& attackerBody); // 0x140149390
    void ClearHavokPhantoms();                                 // 0x14014a630

    // Internal Havok overlap & phantom management callbacks (not yet matched).
    // The first arguments are not used; GUESS: their types.
    void OnAttackCommandCallback(void* arg1, void* arg2, HitAttackVolume* attack);  // 0x140146710
    void OnSensorCommandCallback(void* arg1, void* arg2, HitSensorVolume* sensor);  // 0x140146ae0
    void ResolveOverlaps(float dt);                            // 0x140146d90
    void* CreateShape(const HitAttackVolume* attack);          // 0x140149160, a counted object of the library
    MapBodyId CreateBody(void* shape, const HitAttackVolume* attack);  // 0x140148be0
    void DispatchHavokOverlap(const uint32_t* bodyA, const uint32_t* bodyB); // 0x14014a0a0

private:
    void ClearPhantomMap(std::unordered_map<uint32_t, uint32_t>& map);   // 0x140145c50 (in helper)
    void ClearPhantomVec(std::vector<uint32_t>& vec);                    // 0x140145d40 (in helper)

    int m_mode08;                              // +0x00008
    int m_attackCount0c;                       // +0x0000c (0..256)
    HitAttackVolume m_attacks10[256];          // +0x00010..+0x0e00f (0xe000B)
    XG::Monitor m_attackLockE010;              // +0x0e010..+0x0e037 (0x28B)
    int m_sensorCountE038;                     // +0x0e038 (0..256)
    int m_padE03c;                             // +0x0e03c
    HitSensorVolume m_sensorsE040[256];        // +0x0e040..+0x1803f (0xa000B)
    XG::Monitor m_sensorLock18040;             // +0x18040..+0x18067 (0x28B)
    int m_resultCount18068[3];                 // +0x18068..+0x18073 (3 categories)
    int m_pad18074[3];                         // +0x18074..+0x1807f
    HitResultEntry m_results18080[3][256];     // +0x18080..+0x4207f (0x2a000B)
    std::vector<HitQueuedImpulse> m_impulses42080; // +0x42080..+0x42097
    HitHavokWorld* m_havokWorld42098;          // +0x42098
    std::vector<uint32_t> m_vec420a0;          // +0x420a0..+0x420b7
    std::vector<uint32_t> m_vec420b8;          // +0x420b8..+0x420cf
    std::vector<uint32_t> m_vec420d0;          // +0x420d0..+0x420e7
    std::vector<uint32_t> m_vec420e8;          // +0x420e8..+0x420ff
    std::vector<HitAttackVolume> m_vec42100;   // +0x42100..+0x42117
    std::vector<HitSensorVolume> m_vec42118;   // +0x42118..+0x4212f
    std::unordered_map<uint32_t, uint32_t> m_attackMap42130; // +0x42130..+0x4216f (0x40B)
    std::unordered_map<uint32_t, uint32_t> m_sensorMap42170; // +0x42170..+0x421af (0x40B)
    void* m_unk421b0;                          // +0x421b0
    int m_hasPhantoms421b8;                    // +0x421b8
    int m_pad421bc;                            // +0x421bc
};
static_assert(sizeof(Hit) == 0x421c0, "Hit singleton size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
