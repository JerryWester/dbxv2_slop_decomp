#include "Game/Battle/MobHitEffect.h"
#include "Game/Battle/Mob.h"
#include <cstring>
#include <xmmintrin.h>

extern int g_mob_splash_frames;       // dat_141487c8c, 16.16 frames from one splash to the next
extern int g_mob_ripple_frames;       // dat_141487c90, from one ripple to the next while the fighter stays
extern int g_mob_move_ripple_frames;  // dat_141487c94, and while it moves
extern const float g_mob_ripple_move_squared;  // dat_140f6dd50, 0.01: a fighter that moves more than that in a frame

struct MobWaterListener {
    void sub_140267000(int in);
};
extern MobWaterListener* dat_1415827e8;
void MobSoundPlay(void* sounds, int channel, int cue, int mode);  // sub_1401162c0

namespace XG {
namespace Game {
namespace Battle {

namespace {

enum { kFormGreatApe = 0xc };  // GUESS: the large form with effects of its own

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }
inline float LengthSquared(const Eva::EmVector& v) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    return y * y + x * x + z * z;
}
inline Eva::EmVector Transform(Eva::EmVector pos, const Eva::EmMatrix& matrix) {
    const __m128* rows = matrix.r;
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(pos.x), rows[0]), _mm_mul_ps(_mm_set1_ps(pos.y), rows[1])),
                                  _mm_mul_ps(_mm_set1_ps(pos.z), rows[2])),
                       rows[3]);
    return out;
}
// The point of the surface over or under a fighter.
__forceinline Eva::EmVector OnSurface(const Mob* mob, float height) { return Eva::EmVector(mob->GetPos1a70().x, height, mob->GetPos1a70().z, 1.0f); }

}  // namespace

// Plays the splash if the update changed what is in the water.
struct MobWaterSplash {
    MobWaterSplash(Mob* mob, unsigned int before) : m_mob00(mob), m_before08(before) {}
    ~MobWaterSplash();

    Mob* m_mob00;
    unsigned int m_before08;
};

void MobHitEffects::Stop(int status) {
    if (static_cast<unsigned int>(status) < kCount) {
        Entry& entry = m_entries0000[status];
        if (entry.m_place80 >= 0 && entry.m_bone84 >= 0) {
            g_mob_vfx_system->Play(&entry.m_param00, entry.m_place80, entry.m_bone84, 1, -1, -1);
        }
        if (entry.m_shared88 != 0) {
            entry.m_place80 = -1;
            entry.m_bone84 = -1;
            entry.m_shared88 = 0;
        }
    }
}

int MobHitEffects::IsShared(int status) const {
    if (static_cast<unsigned int>(status) >= kCount) {
        return 0;
    }
    return m_entries0000[status].m_shared88;
}

int MobSnapshot::IsTarget(const Mob* mob) const { return mob != nullptr && mob->m_index44 == m_targetIndexbc; }

int MobHitEffects::IsStarted(int status) const {
    if (static_cast<unsigned int>(status) >= kCount) {
        return 0;
    }
    return m_entries0000[status].m_started8c;
}

void MobRepeatedEffect::Reset() {
    m_on00 = 0;
    m_effect04 = 0;
    m_frames08 = 0;
    m_time0c = 0;
}

void MobWaterSurface::Reset() {
    m_height00 = -9999.0f;
    m_flags04 = 0;
    m_splashTime08 = 0;
    m_idleTime0c = 0;
    m_moveTime10 = 0;
}

void MobHitEffects::Keep(int status, const MobVfxParam& param, int place, int bone) {
    if (static_cast<unsigned int>(status) < kCount) {
        Entry& entry = m_entries0000[status];
        entry.m_param00 = param;
        entry.m_place80 = place;
        entry.m_bone84 = bone;
        entry.m_shared88 = 0;
        entry.m_started8c = 0;
    }
}

void MobRepeatedEffect::Set(int on, int effect, int frames) {
    m_on00 = on;
    m_effect04 = effect;
    m_frames08 = frames;
    m_time0c = 0;
}

void MobHitEffects::PlayAgain(int status) {
    if (static_cast<unsigned int>(status) < kCount) {
        Entry& entry = m_entries0000[status];
        entry.m_shared88 = 1;
        entry.m_started8c = 1;
        if (entry.m_place80 >= 0 && entry.m_bone84 >= 0) {
            g_mob_vfx_system->Play(&entry.m_param00, entry.m_place80, entry.m_bone84, 0, -1, -1);
        }
    }
}

void MobRepeatedEffect::Update(Mob* mob, const int& step) {
    if (mob == nullptr) {
        return;
    }
    if (m_on00 != 0) {
        m_time0c += step;
        if (m_time0c > static_cast<short>(m_frames08) << 16) {
            m_time0c = 0;
            Eva::EmMatrix bone = Eva::EmMathConst::mIdentity;
            mob->GetBody()->vf72(bone, 2);
            MobVfxParam param;
            param.m_pos10 = Transform(Eva::EmMathConst::vW, bone);
            param.m_effectId00 = m_effect04;
            param.m_owner08 = mob->GetVfxOwner();
            g_mob_vfx_system->Play(&param, 1, -1, 0, -1, -1);
        }
    }
}

inline MobWaterSplash::~MobWaterSplash() {
    unsigned int after = m_mob00->m_water1cf0.m_flags04;
    if (m_before08 == after) {
        return;
    }
    unsigned int entered = ~m_before08 & after;
    if ((~(m_mob00->m_flags78 >> 4) & 1) == 0 || m_mob00->m_water1cf0.m_splashTime08 < g_mob_splash_frames) {
        return;
    }
    m_mob00->m_water1cf0.m_splashTime08 = 0;
    MobVfxSystem* vfx = g_mob_vfx_system;
    MobVfxParam param;
    param.m_pos10 = OnSurface(m_mob00, m_mob00->m_water1cf0.m_height00);
    int effect = entered != 0 ? 0x393 : 0x38e;
    if (m_mob00->GetFormKind() == kFormGreatApe) {
        param.m_effectId00 = entered != 0 ? 0x394 : 0x38f;
    } else {
        param.m_effectId00 = effect;
    }
    param.m_owner08 = nullptr;
    vfx->Play(&param, 1, -1, 0, -1, -1);
    if (m_mob00->m_obj9d8 != nullptr) {
        MobSoundPlay(m_mob00->m_obj9d8, 0, entered != 0 ? 0x68 : 0x69, 0);
        int in = entered != 0 ? 1 : 0;
        if (dat_1415827e8 != nullptr) {
            dat_1415827e8->sub_140267000(in);
        }
    }
}

void MobWaterSurface::Update(Mob* mob, const int& step) {
    MobWaterSplash guard(mob, m_flags04);
    if (m_splashTime08 < g_mob_splash_frames) {
        m_splashTime08 += step;
    }
    if (m_idleTime0c < g_mob_ripple_frames) {
        m_idleTime0c += step;
    }
    if (m_moveTime10 < g_mob_move_ripple_frames) {
        m_moveTime10 += step;
    }
    if (!m_always && mob->GetPos1a70().y >= m_height00) {
        m_in = 0;
        if (mob->IsOverFloor()) {
            float height = m_height00;
            if (Abs(mob->GetPos().y - height) < 0.5f) {
                PlayRipple(mob);
            }
        }
        m_topUnder = 0;
        m_bottomUnder = 0;
        m_centerUnder = 0;
        return;
    }
    m_in = 1;
    if (!m_topUnder) {
        PlayRipple(mob);
    }
    // A fighter that stands out of the water is not in it.
    float upright = Abs(Dot(Eva::EmMathConst::vY, mob->GetDir()));
    float y = mob->GetPos().y;
    float center = upright * mob->GetCenterPos().y;
    if (y > m_height00 && y < center) {
        m_in = 0;
    }
    if (mob->GetFormKind() == kFormGreatApe) {
        m_topUnder = 0;
        m_centerUnder = 0;
        m_bottomUnder = 1;
        return;
    }
    float middle = mob->GetCenterPos().y;
    float half = mob->GetBcsHeight() - 0.25f;
    float top = half + middle;
    float bottom = middle - half;
    float over = m_height00 + 0.25f;
    float under = m_height00 - 0.25f;
    if (middle > over) {
        m_centerUnder = 0;
    } else if (middle < under) {
        m_centerUnder = 1;
    }
    if (top > over) {
        m_topUnder = 0;
    } else if (top < under) {
        m_topUnder = 1;
    }
    if (bottom > over) {
        m_bottomUnder = 0;
    } else if (bottom < under) {
        m_bottomUnder = 1;
    }
}

void MobWaterSurface::PlayRipple(Mob* mob) {
    int effect = 0x384 + (mob->GetFormKind() == kFormGreatApe ? 1 : 0);
    if (LengthSquared(mob->GetFrameMove()) > g_mob_ripple_move_squared) {
        effect = mob->GetFormKind() == kFormGreatApe ? 0x38b : 0x389;
        if (m_moveTime10 < g_mob_move_ripple_frames) {
            return;
        }
    } else if (m_idleTime0c < g_mob_ripple_frames) {
        return;
    }
    m_idleTime0c = 0;
    m_moveTime10 = 0;
    MobVfxParam param;
    param.m_pos10 = OnSurface(mob, mob->m_water1cf0.m_height00);
    param.m_effectId00 = effect;
    param.m_owner08 = nullptr;
    g_mob_vfx_system->Play(&param, 1, -1, 0, -1, -1);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
