#pragma once

#include <cstdint>

#include "Eva/EmMath.h"
#include "Game/Battle/Shot/IActor.h"
#include "Game/Battle/Shot/ShotVfxOwner.h"
#include "Job/Helper.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;
struct HitResultEntry;

namespace Shot {

class Resource;

// -----------------------------------------------------------------------------
// BAC Type-9 Projectile Spawn Descriptor (passed to Shot::Manager::SpawnNetShot
// and stored in Shot::Actor::m_bacSpawnParam3e8).
// -----------------------------------------------------------------------------
enum ShotSpawnPosMode : std::uint8_t {
    SHOT_POS_OWNER_BONE         = 0,
    SHOT_POS_TARGET_BONE        = 1,
    SHOT_POS_OWNER_BONE_ALT2    = 2,
    SHOT_POS_OWNER_BONE_ALT3    = 3,
    SHOT_POS_TARGET_PREDICTIVE  = 4,
    SHOT_POS_OWNER_YAW_OFFSET   = 5,
    SHOT_POS_TARGET_PRED_YAW    = 6,
};

enum ShotSpawnDirMode : std::uint8_t {
    SHOT_DIR_OWNER_BONE_FORWARD = 0,
    SHOT_DIR_AIM_AT_TARGET      = 1,
    SHOT_DIR_OWNER_EULER_PITCH  = 3,
};

struct ShotNetSpawnPacket {
    std::uint8_t m_unk00[0x08];   // 0x00
    int m_id08;                   // 0x08 (skill / shot bank ID)
    int m_bsaIndex0c;             // 0x0c (BSA entry index)
    std::uint16_t m_boneId10;     // 0x10 (owner/target attach bone index)
    std::uint8_t m_posMode12;     // 0x12 (ShotSpawnPosMode 0..6)
    std::uint8_t m_dirMode13;     // 0x13 (ShotSpawnDirMode 0, 1, 3)
    float m_offsetX14;            // 0x14
    float m_offsetY18;            // 0x18
    float m_offsetZ1c;            // 0x1c
    float m_eulerX20;             // 0x20
    float m_eulerY24;             // 0x24
    float m_eulerZ28;             // 0x28
    signed char m_category2c;     // 0x2c (ShotCategory)
    std::uint8_t m_maxPerOwner2d; // 0x2d (0 => default 36 / 0x24)
    std::uint16_t m_spawnFlags2e; // 0x2e (bit 1=HP/clashable, bit 5=reflectable, bit 6=norm basis, bit 7=flag 0x400)
    float m_hpOrLeadTime30;       // 0x30 (initial HP when bit 1 set; lead-time factor in predictive spawn)
};

// Stack parameter block passed from Shot::Runtime::SpawnShot (0x14025fce0) to
// Shot::Actor::Spawn (0x140251430), 0x50 bytes (16-byte aligned for EmVector).
struct alignas(16) ShotSpawnParams {
    int m_bsaIndex00;                // 0x00
    int m_pad04;                     // 0x04
    Mob* m_owner08;                  // 0x08
    Mob* m_target10;                 // 0x10
    std::uint64_t m_pad18;           // 0x18
    Eva::EmVector m_pos20;           // 0x20
    Eva::EmVector m_rot30;           // 0x30
    const Eva::EmMatrix* m_mat40;    // 0x40 (optional BsaFileHeader* override; null => Resource::m_bsaFile48)
    int m_netKey48;                  // 0x48
    std::uint16_t m_flags4c;         // 0x4c (fallback attach bone ID)
    std::uint16_t m_pad4e;           // 0x4e
};
static_assert(sizeof(ShotSpawnParams) == 0x50, "ShotSpawnParams size");

// Bitflags stored in Shot::Actor::m_actorFlags3e0.
enum ShotActorFlags : std::uint32_t {
    SHOT_FLAG_FIRST_TICK_DONE      = 1u << 0,   // 0x0001
    SHOT_FLAG_PENDING_SPAWN_XFORM  = 1u << 1,   // 0x0002
    SHOT_FLAG_ACTIVE               = 1u << 2,   // 0x0004
    SHOT_FLAG_CANCELLED            = 1u << 3,   // 0x0008
    SHOT_FLAG_LOCK_HORIZ_PITCH     = 1u << 4,   // 0x0010 (from BSA entry +0x10 bit 10)
    SHOT_FLAG_HAS_HP               = 1u << 5,   // 0x0020 (projectile HP / clashable)
    SHOT_FLAG_DEFLECTED            = 1u << 6,   // 0x0040
    SHOT_FLAG_OWNER_UP_ALIGN       = 1u << 7,   // 0x0080 (from BSA entry +0x10 bit 8)
    SHOT_FLAG_REFLECTABLE          = 1u << 8,   // 0x0100
    SHOT_FLAG_SPAWN_FLAG_BIT7      = 1u << 10,  // 0x0400 (from packet +0x2e bit 7)
    SHOT_FLAG_NORMALIZE_BASIS      = 1u << 11,  // 0x0800 (from packet +0x2e bit 6)
    SHOT_FLAG_OWNER_SPECIAL_STATE  = 1u << 12,  // 0x1000 (from sub_140120580(owner))
    SHOT_FLAG_ABSORBED             = 1u << 13,  // 0x2000 (a fighter has got ki for it)
};

// Helper: builds quaternion from XYZ Euler angles (0x140252400).
void BuildQuatFromEuler(Eva::EmQuat* outQuat, float rx, float ry, float rz);

// -----------------------------------------------------------------------------
// Shot::Actor (0x420 bytes, 16-byte aligned, vtable 0x140f98650, 41 slots)
// Concrete pooled BSA projectile/beam runner owned by Shot::Runtime.
// -----------------------------------------------------------------------------
class alignas(16) Actor : public IActor {
public:
    Actor();                                                                        // 0x1402511f0
    virtual void vf00() override;                                                   // 0x1402525c0
    virtual void vf01(Mob* owner, int arg) override;                                // 0x140251890
    virtual void vf02(Mob* owner, float scale, float duration) override;            // 0x140251f30
    virtual void vf03(int type, short node, int effect) override;                   // 0x140251b50
    virtual void vf04(Mob* owner) override;                                         // 0x140251b60
    virtual void vf05(void* havokWorld) override;                                   // 0x140252550
    virtual void vf06(int bsaEntryIndex) override;                                  // 0x1402518d0
    virtual void vf07(const Eva::EmVector* delta) override;                         // 0x140252100
    virtual void vf08(const Eva::EmVector* targetPos) override;                     // 0x140252310
    virtual void vf09(const Eva::EmVector* dir) override;                           // 0x1402521e0
    virtual void vf10(const Eva::EmVector* vel) override;                           // 0x140252540
    virtual const Eva::EmVector* vf11() override;                                   // 0x140251ed0
    virtual const Eva::EmVector* vf12() override;                                   // 0x140251ba0
    virtual const Eva::EmVector* vf13() override;                                   // 0x140251f00
    virtual int vf14() override;                                                    // 0x140252050
    virtual int vf15() override;                                                    // 0x140252070
    virtual int vf16() override;                                                    // 0x140251f10
    virtual void vf17() override;                                                   // 0x140252240
    virtual int vf18() override;                                                    // 0x1402520f0
    virtual void vf19() override;                                                   // 0x140252300
    virtual int vf20() override;                                                    // 0x1402520a0
    virtual int vf21() override;                                                    // 0x140252080
    virtual int vf22() override;                                                    // 0x140252090
    virtual int vf23() override;                                                    // 0x140252060
    virtual void vf24() override;                                                   // 0x1402521d0
    virtual void vf25(const HitResultEntry* hit) override;                          // 0x140251a10
    virtual void vf26(float hp) override;                                           // 0x140252250
    virtual void vf27(float maxHp) override;                                        // 0x1402522b0
    virtual float vf28() override;                                                  // 0x140251d30
    virtual float vf29() override;                                                  // 0x140251d40
    virtual int vf30() override;                                                    // 0x140251b90
    virtual int vf31() override;                                                    // 0x140251bc0
    virtual int vf32() override;                                                    // 0x140251b80
    virtual int vf33() override;                                                    // 0x140251d20
    virtual std::uint16_t vf34() override;                                          // 0x140251ee0
    virtual std::uint16_t vf35() override;                                          // 0x140251d50
    virtual void vf36() override;                                                   // 0x140252140
    virtual void vf37() override;                                                   // 0x140252130
    virtual void vf38(const void* pkt) override;                                    // 0x140251f20
    virtual int* vf39(int* outTime) override;                                       // 0x140251bb0
    virtual ~Actor() override;                                                      // 0x140251390 (??_E at 0x14025fac0)

    void Spawn(const ShotSpawnParams* params);                                      // 0x140251430
    void SpawnNet(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target,
                  int netKey);                                                      // 0x140251670
    float GetSpeedMetric(float scale);                                              // 0x140251bd0
    int GetBoneNodeIndex(int boneIdx) const;                                        // 0x140251e00
    void GetOwnerAttachMatrix(Eva::EmMatrix* outMat);                               // 0x140251e30
    void Deactivate(int force);                                                     // 0x140251f50
    void SetFlag(Mob* owner, int force);                                            // 0x140252010
    void InitPool(Resource* resource, int maxNodes, int maxModelGroups,
                  int maxMaterials, Job::HandlePrefix* job);                        // 0x140252030
    Mob* GetOwner() const { return m_owner3c8; }
    int IsLocalControlled() const;                                                  // 0x1402520b0
    void SetAlpha(Mob* owner, float alpha);                                         // 0x140252110
    void ApplyAttrAttack(int bsaIndex, std::uint8_t slotIndex,
                         std::uint16_t value);                                      // 0x140252150
    void ApplyNetSyncState(int frame, std::uint64_t a2, std::uint64_t a3,
                           const Eva::EmVector* posDelta, std::uint16_t flags);     // 0x140252560
    void SetHavokWorldDynamic(void* targetMob);                                     // 0x1402525a0 (clears m_target3d0 if equal)
    void RefreshTarget();                                                           // 0x1402527c0
    int ShouldSendNetSync() const;                                                  // 0x140252820
    void ComputeBoneOffset(Eva::EmVector* inOutPos, Mob* mob,
                           const Eva::EmVector* localOffset);                       // 0x140252860
    void InitSpawnTransform();                                                      // 0x140252a90
    void ApplyYawRelativeOffset(const Eva::EmVector* offset);                       // 0x140253110
    void ComputeTargetPredictivePos(const Eva::EmVector* fallbackOffset,
                                    int checkKnockdown);                            // 0x140253260
    void UpdateWorldMatrix();                                                       // 0x1402533f0

    Resource* m_resource08;             // 0x008
    unsigned int m_vfxObjIndex10;       // 0x010
    int m_pad14;                        // 0x014
    std::uint64_t m_pad18;              // 0x018
    Eva::EmVector m_basePos20;          // 0x020
    Eva::EmVector m_pos30;              // 0x030
    Eva::EmVector m_prevPos40;          // 0x040
    Eva::EmVector m_dir50;              // 0x050
    Eva::EmVector m_prevDir60;          // 0x060
    Eva::EmVector m_up70;               // 0x070
    Eva::EmMatrix m_worldMat80;         // 0x080..0x0bf
    Eva::EmVector m_spawnOffsetC0;      // 0x0c0
    BsaRunner m_vfxOwnerD0;             // 0x0d0..0x3bf (0x2f0 bytes)
    int m_bsaIndex3c0;                  // 0x3c0
    int m_pad3c4;                       // 0x3c4
    Mob* m_owner3c8;                    // 0x3c8
    Mob* m_target3d0;                   // 0x3d0
    int m_netKey3d8;                    // 0x3d8
    std::uint16_t m_boneId3dc;          // 0x3dc
    std::uint16_t m_pad3de;             // 0x3de
    std::uint32_t m_actorFlags3e0;      // 0x3e0 (ShotActorFlags)
    std::uint32_t m_pad3e4;             // 0x3e4
    const ShotNetSpawnPacket* m_bacSpawnParam3e8; // 0x3e8
    const BsaFileHeader* m_bsaOverride3f0;        // 0x3f0
    float m_delayTimer3f8;              // 0x3f8
    float m_hp3fc;                      // 0x3fc
    float m_maxHp400;                   // 0x400
    int m_netSyncCounter404;            // 0x404
    int m_bsaPhaseCount408;             // 0x408
    int m_pad40c;                       // 0x40c
    Job::HandlePrefix* m_updateJob410;  // 0x410
    std::uint64_t m_pad418;             // 0x418
};
static_assert(sizeof(Actor) == 0x420, "Shot::Actor size");

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
