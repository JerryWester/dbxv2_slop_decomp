#include "Game/Battle/MobSupportVfxOwner.h"

#include <math.h>

#include "Eva/Skeleton.h"
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

void NormalizeVector(Eva::EmVector* v);  // 0x140077b10

namespace {

inline Eva::EmVector Subtract(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_sub_ps(a.v, b.v);
    return r;
}
inline float PartX(__m128 v) { return _mm_cvtss_f32(v); }
inline float PartY(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 1, 1, 1))); }
inline float PartZ(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2))); }
inline void NormalizeInline(Eva::EmVector* out) {
    const float length = sqrtf(PartY(out->v) * PartY(out->v) + PartX(out->v) * PartX(out->v) + PartZ(out->v) * PartZ(out->v));
    if (length != 0.0f) out->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), out->v);
}

// A factor with 16 bits behind the point.
struct Rate16 {
    explicit Rate16(float rate) : value(static_cast<int>(rate * 65536.0f)) {}
    int value;
};

}  // namespace

void MobSupportVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_target18 != nullptr && m_target18->m_body4d8 != nullptr) {
        m_target18->m_body4d8->vf62(out);
    } else if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        m_mob08->m_body4d8->vf62(out);
    }
}

// The direction from the target to the fighter, or else from the fighter to the
// other one.
void MobSupportVfxOwner::vf10(Eva::EmVector& out) {
    if (m_mob08 != nullptr && m_target18 != nullptr) {
        out = Subtract(m_mob08->GetCenterPos(), m_target18->GetCenterPos());
        NormalizeInline(&out);
    } else if (m_mob08 != nullptr && m_other10 != nullptr) {
        out = Subtract(m_other10->GetCenterPos(), m_mob08->GetCenterPos());
        NormalizeVector(&out);
    } else {
        out = Eva::EmMathConst::vY;
    }
}

// The character whose model is shown; the attacker's while the fighter is held.
int MobSupportVfxOwner::vf14() {
    if (m_mob08 != nullptr) {
        const Mob* mob = m_mob08;
        if (mob->m_sub11d0.m_state3f0 == 0x34) mob = mob->m_sub_a10.m_plan10.m_attackers00[0];
        return mob->m_stats0b0.m_model0c;
    }
    return -1;
}

int MobSupportVfxOwner::vf06(void* arg) {
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        return m_mob08->m_body4d8->GetRootNode(static_cast<int>(reinterpret_cast<__int64>(arg)));
    }
    return -1;
}

void MobSupportVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        const Eva::Skeleton* skeleton = m_mob08->m_body4d8->vf167();
        if (skeleton != nullptr) out = skeleton->GetNodeLocalTransform(node).translate;
    }
}

void MobSupportVfxOwner::vf09(void* out, unsigned int node) {
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        const Eva::Skeleton* skeleton = m_mob08->m_body4d8->vf167();
        if (skeleton != nullptr) *static_cast<Eva::EmVector*>(out) = skeleton->GetNodeLocalTransform(node).rotate;
    }
}

void MobSupportVfxOwner::vf02(void* out, unsigned int node) {
    if (m_target18 != nullptr && m_target18->m_body4d8 != nullptr) {
        m_target18->m_body4d8->vf73(*static_cast<Eva::EmMatrix*>(out), node);
    } else if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        m_mob08->m_body4d8->vf73(*static_cast<Eva::EmMatrix*>(out), node);
    }
}

void MobSupportVfxOwner::vf03(void* out, unsigned int node) {
    if (m_target18 != nullptr && m_target18->m_body4d8 != nullptr) {
        m_target18->m_body4d8->vf67(static_cast<Eva::EmVector*>(out), node);
    } else if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        m_mob08->m_body4d8->vf67(static_cast<Eva::EmVector*>(out), node);
    }
}

void MobSupportVfxOwner::vf08(void* out, unsigned int node) {
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        m_mob08->m_body4d8->vf69(*static_cast<Eva::EmQuat*>(out), node);
    }
}

void MobSupportVfxOwner::vf16(Eva::EmVector& out, int node) {
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        Eva::EmVector scale;
        m_mob08->m_body4d8->vf71(scale, node);
        out.v = _mm_mul_ps(out.v, scale.v);
    }
}

void MobSupportVfxOwner::vf15(Eva::EmVector& out) {
    out = Eva::EmMathConst::vOne;
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) {
        out.v = _mm_mul_ps(out.v, _mm_set1_ps(m_mob08->m_body4d8->vf98()));
    }
}

// The frames that the effects move on; none while time stands still for the
// fighter.
Vfx::EffectSfix32 MobSupportVfxOwner::GetMotionStep() {
    Vfx::EffectSfix32 step;
    step.value = static_cast<int>(Common::GetFrameDelta() * (60.0f * 65536.0f));
    if (m_mob08 != nullptr) {
        if (Core::MainSystem::GetInstancePtr()->Func156120(m_mob08) || (m_mob08->m_flags54 & 0x2000)) {
            step.value = 0;
        } else if (m_mob08->m_body4d8 != nullptr) {
            const Rate16 rate(m_mob08->m_body4d8->vf84());
            step.value = static_cast<int>((static_cast<long long>(rate.value) * step.value) >> 16);
        }
    }
    return step;
}

void MobSupportVfxOwner::vf11(Eva::EmVector& out) { out = Eva::EmMathConst::vY; }

int MobSupportVfxOwner::IsVisible() {
    if (!BattleUtil::IsInBattle(m_mob08)) return 0;
    return m_mob08->vf65() == 0;
}

int MobSupportVfxOwner::vf04() const {
    if (m_mob08 != nullptr) return (m_mob08->m_flags54 & 1) == 0;
    return 0;
}

// A fighter that is gone.
void MobSupportVfxOwner::Forget(Mob* mob) {
    if (m_other10 == mob) m_other10 = nullptr;
    if (m_target18 == mob) m_target18 = nullptr;
}

// The node with this name.
int MobSupportVfxOwner::vf00(void* arg) {
    const char* name = static_cast<const char*>(arg);
    if (m_target18 != nullptr && m_target18->m_body4d8 != nullptr) return m_target18->m_body4d8->vf64(name);
    if (m_mob08 != nullptr && m_mob08->m_body4d8 != nullptr) return m_mob08->m_body4d8->vf64(name);
    return -1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
