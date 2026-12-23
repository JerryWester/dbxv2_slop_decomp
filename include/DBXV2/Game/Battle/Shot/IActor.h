#pragma once

#include <cstdint>

namespace XG {
namespace Eva {
struct EmVector;
}
namespace Game { namespace Battle {

class Mob;
struct HitResultEntry;

namespace Shot {

// Abstract projectile/beam actor interface managed by Shot::Runtime.
// Complete 41-slot vtable layout recovered from Shot::Actor (0x140f98650):
//   [0]  +0x000: vf00()                              - per-frame BSA tick (RunActorJob)
//   [1]  +0x008: vf01(Mob* owner, int arg)           - cancel/end shot if owner matches
//   [2]  +0x010: vf02(Mob* owner, float, float)      - SetTimeScale / SetSpeedScale
//   [3]  +0x018: vf03(type, node, effect)            - shows an effect of the shot
//   [4]  +0x020: vf04(Mob* owner)                    - CancelByOwner
//   [5]  +0x028: vf05(void* havokWorld)              - attach Havok world to ShotVfxOwner
//   [6]  +0x030: vf06(int bsaEntryIndex)             - transition to another BSA entry
//   [7]  +0x038: vf07(const EmVector* delta)         - translate current position
//   [8]  +0x040: vf08(const EmVector* targetPos)     - redirect toward world target & rotate velocity
//   [9]  +0x048: vf09(const EmVector* dir)           - set & normalize forward direction
//   [10] +0x050: vf10(const EmVector* vel)           - set velocity vector
//   [11] +0x058: const EmVector* vf11()              - GetPosition (&m_pos30)
//   [12] +0x060: const EmVector* vf12()              - GetDirection (&m_dir50)
//   [13] +0x068: const EmVector* vf13()              - GetVelocity (&m_vfxOwnerD0.m_velocity60)
//   [14] +0x070: int vf14()                          - IsActive ((m_actorFlags3e0 & 6) != 0)
//   [15] +0x078: int vf15()                          - IsCancelled ((m_actorFlags3e0 >> 3) & 1)
//   [16] +0x080: int vf16()                          - HasHp ((m_actorFlags3e0 >> 5) & 1)
//   [17] +0x088: void vf17()                         - EnableHp (m_actorFlags3e0 |= 0x20)
//   [18] +0x090: int vf18()                          - IsReflectable ((m_actorFlags3e0 >> 8) & 1)
//   [19] +0x098: void vf19()                         - SetReflectable (m_actorFlags3e0 |= 0x100)
//   [20] +0x0a0: int vf20()                          - IsRunnerFlag17 ((m_runnerFlags >> 17) & 1)
//   [21] +0x0a8: int vf21()                          - IsRunnerFlag04 ((m_runnerFlags >> 4) & 1)
//   [22] +0x0b0: int vf22()                          - IsRunnerFlag05 ((m_runnerFlags >> 5) & 1)
//   [23] +0x0b8: int vf23()                          - IsDeflected ((m_actorFlags3e0 >> 6) & 1)
//   [24] +0x0c0: void vf24()                         - SetDeflected (m_actorFlags3e0 |= 0x40)
//   [25] +0x0c8: void vf25(const HitResultEntry*)    - OnProjectileHitDamage (beam/ki clash HP reduction)
//   [26] +0x0d0: void vf26(float hp)                 - SetHp (clamped to m_maxHp400, <0 => 1.0f)
//   [27] +0x0d8: void vf27(float maxHp)              - SetMaxHp (<=0 => 1.0f)
//   [28] +0x0e0: float vf28()                        - GetHp (m_hp3fc)
//   [29] +0x0e8: float vf29()                        - GetMaxHp (m_maxHp400)
//   [30] +0x0f0: int vf30()                          - GetCategory (m_resource08->m_category70)
//   [31] +0x0f8: int vf31()                          - GetId (m_resource08->m_id74)
//   [32] +0x100: int vf32()                          - GetBsaIndex (m_bsaIndex3c0)
//   [33] +0x108: int vf33()                          - GetNetKey (m_netKey3d8)
//   [34] +0x110: std::uint16_t vf34()                - GetSpawnFlags (m_bacSpawnParam3e8->m_spawnFlags2e)
//   [35] +0x118: std::uint16_t vf35()                - GetAttachBoneId
//   [36] +0x120: void vf36()                         - forward to ShotVfxOwner (0x140255980)
//   [37] +0x128: void vf37()                         - ResetNetSyncCounter (m_netSyncCounter404 = 0)
//   [38] +0x130: void vf38(const void* pkt)          - OnHitReaction (forward to ShotVfxOwner 0x1402551e0)
//   [39] +0x138: int* vf39(int* outTime)             - GetCurrentTime (m_vfxOwnerD0.m_currentTime28)
//   [40] +0x140: virtual ~IActor()                   - deleting destructor (0x1402513f0 / 0x14025fac0)
class IActor {
public:
    virtual void vf00() = 0;
    virtual void vf01(Mob* owner, int arg) = 0;
    virtual void vf02(Mob* owner, float scale, float duration) = 0;
    virtual void vf03(int type, short node, int effect) = 0;
    virtual void vf04(Mob* owner) = 0;
    virtual void vf05(void* havokWorld) = 0;
    virtual void vf06(int bsaEntryIndex) = 0;
    virtual void vf07(const Eva::EmVector* delta) = 0;
    virtual void vf08(const Eva::EmVector* targetPos) = 0;
    virtual void vf09(const Eva::EmVector* dir) = 0;
    virtual void vf10(const Eva::EmVector* vel) = 0;
    virtual const Eva::EmVector* vf11() = 0;
    virtual const Eva::EmVector* vf12() = 0;
    virtual const Eva::EmVector* vf13() = 0;
    virtual int vf14() = 0;
    virtual int vf15() = 0;
    virtual int vf16() = 0;
    virtual void vf17() = 0;
    virtual int vf18() = 0;
    virtual void vf19() = 0;
    virtual int vf20() = 0;
    virtual int vf21() = 0;
    virtual int vf22() = 0;
    virtual int vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25(const HitResultEntry* hit) = 0;
    virtual void vf26(float hp) = 0;
    virtual void vf27(float maxHp) = 0;
    virtual float vf28() = 0;
    virtual float vf29() = 0;
    virtual int vf30() = 0;
    virtual int vf31() = 0;
    virtual int vf32() = 0;
    virtual int vf33() = 0;
    virtual std::uint16_t vf34() = 0;
    virtual std::uint16_t vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38(const void* pkt) = 0;
    virtual int* vf39(int* outTime) = 0;
    virtual ~IActor() {}
};

class Manager;

}}}}
