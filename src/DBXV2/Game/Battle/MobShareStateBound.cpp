#include "Game/Battle/MobShareStateBound.h"

#include <cmath>
#include <vector>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Ground effects of the stage, at battle manager +0x4a68 (GUESS: names).
struct StageGroundEffects {
    void Spawn(void* world, const Eva::EmMatrix* transform, const Eva::EmVector* normal, uint64_t statusFlags,
               float innerRadius, float outerRadius, float height, short isStill, int layer,
               float scale);  // sub_140275290
};
struct StageEffectHolder {
    uint8_t m_pad000[0xb50];
    StageGroundEffects m_ground;  // +0xb50
};
struct BoundBattleManager {
    int AreStageEffectsOff();  // sub_140155f30 (GUESS: name)

    uint8_t m_pad00[0x24];
    uint32_t m_flags24;            // +0x24
    uint8_t m_pad28[0x4a40];
    StageEffectHolder* m_stage4a68;  // +0x4a68
};

extern "C" {
extern BoundBattleManager* g_battleManager;  // 0x1415681c0
extern std::vector<void*> g_physWorlds;      // 0x141587a58

int IsMobRemote(Mob* mob);                                        // 0x1400d02d0
void MobPlayAction(Mob* mob, int bacId);                          // 0x1400c3be0
uint64_t MobGetStatusFlags(Mob* mob);                             // 0x1400c8b00
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* outPos);  // 0x1400c8550
float MobGetGroundHeight(Mob* mob);                               // 0x1400c8b40
Eva::EmVector* MobGetFrameMove(Mob* mob, Eva::EmVector* out);     // 0x1400c9290
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline void* GetPhysWorld() {
    return static_cast<int>(g_physWorlds.size()) <= 0 ? nullptr : g_physWorlds[0];
}
// Y of the vector's direction.
inline void NormalizeTo(Eva::EmVector& v) {
    float length = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v.v);
    }
}
inline float NormalizedY(Eva::EmVector v) {
    NormalizeTo(v);
    return v.y;
}
// Mob +0x8c is 1 when the fighter lies on its back (GUESS).
inline void PlayByPosture(Mob* mob, int onBack, int other) {
    if (MobField<int>(mob, 0x8c) == 1) {
        MobPlayAction(mob, onBack);
    } else {
        MobPlayAction(mob, other);
    }
}

}  // namespace

// 0x1401247b0
void MobShareStateBound::OnEnter() {
    MobStateShareBase::OnEnter();
    if (!IsRemoteControlled(m_mob08)) {
        int prev = MobField<int>(m_mob08, 0x15c4);
        if (prev == MOB_STATE_SPIN_DOWN) {
            SpawnGroundImpact();
            MobPlayAction(m_mob08, 0x50);
        } else if (prev == MOB_STATE_BLOW_DOWN) {
            Eva::EmVector launch;
            launch.x = MobField<float>(m_mob08, 0x1dd0);
            launch.y = MobField<float>(m_mob08, 0x1dd4);
            launch.z = MobField<float>(m_mob08, 0x1dd8);
            launch.w = 1.0f;
            float down = NormalizedY(launch);
            SpawnGroundImpact();
            if (down < -0.98f) {
                if (MobField<int>(m_mob08, 0x8c) == 1) {
                    MobPlayAction(m_mob08, 0x4c);
                } else {
                    MobPlayAction(m_mob08, 0x4d);
                }
            } else {
                if (MobField<int>(m_mob08, 0x8c) == 1) {
                    MobPlayAction(m_mob08, 0x4e);
                } else {
                    MobPlayAction(m_mob08, 0x4f);
                }
            }
        } else {
            SpawnGroundImpact();
            if ((MobField<uint32_t>(m_mob08, 0x1df8) & 0x400000) != 0) {
                if (MobField<int>(m_mob08, 0x8c) == 1) {
                    MobPlayAction(m_mob08, 0x4c);
                } else {
                    MobPlayAction(m_mob08, 0x4d);
                }
            } else {
                if (MobField<int>(m_mob08, 0x8c) == 1) {
                    MobPlayAction(m_mob08, 0x4a);
                } else {
                    MobPlayAction(m_mob08, 0x4b);
                }
            }
        }
    }
    MobField<uint32_t>(m_mob08, 0x54) |= 0x1000;
}

// 0x140124920
int MobShareStateBound::OnUpdate(float dt) {
    (void)dt;
    if (!IsRemoteControlled(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        if (CanEnterAction()) {
            return MOB_STATE_DOWN_RECOVERY;
        }
        if (GetMobAction()->IsCurrentAnimFinished()) {
            if (GetMobAction()->m_actionIdB8 == 0x4e) {
                MobField<int>(m_mob08, 0x8c) = 2;
            }
            return MOB_STATE_DOWN;
        }
    }
    Eva::EmVector velocity = MobField<Eva::EmVector>(m_mob08, 0x1a90);
    velocity.y = 0.0f;
    MobField<Eva::EmVector>(m_mob08, 0x1a90).v = _mm_mul_ps(_mm_set1_ps(0.9f), velocity.v);
    return 0;
}

// 0x1401249f0
void MobShareStateBound::SpawnGroundImpact() {
    if (g_battleManager->AreStageEffectsOff() || (g_battleManager->m_flags24 & 0x40) == 0) {
        return;
    }
    StageEffectHolder* stage = g_battleManager->m_stage4a68;
    if (stage == nullptr) {
        return;
    }
    uint64_t status = MobGetStatusFlags(m_mob08);
    Eva::EmVector normal(0.0f, 1.0f, 0.0f, 1.0f);
    Eva::EmVector pos = *MobGetCenterPos(m_mob08, &pos);
    pos.y = MobGetGroundHeight(m_mob08);
    Eva::EmVector move;
    MobGetFrameMove(m_mob08, &move);
    float moved = move.y * move.y + move.x * move.x + move.z * move.z;
    float inner = 10.0f;
    float outer = 15.0f;
    if (moved <= 0.1f) {
        outer = inner;
        inner = 5.0f;
    }
    Eva::EmMatrix transform;
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    transform.Row(0) = identity.Row(0);
    transform.Row(1) = identity.Row(1);
    transform.Row(2) = identity.Row(2);
    transform.Row(3) = pos;
    Eva::EmVector up;
    up.x = normal.x;
    up.y = normal.y;
    up.z = normal.z;
    up.w = 1.0f;
    int still = moved <= 0.1f ? 1 : 0;
    stage->m_ground.Spawn(GetPhysWorld(), &transform, &up, status, inner, outer, 40.0f, still, 0, 1.0f);
    stage->m_ground.Spawn(GetPhysWorld(), &transform, &up, status, inner, outer, 40.0f, still, 0, 1.0f);
    stage->m_ground.Spawn(GetPhysWorld(), &transform, &up, status, inner, outer, 40.0f, still, 1, 1.0f);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
