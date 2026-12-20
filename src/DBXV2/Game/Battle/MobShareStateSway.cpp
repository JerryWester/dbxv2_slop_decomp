#include "Game/Battle/MobShareStateSway.h"
#include "Eva/EmRandom.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

int sub_1400928f0(void* local_context);

namespace {

// Two actions for each side the blow can come from.
const int kSwayBacs[8] = {0x104, 0x105, 0x106, 0x107, 0x105, 0x107, 0x104, 0x106};

extern "C" {
extern std::uint8_t* g_1415681c0;  // 0x1415681c0

void* GetBattleVoiceMgr();                                                   // 0x140064940
void GetSwayCosts(void* manager, Mob* mob, float* stamina, float* ki);       // 0x1400650a0
void MobPlayAction(Mob* mob, int bacId);                                     // 0x1400c3be0
void MobAddKi(Mob* mob, float amount, int flag);                             // 0x1400c0c90
int IsMobLocal(Mob* mob);                                                    // 0x1400d0210
int MobClassifyDirection(Mob* mob, const Eva::EmVector* dir, int flag);      // 0x14011f210
}

inline float VecX(__m128 v) { return _mm_cvtss_f32(v); }
inline float VecY(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 1, 1, 1))); }
inline float VecZ(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2))); }
inline float VecW(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3))); }

// Direction of the last blow, at Mob+0x1d70.
inline __m128 MobBlowDir(Mob* mob) {
    return reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<std::uint8_t*>(mob) + 0x1d70)->v;
}
inline const Eva::EmRandom& MobRandom(Mob* mob) {
    return *reinterpret_cast<const Eva::EmRandom*>(reinterpret_cast<std::uint8_t*>(mob) + 0x90);
}
inline void MobDamageStamina(Mob* mob, float amount) {
    typedef void (__fastcall *Fn)(Mob*, float, Mob*, int, int, int);
    reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x278 / 8])(mob, amount, mob, -1, -1, -1);
}
inline int MobIsGuardBroken(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*, int);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x100 / 8])(mob, -1);
}

}  // namespace

// 0x140137360
void MobShareStateSway::OnEnter() {
    MobStateShareBase::OnEnter();
    int side;
    {
        const __m128 blow = MobBlowDir(m_mob08);
        float w = -VecW(blow);
        float z = -VecZ(blow);
        float y = -VecY(blow);
        float x = -VecX(blow);
        Eva::EmVector dir(x, y, z, w);
        side = MobClassifyDirection(m_mob08, &dir, 0);
    }
    int lastBac = GetMobAction()->m_actionIdB8;
    int first = side * 2;
    int bacId;
    if (lastBac >= 0x104 && lastBac <= 0x107) {
        bacId = kSwayBacs[first + (lastBac == kSwayBacs[first] ? 1 : 0)];
    } else {
        Eva::EmRandom random(MobRandom(m_mob08));
        bacId = kSwayBacs[(random.GetInt() & 1) + first];
    }
    MobPlayAction(m_mob08, bacId);

    float stamina = 0.0f;
    float ki = 0.0f;
    void* manager = GetBattleVoiceMgr();
    if (manager != nullptr) {
        GetSwayCosts(manager, m_mob08, &stamina, &ki);
    }
    MobDamageStamina(m_mob08, stamina);
    MobAddKi(m_mob08, ki, 1);
    if (stamina > 0.0f) {
        m_guardBroken28 = MobIsGuardBroken(m_mob08);
    } else {
        m_guardBroken28 = 0;
    }
}

// 0x140137520
int MobShareStateSway::OnUpdate(float dt) {
    (void)dt;
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    if (m_guardBroken28 != 0 && (sub_1400928f0(g_1415681c0 + 0x7c) != 0 || IsMobLocal(m_mob08) == 1)) {
        return MOB_STATE_GUARD_BREAK;
    }
    return 0;
}

// 0x140029c70
void MobShareStateSway::Reset() {
    m_guardBroken28 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
