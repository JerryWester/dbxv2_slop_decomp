#include "Game/Battle/MobShareStateSwaySkill.h"
#include "Eva/EmRandom.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Two actions for each side the blow can come from.
const int kSwayBacs[8] = {0x2fd, 0x2fe, 0x2ff, 0x300, 0x2fe, 0x300, 0x2fd, 0x2ff};

extern "C" {
void MobPlayAction(Mob* mob, int bacId);                                     // 0x1400c3be0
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

}  // namespace

// 0x1401379e0
void MobShareStateSwaySkill::OnEnter() {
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
    if (lastBac >= 0x2fd && lastBac <= 0x300) {
        bacId = kSwayBacs[first + (lastBac == kSwayBacs[first] ? 1 : 0)];
    } else {
        Eva::EmRandom random(MobRandom(m_mob08));
        bacId = kSwayBacs[(random.GetInt() & 1) + first];
    }
    MobPlayAction(m_mob08, bacId);
}

// Folds with MobShareStateInvincibleSway::OnUpdate (0x14012f230).
int MobShareStateSwaySkill::OnUpdate(float) {
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

// Folds with 0x14001f580.
void MobShareStateSwaySkill::Reset() {
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
