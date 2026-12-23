#include "Game/Battle/Shot/ShotVfxOwner.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Core/BtlStats.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobSound.h"
#include "Game/Battle/MobStateShareBase.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Battle/Shot/Actor.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Pe/Manager.h"
#include "Game/Vfx/Manager.h"

const XG::Game::Battle::MobHitTable* MobFindHitTable(const void* file, int id);  // 0x1400c82a0
void sub_140079ff0(XG::Eva::EmMatrix* matrix, const XG::Eva::EmVector* offset);  // moves along the rows
int sub_1401441c0(const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int mask, XG::Eva::EmVector* hit, void* normal);
// Plays an effect of the quest about the wishes, if that one runs.
void sub_1402553d0(void* quest, int type, int id, const XG::Eva::EmVector* pos, const XG::Eva::EmVector* dir, int arg, int flags);
extern void* g_1415681b8;  // the quest
extern XG::Game::Battle::Shot::Manager* dat_14157f960;
extern const float g_shotRanges140fa80c0[];  // by MainSystemSession::m_kind0c

namespace XG {
namespace Game {
namespace Battle {

void SetRotationXYZ(Eva::EmMatrix* matrix, float x, float y, float z);  // 0x1400a85b0
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);     // 0x140096320
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* quat);       // 0x140096e50
void sub_140096fa0(Eva::EmQuat* out, const Eva::EmVector* from, const Eva::EmVector* to);  // the turn between two directions

namespace Shot {

namespace {

// The frame before the first one.
inline int GetTimeBeforeStart(float step) {
    return static_cast<int>(-(step * 60.0f) * 65536.0f);
}

inline float LengthSquared(const Eva::EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline float Length(const Eva::EmVector& v) { return sqrtf(LengthSquared(v)); }

inline Eva::EmVector Scale(const Eva::EmVector& v, float scale) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(scale), v.v);
    return r;
}

inline Eva::EmVector Divide(const Eva::EmVector& v, float divisor) {
    Eva::EmVector r;
    r.v = _mm_div_ps(v.v, _mm_set1_ps(divisor));
    return r;
}

// All four floats from one of a vector.
template <int index>
inline __m128 Splat(__m128 v) {
    return _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(index, index, index, index))));
}

inline Eva::EmVector Transform(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    const __m128 value = v.v;
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(Splat<0>(value), m.r[0]), _mm_mul_ps(Splat<1>(value), m.r[1])),
                                _mm_mul_ps(Splat<2>(value), m.r[2])),
                     m.r[3]);
    return r;
}

inline Eva::EmVector TransformNormal(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    const __m128 value = v.v;
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(Splat<0>(value), m.r[0]), _mm_mul_ps(Splat<1>(value), m.r[1])), _mm_mul_ps(Splat<2>(value), m.r[2]));
    return r;
}

inline __m128 TransformRow(__m128 v, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(Splat<3>(v), m.r[3]), _mm_mul_ps(Splat<2>(v), m.r[2])),
                      _mm_add_ps(_mm_mul_ps(Splat<1>(v), m.r[1]), _mm_mul_ps(Splat<0>(v), m.r[0])));
}

inline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix r;
    r.r[0] = TransformRow(a.r[0], b);
    r.r[1] = TransformRow(a.r[1], b);
    r.r[2] = TransformRow(a.r[2], b);
    r.r[3] = TransformRow(a.r[3], b);
    return r;
}

inline Eva::EmVector Rotate(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

inline void Normalize(Eva::EmVector& v) {
    const float length = Length(v);
    if (length != 0.0f) v = Scale(v, 1.0f / length);
}

inline float Clamp(float value, float low, float high) {
    return value < low ? low : (std::min)(value, high);
}

inline float Abs(float value) {
    reinterpret_cast<unsigned int&>(value) &= 0x7fffffff;
    return value;
}

// Turns a rotation to another one.
inline void Slerp(Eva::EmQuat& q, const Eva::EmQuat& goal, float rate) {
    if (rate <= 0.0f) return;
    if (rate >= 1.0f) {
        q = goal;
        return;
    }
    if (q.x == goal.x && q.y == goal.y && q.z == goal.z && q.w == goal.w) return;
    float dot = q.x * goal.x + q.y * goal.y + q.z * goal.z + q.w * goal.w;
    float sign = 1.0f;
    if (dot < 0.0f) {
        dot = -dot;
        sign = -1.0f;
    }
    float from = 1.0f - rate;
    float to = rate;
    if (dot < 0.99999988f) {
        const float angle = acosf(dot);
        const float inverse = 1.0f / sqrtf(1.0f - dot * dot);
        to = sinf(angle * to) * inverse;
        from = sinf(from * angle) * inverse;
    }
    to *= sign;
    q.x = q.x * from + goal.x * to;
    q.y = q.y * from + goal.y * to;
    q.z = q.z * from + goal.z * to;
    q.w = q.w * from + goal.w * to;
}

}  // namespace

template <class Map>
int Contains(const Map& map, typename Map::key_type key) {
    return map.find(key) != map.end();
}

// Forgets a key that may be missing.
template <class Map>
inline void Erase(Map& map, typename Map::key_type key) {
    if (Contains(map, key)) map.erase(key);
}

BsaRunner::BsaRunner()
    : m_entry00(nullptr),
      m_bdmData08(nullptr),
      m_bcmEntry10(nullptr),
      m_runnerFlags18(0),
      m_entryFlags1c(0),
      m_category20(-1),
      m_id24(-1),
      m_currentTime28(0),
      m_previousTime2c(0),
      m_unk30(0),
      m_loops34(0),
      m_unk38(0),
      m_unk3a(-1),
      m_speed3c(0.0f),
      m_homingAngle40(0.0f),
      m_redirectTarget50(Eva::EmMathConst::vZero),
      m_velocity60(Eva::EmMathConst::vZero),
      m_acceleration70(Eva::EmMathConst::vZero),
      m_turnRate80(Eva::EmMathConst::vZero),
      m_matrix90(Eva::EmMathConst::mIdentity),
      m_motionD0(0),
      m_motionTimeD4(0),
      m_actorBackPtrF0(nullptr),
      m_state108(-1),
      m_contactRate10c(0.0f),
      m_radius110(0.0f),
      m_damageRate114(1.0f),
      m_skillSlot118(-1),
      m_range11c(200.0f),
      m_clashPower120(0),
      m_clashPos130(Eva::EmMathConst::vW),
      m_vec140(Eva::EmMathConst::vW),
      m_timeScale150(0.0f),
      m_followVelocity160(Eva::EmMathConst::vZero),
      m_lookRate180(0.0f),
      m_unk288(0),
      m_nextEntry28a(-1),
      m_turnAtOnce28c(0),
      m_node290(-1),
      m_fromNet294(0),
      m_netFlags298(-1),
      m_unk2e0(0) {
    m_attrD8.resize(8);
}

BsaRunner::~BsaRunner() {}

inline void BsaRunner::ResetTime() {
    m_currentTime28 = 0;
    m_previousTime2c = GetTimeBeforeStart(Common::GetFrameDelta());
    m_loops34 = 0;
}

// Ends the shot with its effects.
inline void BsaRunner::Finish() {
    m_runnerFlags18 |= 2;
    Vfx::Manager::GetInstancePtr()->Func963930(&m_ownerF8, 0xffffffff, -1);
}

void BsaRunner::Cancel(int arg) {
    if (m_entry00 == nullptr) return;
    if (arg != 0) {
        const int stop = arg & 1;
        if (((arg & 2) && (m_runnerFlags18 & 0x80000)) || stop) {
            Finish();
            return;
        }
    }
    if (m_actorBackPtrF0->m_owner3c8 != nullptr && !m_actorBackPtrF0->IsLocalControlled() &&
        !(m_actorBackPtrF0->m_actorFlags3e0 & SHOT_FLAG_OWNER_SPECIAL_STATE)) {
        return;
    }
    const short next = GetNextEntry(arg);
    if (next >= 0) {
        const float step = Common::GetFrameDelta();
        Mob* owner = m_actorBackPtrF0->m_owner3c8;
        if (owner != nullptr && static_cast<unsigned int>(owner->m_sub1fd0.m_target_mode164) <= 1) {
            Mob* target = owner->m_sub1fd0.m_target050;
            if (target != nullptr && target->IsRemote() && target->m_sub11d0.GetStateId() == 0x20 &&
                (m_entryFlags1c & 2) && (m_runnerFlags18 & 0x10)) {
                const float speed = Length(target->m_velocity1a90);
                m_followVelocity160 = Divide(Scale(*m_actorBackPtrF0->vf12(), speed), step);
            }
        }
        m_actorBackPtrF0->vf06(next);
        m_currentTime28 = 0;
        m_previousTime2c = GetTimeBeforeStart(step);
        m_unk30 = 0;
        m_loops34 = 0;
        m_runnerFlags18 = (m_runnerFlags18 & 8) | 1;
    } else {
        Finish();
    }
}

void BsaRunner::Deactivate() {
    if (m_fromNet294 == 0 && m_actorBackPtrF0->m_owner3c8 != nullptr) {
        MobSound* sound = m_actorBackPtrF0->m_owner3c8->GetSound();
        if (sound != nullptr) sound->StopSkillSlot(m_skillSlot118);
    }
    m_entry00 = nullptr;
    m_bdmData08 = nullptr;
    m_bcmEntry10 = nullptr;
    m_entryFlags1c = 0;
    m_damageRate114 = 1.0f;
    m_skillSlot118 = -1;
    ResetHits();
    StopEffects();
    m_runnerFlags18 = 0;
    m_entryFlags1c = 0;
    m_category20 = -1;
    m_id24 = -1;
    ResetTime();
    m_unk38 = 0;
    m_unk3a = -1;
    m_speed3c = 0.0f;
    m_homingAngle40 = 0.0f;
    m_redirectTarget50 = Eva::EmMathConst::vZero;
    m_velocity60 = Eva::EmMathConst::vZero;
    m_acceleration70 = Eva::EmMathConst::vZero;
    m_turnRate80 = Eva::EmMathConst::vZero;
    m_matrix90 = Eva::EmMathConst::mIdentity;
    m_motionD0 = 0;
    m_motionTimeD4 = 0;
    m_state108 = -1;
    m_contactRate10c = 0.0f;
    m_radius110 = 0.0f;
    m_damageRate114 = 1.0f;
    m_skillSlot118 = -1;
    m_clashPower120 = 0;
    m_clashPos130 = Eva::EmMathConst::vW;
    m_vec140 = Eva::EmMathConst::vW;
    m_vec140.y = -m_range11c;
    m_timeScale150 = 0.0f;
    m_followVelocity160 = Eva::EmMathConst::vZero;
    m_lookRate180 = 0.0f;
    m_fromNet294 = 0;
    m_netFlags298 = -1;
    Vfx::Manager::GetInstancePtr()->Func963930(&m_ownerF8, 0xffffffff, -1);
}

void BsaRunner::OnEvent03(int type, short node, int effect) {
    MobVfxParam param;
    param.m_effectId00 = effect;
    param.m_owner08 = &m_ownerF8;
    Vfx::Manager::GetInstancePtr()->Func963C00(&param, m_category20, m_id24, type, node);
}

void BsaRunner::CancelByOwner() {
    Vfx::Manager::GetInstancePtr()->Func963CF0(&m_ownerF8);
}

void BsaRunner::OnHitReaction(const void* pkt) {
    if (pkt == nullptr || !(m_runnerFlags18 & 0x10)) return;
    const unsigned int flags = *reinterpret_cast<const unsigned int*>(static_cast<const char*>(pkt) + 0x14);
    if (flags & 1) {
        m_runnerFlags18 |= 0x4000000;
    } else if (flags & 0x104) {
        m_runnerFlags18 |= 0x4000000;
    } else if (!(flags & 0x80)) {
        m_runnerFlags18 |= 0x2000000;
    }
}

void BsaRunner::SetTimeScale(float scale, float duration) {
    if (m_entry00 == nullptr) return;
    m_entryFlags1c &= ~1u;
    m_runnerFlags18 |= 4;
    if (duration > 0.0f) m_runnerFlags18 |= 0x400000;
    m_timeScale150 = scale;
}

void BsaRunner::StartEntry(const BsaEntryHeader* entry, const void* bdmData, int category, int id) {
    m_entry00 = entry;
    m_bdmData08 = bdmData;
    m_entryFlags1c = entry->m_flags10;
    m_category20 = category;
    m_id24 = id;
    ResetTime();
    m_unk38 = 0;
    m_unk3a = -1;
    m_speed3c = 0.0f;
    m_homingAngle40 = 0.0f;
    m_redirectTarget50 = Eva::EmMathConst::vZero;
    m_velocity60 = Eva::EmMathConst::vZero;
    m_acceleration70 = Eva::EmMathConst::vZero;
    m_turnRate80 = Eva::EmMathConst::vZero;
    m_motionD0 = 0;
    m_motionTimeD4 = 0;
    m_unk288 = 0;
    m_nextEntry28a = -1;
    m_fromNet294 = 0;
    m_netFlags298 = -1;
    if (m_actorBackPtrF0 != nullptr) {
        Mob* owner = m_actorBackPtrF0->m_owner3c8;
        if (owner != nullptr) {
            m_state108 = owner->m_sub11d0.GetStateId();
            Command* command = owner->GetCommand();
            if (command != nullptr) {
                m_bcmEntry10 = command->m_bufferedResultEA0.m_bcmEntry10;
                m_damageRate114 = owner->vf29();
                const int slot = (command->m_bufferedResultEA0.m_flags00 >> 8) & 0xf;
                m_skillSlot118 = slot != 0 ? slot - 1 : -1;
            }
            m_unk288 = owner->m_sub6430.m_value244;
        }
    }
    ResetHits();
    StopEffects();
    m_hits248.clear();
    m_runnerFlags18 = 1;
}

void BsaRunner::SetAlpha(float alpha) {
    if (m_entry00 != nullptr) m_runnerFlags18 |= 0x1000000;
}

void BsaRunner::PostTick() {
    if (!(m_runnerFlags18 & 2)) RunItems(m_loops34 <= 0 ? 0x7ff8 : 0x7e38);
}

void BsaRunner::AddEffect(const BsaEffectItem* item, Vfx::IVfxOwner* owner, int frames) {
    if (!Contains(m_effects2a0, item)) m_effects2a0.emplace(item, EffectTimes());
    if (Contains(m_effects2a0[item], owner)) {
        SetEffectTime(item, owner, frames);
        return;
    }
    m_effects2a0[item].emplace(owner, 0.0f);
    SetEffectTime(item, owner, frames);
}

void BsaRunner::RemoveEffect(const BsaEffectItem* item, Vfx::IVfxOwner* owner) {
    if (Contains(m_effects2a0, item) && Contains(m_effects2a0[item], owner)) m_effects2a0[item].erase(owner);
}

// Lets the items of the entry hit again.
void BsaRunner::ResetHits() {
    for (std::vector<ShotAttrEntry>::iterator it = m_attrD8.begin(); it != m_attrD8.end(); ++it) it->Reset();
    if (m_entry00 == nullptr) return;
    const BsaSectionHeader* section = m_entry00->FindSection(3);
    if (section != nullptr) {
        int more = 0;
        if (m_actorBackPtrF0->GetOwner()->GetSkillType() == 1) {
            const char* code = m_actorBackPtrF0->GetOwner()->GetSkillCode();
            if (code != nullptr && strncmp(code, "SFA", 3) == 0 && m_actorBackPtrF0->vf32() == 1) more = 2;
        }
        for (unsigned int i = 0; i < section->m_itemCount06; i++) {
            const BsaHitItem* item = section->GetItem<BsaHitItem>(i);
            if (item->m_attr31 < 0) continue;
            if (item->m_attr31 >= static_cast<signed char>(m_attrD8.size())) {
                const int times = static_cast<int>(std::ceil(static_cast<float>(item->m_attr31) / static_cast<float>(m_attrD8.size())));
                m_attrD8.resize(m_attrD8.size() * (times <= 2 ? 2 : times));
            }
            if (item->m_hits30 + more > m_attrD8[item->m_attr31].m_max02) m_attrD8[item->m_attr31].m_max02 = item->m_hits30 + more;
        }
        m_runnerFlags18 &= ~0x80u;
        m_hits188.clear();
        m_hits1c8.clear();
    }
    if (m_entry00->FindSection(4) != nullptr) m_hits208.clear();
}

void BsaRunner::OnEvent36() {
    ResetTime();
    m_runnerFlags18 = (m_runnerFlags18 & 8) | 1;
}

// Ends the effects of an item.
inline void BsaRunner::StopItem(const BsaEffectItem* item) {
    if (Contains(m_effects2a0, item)) {
        std::vector<Vfx::IVfxOwner*> owners;
        for (const EffectTimes::value_type& time : m_effects2a0[item]) owners.push_back(time.first);
        for (Vfx::IVfxOwner* owner : owners) StopEffect(item, owner);
    }
    Erase(m_effects2a0, item);
}

// Ends all effects that wait for their end.
void BsaRunner::StopEffects() {
    std::vector<const BsaEffectItem*> items;
    for (const Effects::value_type& effect : m_effects2a0) items.push_back(effect.first);
    for (const BsaEffectItem* item : items) StopItem(item);
    m_effects2a0.clear();
}

void BsaRunner::SetEffectTime(const BsaEffectItem* item, Vfx::IVfxOwner* owner, int frames) {
    if (Contains(m_effects2a0, item) && Contains(m_effects2a0[item], owner)) {
        const float seconds = (static_cast<float>(frames & 0xffff) / 65536.0f + static_cast<float>(frames >> 16)) /
                              Common::GetNominalFrameRate();
        m_effects2a0[item][owner] = seconds;
    }
}

void BsaRunner::SetHavokWorld(void* havokWorld) {
    const int kind = Core::MainSystem::GetInstancePtr()->m_session7c.m_kind0c;
    if (kind >= 0) m_range11c = g_shotRanges140fa80c0[kind];
}

void BsaRunner::TransitionEntry(const BsaEntryHeader* entry) {
    m_entry00 = entry;
    ResetHits();
    StopEffects();
    m_entryFlags1c = entry->m_flags10;
    m_loops34 = 0;
}

void BsaRunner::ApplyNetTime(float rate, std::uint64_t bcmEntry, std::uint64_t slot, std::uint16_t flags) {
    m_damageRate114 = rate;
    m_bcmEntry10 = reinterpret_cast<const BcmEntry*>(bcmEntry);
    m_skillSlot118 = static_cast<int>(slot);
    m_netFlags298 = flags;
    m_fromNet294 = 1;
}

void BsaRunner::Update() {
    if (m_runnerFlags18 & 2) {
        m_actorBackPtrF0->Deactivate(0);
        return;
    }
    if (!BattleUtil::IsInBattle(m_actorBackPtrF0->GetOwner())) {
        m_actorBackPtrF0->Deactivate(0);
        return;
    }
    if (m_entryFlags1c & 0x20) {
        Mob* owner = m_actorBackPtrF0->m_owner3c8;
        if (owner != nullptr && m_state108 != owner->m_sub11d0.GetStateId()) {
            if (m_nextEntry28a > -1) {
                Cancel(4);
            } else {
                m_actorBackPtrF0->vf01(owner, 1);
            }
        }
    }
    float step = Core::MainSystem::GetInstancePtr()->Func156120(nullptr) || (m_runnerFlags18 & 1) ? 0.0f : Common::GetFrameDelta();
    if (m_entryFlags1c & 0x200) {
        Mob* owner = m_actorBackPtrF0->m_owner3c8;
        if (owner != nullptr && owner->GetBody() != nullptr) step *= owner->GetBody()->vf84();
    }
    if (!(m_runnerFlags18 & 0x100000)) {
        if (CheckEnd()) Cancel(0);
        if (!AdvanceTime(step)) Cancel(0);
    } else {
        m_runnerFlags18 &= ~0x100000u;
    }
    FollowOwner();
    m_nextEntry28a = -1;
    Mob* owner = m_actorBackPtrF0->m_owner3c8;
    if (owner != nullptr && static_cast<unsigned int>(owner->m_sub1fd0.m_target_mode164) <= 1) {
        Mob* target = owner->m_sub1fd0.m_target050;
        if (target != nullptr && target->m_sub11d0.GetStateId() != 0x20) m_followVelocity160 = Eva::EmMathConst::vZero;
    }
    if (!(m_runnerFlags18 & 0x40)) {
        while (RunItems(m_loops34 <= 0 ? 7 : 5)) {
        }
        Move(step);
    }
    for (Effects::iterator it = m_effects2a0.begin(); it != m_effects2a0.end(); ++it) {
        Effects::value_type& effect = *it;
        if (effect.first == nullptr) continue;
        std::vector<Vfx::IVfxOwner*> ended;
        for (EffectTimes::iterator time = effect.second.begin(); time != effect.second.end(); ++time) {
            if (time->first == nullptr) continue;
            if (time->second <= 0.0f) ended.push_back(time->first);
            time->second -= step;
        }
        for (Vfx::IVfxOwner* owner : ended) StopEffect(effect.first, owner);
    }
    m_runnerFlags18 &= ~0x6000011u;
}

void BsaRunner::StopEffect(const BsaEffectItem* item, Vfx::IVfxOwner* owner) {
    if (Contains(m_effects2a0, item)) {
        if (Contains(m_effects2a0[item], owner)) {
            MobVfxParam param;
            param.m_effectId00 = item->m_effect38;
            param.m_owner08 = owner;
            Vfx::Manager::GetInstancePtr()->Stop(&param, item->m_type30, item->m_id34);
        }
    }
    RemoveEffect(item, owner);
}

void BsaRunner::OnForceDeactivate() {
    Vfx::Manager::GetInstancePtr()->Func964270(&m_ownerF8);
}

int BsaRunner::RunHit(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaHitItem* item = section->GetItem<BsaHitItem>(index);
    Mob* owner = m_actorBackPtrF0->GetOwner();
    if (m_runnerFlags18 & 0x100) return 0;
    if (item->m_attr31 >= 0 && item->m_hits30 > 0 && item->m_hits30 <= m_attrD8[item->m_attr31].m_current00) return 0;
    Core::MainSystem* system = nullptr;
    if ((item->m_flags04 & 2) && (system = Core::MainSystem::GetInstancePtr()) != nullptr && m_actorBackPtrF0->IsLocalControlled()) {
        for (int i = 0; i < 14; i++) {
            Mob* mob = system->GetPlayer(static_cast<unsigned int>(i));
            if (mob == nullptr || owner == mob) continue;
            if (system->sub_140156480(owner->m_index44, mob->m_index44)) continue;
            HitResultEntry hit = {};
            Eva::EmVector dir = mob->m_pos1a70 - owner->m_pos1a70;
            const float length = Length(dir);
            if (length != 0.0f) dir = Scale(dir, 1.0f / length);
            hit.m_hitPos00 = mob->m_pos1a70;
            hit.m_hitDir10 = dir;
            hit.m_attackPos20 = Eva::EmMathConst::vW;
            hit.m_priority30 = -1;
            hit.m_defenderLayer34 = Hit::GetShotAttackLayer(mob);
            hit.m_attackerLayer38 = Hit::GetGuardAttackLayer(owner);
            hit.m_defender40 = mob;
            hit.m_attacker48 = owner;
            hit.m_hitId50 = Hit::AllocHitId();
            hit.m_defenderUserPtr58 = nullptr;
            hit.m_attackerUserPtr60 = const_cast<BsaHitItem*>(item);
            hit.m_bdmFile68 = static_cast<const BdmFile*>(m_bdmData08);
            hit.m_bdmEntry70 = reinterpret_cast<const BdmEntry*>(MobFindHitTable(m_bdmData08, GetDamageId(item)));
            hit.m_bcmEntry78 = m_bcmEntry10;
            hit.m_skillSlot80 = m_skillSlot118;
            hit.m_damageScale84 = m_damageRate114;
            hit.m_unk88 = 0;
            hit.m_unk8a = 0;
            hit.m_unk8c = 0;
            hit.m_unk8e = 0;
            hit.m_hitFlags90 = item->m_hitFlags06 | 0x10000;
            m_attrD8[item->m_attr31].m_unk04 = 1;
            const int input = GetInputIndex();
            hit.m_bdmBank9c = 3;
            hit.m_bcmEntryIndexA4 = input < 0 ? 0 : input;
            hit.m_bdmEntryIdA0 = GetDamageId(item);
            hit.m_shotOwnerA8 = m_category20;
            hit.m_shotIndexAC = m_id24;
            hit.m_bsaEntryIndexB0 = m_actorBackPtrF0->vf32();
            hit.m_bsaHitboxIndexB4 = index;
            hit.m_unkB8 = m_actorBackPtrF0->vf33();
            hit.m_unkBC = m_actorBackPtrF0->vf18() != 0;
            hit.m_unkBE = m_unk288;
            Hit::GetInstancePtr()->QueueHitResult(Hit::GetHitLayerCategory(hit.m_defenderLayer34), hit);
        }
        return 0;
    }
    HitShape shape;
    std::memset(&shape, 0, sizeof(shape));
    GetItemShape(&shape, item);
    HitAttackVolume attack(shape);
    const short damage = GetDamageId(item);
    attack.m_hitId74 = GetHitId(&m_hits188, index);
    int layer = Hit::GetGuardAttackLayer(m_actorBackPtrF0->GetOwner());
    if (m_fromNet294 != 0) layer = 0x28;
    attack.m_layer78 = layer;
    attack.m_ownerMobSlot7c = m_actorBackPtrF0->GetOwner()->m_index44;
    attack.m_onHitCallback80 = HandleHit;
    attack.m_callbackUserData88 = this;
    attack.m_userPtr90 = const_cast<BsaHitItem*>(item);
    attack.m_bdmBank98 = 3;
    attack.m_bdmEntryId9c = damage;
    attack.m_bcmEntryIndexA0 = GetInputIndex();
    attack.m_skillSlotA4 = m_skillSlot118;
    attack.m_damageScaleA8 = m_damageRate114;
    attack.m_unkB2 = m_actorBackPtrF0->vf23() != 0;
    attack.m_hitFlagsB4 = item->m_hitFlags06;
    if (m_fromNet294 != 0) {
        attack.m_hitFlagsB4 |= 0x40000;
        attack.m_unkD0 = m_netFlags298;
    }
    attack.m_shotOwnerB8 = m_category20;
    attack.m_shotIndexBC = m_id24;
    attack.m_bsaEntryIndexC0 = m_actorBackPtrF0->vf32();
    attack.m_bsaHitboxIndexC4 = index;
    attack.m_unkC8 = m_actorBackPtrF0->vf33();
    attack.m_unkCC = m_actorBackPtrF0->vf18() != 0;
    attack.m_unkCE = m_unk288;
    if ((item->m_flags34 & 1) && m_actorBackPtrF0->GetOwner() != nullptr) {
        attack.m_targetMobSlotDA = 14;
        if (m_actorBackPtrF0->m_target3d0 != nullptr) attack.m_targetMobSlotDA = m_actorBackPtrF0->m_target3d0->m_index44;
    }
    if ((m_runnerFlags18 & 0x80000) || attack.m_shape00.m_type00 == 1) reinterpret_cast<unsigned int&>(attack.m_padD4) |= 1;
    if (item->m_flags04 & 0x20000) attack.m_layer78 = Hit::GetGuardDefendLayer(m_actorBackPtrF0->GetOwner());
    if (m_fromNet294 != 0) attack.m_isShotDC = 1;
    Hit::GetInstancePtr()->AddAttack(attack, 0);
    if (item->m_flags04 & 0x80000) {
        HitSensorVolume sensor(shape);
        sensor.m_hitId70 = GetHitId(&m_hits1c8, index);
        sensor.m_mob78 = m_actorBackPtrF0->GetOwner();
        if ((m_runnerFlags18 & 0x80000) || shape.m_type00 == 1) sensor.m_unk90 |= 1;
        Hit::GetInstancePtr()->AddSensor(sensor);
    }
    return 0;
}

// The owner of a shot that is close enough gets a mark (GUESS: what for).
inline void BsaRunner::MarkOwner(const BsaConditionItem* item, int met) {
    if (met && (item->m_condFlags02 & 4) && m_actorBackPtrF0->GetOwner() != nullptr) {
        m_actorBackPtrF0->GetOwner()->m_flags54 |= 0x80000000;
    }
}

int BsaRunner::RunCondition(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaConditionItem* item = section->GetItem<BsaConditionItem>(index);
    int met = 0;
    switch (static_cast<std::int16_t>(item->m_condType00)) {
    case 0:
        met = 1;
        break;
    case 1:
    case 2:
        met = (m_runnerFlags18 >> 4) & 1;
        break;
    case 6:
        met = ~(m_runnerFlags18 >> 4) & 1;
        break;
    case 3:  // meets the stage
        if (!(m_runnerFlags18 & 0x40)) {
            Eva::EmVector normal;
            Eva::EmVector hit;
            Actor* actor = m_actorBackPtrF0;
            met = sub_1401441c0(&actor->m_prevPos40, actor->vf11(), 0x1f, &hit, &normal);
        }
        break;
    case 4:  // near the target
        if (!(m_runnerFlags18 & 0x40)) {
            Mob* owner = m_actorBackPtrF0->GetOwner();
            if (owner == nullptr) break;
            Eva::EmVector pos = Eva::EmMathConst::vZero;
            if (!MobStateUtil::GetTargetPos(owner, &pos)) break;
            Mob* target = m_actorBackPtrF0->m_target3d0;
            if (BattleUtil::IsInBattle(target)) {
                pos = target->m_pos1a70;
                if (static_cast<unsigned int>(target->m_mode40 - 1) <= 1 || target->GetFormKind() == 12) {
                    if (static_cast<unsigned int>(owner->m_sub1fd0.m_target_mode164) <= 1 && owner->m_sub1fd0.m_target050 != nullptr) {
                        pos = owner->m_sub1fd0.GetPos();
                    }
                }
            }
            met = Length(pos - *m_actorBackPtrF0->vf11()) <= item->m_matchValue08;
            MarkOwner(item, met);
        }
        break;
    case 5:  // its time runs at another speed
        if (m_runnerFlags18 & 4) {
            if ((item->m_condFlags02 & 8) && !(item->m_matchValue08 == m_timeScale150)) break;
            m_runnerFlags18 &= ~4u;
            met = 1;
        }
        break;
    case 7:
        m_nextEntry28a = item->m_next04;
        break;
    case 8: {  // the state of the fighter
        Mob* owner = m_actorBackPtrF0->GetOwner();
        if (owner == nullptr) break;
        if ((item->m_condFlags02 & 0x40) && MobStateUtil::IsDamageState(owner->m_sub11d0.m_state3f0)) met = 1;
        if ((item->m_condFlags02 & 0x80) && static_cast<unsigned int>(owner->m_sub11d0.m_state3f0 - 0x15) <= 1) met = 1;
        if ((item->m_condFlags02 & 0x100) && owner->Func0CFFE0()) {
            MobStatsB0 stats = owner->m_stats0b0;
            if (stats.m_hp0bc <= 1.0f) met = 1;
        }
        if ((item->m_condFlags02 & 0x200) && owner->vf62()) met = 1;
        if (item->m_condFlags02 & 0x400) {
            if (static_cast<unsigned int>(m_skillSlot118) > 8) {
                met = 1;
            } else {
                const std::vector<Actor*>& shots = reinterpret_cast<const std::vector<Actor*>&>(owner->m_vec18a0[m_skillSlot118]);
                if (shots.size() < 1 || shots[0] == nullptr) met = 1;
            }
        }
        if ((item->m_condFlags02 & 0x800) && (m_runnerFlags18 & 0x1000000)) {
            m_runnerFlags18 &= ~0x1000000u;
            met = 1;
        }
        break;
    }
    case 9:  // near the fighter
        if (!(m_runnerFlags18 & 0x40)) {
            Mob* owner = m_actorBackPtrF0->GetOwner();
            if (owner == nullptr) break;
            const Eva::EmVector pos = owner->m_pos1a70;
            met = Length(pos - *m_actorBackPtrF0->vf11()) <= item->m_matchValue08;
            MarkOwner(item, met);
        }
        break;
    case 10:
        met = (m_runnerFlags18 >> 25) & 1;
        break;
    case 11:
        if (m_runnerFlags18 & 0x4000000) met = 1;
        break;
    }
    Core::MainSystem* system = Core::MainSystem::GetInstancePtr();
    if (system != nullptr) {
        Core::MainSystemSub58* online = &system->m_sub58;
        if (online != nullptr && online->Func0431E0() == -1 && !m_actorBackPtrF0->IsLocalControlled()) met = 0;
    }
    if (met) {
        if (!(item->m_condFlags02 & 1)) m_actorBackPtrF0->vf06(item->m_next04);
        if (!(item->m_condFlags02 & 2)) {
            const int step = m_currentTime28 == m_previousTime2c ? 0x10000 : m_currentTime28 - m_previousTime2c;
            m_previousTime2c = (item->m_frame06 << 16) - step;
            m_currentTime28 = item->m_frame06 << 16;
            const int first = m_currentTime28 - static_cast<int>(1.0f / Common::GetNominalFrameRate() * 60.0f * 65536.0f);
            if (m_previousTime2c < first) m_previousTime2c = first;
            m_loops34 = 0;
            m_unk30 = m_currentTime28;
        }
        if (item->m_condFlags02 & 0x20) {
            // The shot moves to the second list of the fighter.
            Actor* actor = m_actorBackPtrF0;
            Mob* owner = actor->GetOwner();
            if (owner != nullptr && static_cast<unsigned int>(m_skillSlot118) <= 8) {
                const int slot = m_skillSlot118;
                std::vector<Actor*>* shots = reinterpret_cast<std::vector<Actor*>*>(owner->m_vec18a0);
                for (std::vector<Actor*>::iterator it = shots[slot].begin(); it != shots[slot].end(); ++it) {
                    Actor* shot = *it;
                    if (shot == actor) {
                        reinterpret_cast<std::vector<Actor*>&>(owner->m_vec1978[slot]).push_back(shot);
                        break;
                    }
                }
            }
        }
    }
    return met != 0;
}

int BsaRunner::RunEffectEnd(const BsaSectionHeader* section, unsigned int index, const int* time) {
    int mode = 0;
    short node = 0;
    const BsaEffectEndItem* item = section->GetItem<BsaEffectEndItem>(index);
    if (item != nullptr) {
    MobVfxParam param;
    param.m_effectId00 = item->m_effect04;
    param.m_owner08 = &m_ownerF8;
    if (item->m_flags08 & 1) {
        node = item->m_node06;
        mode = (item->m_flags08 >> 2) & 1;
        if (item->m_flags08 & 8) mode |= 2;
        if (item->m_flags08 & 0x10) mode |= 4;
    }
    Vfx::Manager::GetInstancePtr()->Func963C00(&param, item->m_type02, item->m_id00, mode, node);
    }
    return 0;
}

int BsaRunner::RunClash(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaClashItem* item = section->GetItem<BsaClashItem>(index);
    Mob* owner = m_actorBackPtrF0->GetOwner();
    if (m_runnerFlags18 & 0x80) return 0;
    if (!(m_runnerFlags18 & 0x100)) {
        HitAttackVolume attack;
        attack.m_isShotDC = 0;
        GetItemShape(&attack.m_shape00, item);
        attack.m_priority70 = -1;
        attack.m_hitId74 = GetHitId(&m_hits208, index);
        attack.m_layer78 = Hit::GetGuardShotLayer(owner);
        attack.m_ownerMobSlot7c = m_actorBackPtrF0->GetOwner()->m_index44;
        attack.m_onHitCallback80 = HandleClash;
        attack.m_callbackUserData88 = this;
        attack.m_userPtr90 = const_cast<BsaClashItem*>(item);
        attack.m_bdmBank98 = 3;
        attack.m_bdmEntryId9c = -1;
        attack.m_bcmEntryIndexA0 = GetInputIndex();
        attack.m_damageScaleA8 = 0.0f;
        attack.m_hitFlagsB4 = 0;
        attack.m_shotOwnerB8 = m_category20;
        attack.m_shotIndexBC = m_id24;
        attack.m_bsaEntryIndexC0 = m_actorBackPtrF0->vf32();
        attack.m_bsaHitboxIndexC4 = index;
        attack.m_unkC8 = m_actorBackPtrF0->vf33();
        attack.m_unkCC = m_actorBackPtrF0->vf18() != 0;
        attack.m_unkCE = m_unk288;
        if (m_runnerFlags18 & 0x80000) reinterpret_cast<unsigned int&>(attack.m_padD4) |= 1;
        Hit::GetInstancePtr()->AddAttack(attack, 0);
    }
    return 0;
}

int BsaRunner::RunHp(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaHpItem* item = section->GetItem<BsaHpItem>(index);
    if (item == nullptr) return 0;
    float value = item->m_value00;
    if (item->m_flags04 & 2) {
        if (item->m_flags04 & 4) value *= m_actorBackPtrF0->vf29() * 0.01f;
        if (item->m_flags04 & 1) value += m_actorBackPtrF0->vf29();
        m_actorBackPtrF0->vf27(value);
    } else {
        if (item->m_flags04 & 4) value *= m_actorBackPtrF0->vf29() * 0.01f;
        if (item->m_flags04 & 1) value += m_actorBackPtrF0->vf28();
        m_actorBackPtrF0->vf26(value);
    }
    return 0;
}

int BsaRunner::RunMotion(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaFrames* frames = section->GetFrames(index);
    const BsaMotionItem* item = section->GetItem<BsaMotionItem>(index);
    const short length = item->m_end04 - item->m_start02;
    const short duration = frames->m_last02 - frames->m_first00;
    m_motionD0 = item->m_id00;
    const int rate = static_cast<int>((static_cast<__int64>(length << 16) << 16) / (duration << 16));
    m_motionTimeD4 = static_cast<int>((static_cast<__int64>(rate) * (*time - (frames->m_first00 << 16))) >> 16) +
                     (item->m_start02 << 16);
    return 0;
}

int BsaRunner::RunScreen(const BsaSectionHeader* section, unsigned int index, const int* time) {
    Pe::Manager* manager = Pe::Manager::GetInstancePtr();
    const BsaScreenItem* item = section->GetItem<BsaScreenItem>(index);
    Eva::EmVector pos = m_actorBackPtrF0->m_prevPos40;
    if (item->m_node02 >= 0) m_ownerF8.vf03(&pos, m_actorBackPtrF0->GetBoneNodeIndex(item->m_node02));
    Eva::EmVector position = pos;
    position = position + Eva::EmVector(item->m_offset0c[0], item->m_offset0c[1], item->m_offset0c[2], 1.0f);
    Pe::EffectParam param;
    param.screen = 0;
    param.value3c = -1;
    param.id = item->m_id00;
    param.owner = &m_ownerF8;
    param.bone = item->m_node02;
    param.position = position;
    param.file = nullptr;
    Mob* owner = m_actorBackPtrF0->GetOwner();
    if (owner != nullptr) {
        Core::MainSystem* system = Core::MainSystem::GetInstancePtr();
        if (system != nullptr && system->IsSplitScreen()) {
            unsigned int screens = 1;
            Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
            if (pass != nullptr) {
                Common::GameRenderPassStateMgr* state = pass->GetGRPStateMgr();
                if (state != nullptr) screens = state->GetRenderingScreenNum();
            }
            param.screen = static_cast<unsigned int>(owner->m_index44) % screens;
        }
    }
    manager->Play(param);
    return 0;
}

int BsaRunner::RunSound(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaSoundItem* item = section->GetItem<BsaSoundItem>(index);
    int kind = 0;
    if (item->m_cue04 >= 0) {
        switch (item->m_bank00) {
        case 0:
            kind = 0;
            break;
        case 1:
            kind = 2;
            break;
        case 2:
            kind = 4;
            break;
        case 3:
            kind = 10;
            break;
        }
    }
    if (m_fromNet294 != 0) {
        void* quest = g_1415681b8;
        if (quest != nullptr) {
            if (item->m_flags02 & 0x1000) {
                sub_1402553d0(quest, kind, item->m_cue04, m_actorBackPtrF0->vf11(), m_actorBackPtrF0->vf12(), item->m_flags02, m_netFlags298);
            } else {
                sub_1402553d0(quest, kind, item->m_cue04, m_actorBackPtrF0->vf11(), m_actorBackPtrF0->vf12(), 0, m_netFlags298);
            }
        }
        return 0;
    }
    Mob* owner = m_actorBackPtrF0->GetOwner();
    if (owner != nullptr) {
        MobSound* sound = owner->GetSound();
        if (sound != nullptr) {
            sound->m_skillSlot178 = m_skillSlot118;
            if (item->m_flags02 & 0x1000) {
                sound->Play(kind, item->m_cue04, item->m_flags02);
            } else if (item->m_flags02 & 0x2000) {
                sound->StopSkill(kind, item->m_cue04, m_skillSlot118);
            } else {
                sound->Play(kind, item->m_cue04, 0);
            }
            sound->m_skillSlot178 = -1;
        }
    }
    return 0;
}

int BsaRunner::RunMove(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaMoveItem* item = section->GetItem<BsaMoveItem>(index);
    if (item->m_flags02 & 0x1000) {
        m_homingAngle40 = item->m_speed04;
        m_turnRate80.x = item->m_turnRate14[0];
        m_turnRate80.y = item->m_turnRate14[1];
        m_turnRate80.z = item->m_turnRate14[2];
        m_turnAtOnce28c = 1;
        m_runnerFlags18 |= 0x800000;
        m_node290 = item->m_node01 - 1;
        return 0;
    }
    if (item->m_flags02 & 0x800) m_actorBackPtrF0->RefreshTarget();
    if (item->m_flags02 & 2) {
        m_homingAngle40 = item->m_speed04;
        m_turnRate80.x = item->m_turnRate14[0];
        m_turnRate80.y = item->m_turnRate14[1];
        m_turnRate80.z = item->m_turnRate14[2];
        m_runnerFlags18 |= 0x10000;
        m_node290 = item->m_node01 - 1;
        return 0;
    }
    if (item->m_flags02 & 4) {
        m_turnRate80 = Eva::EmMathConst::vZero;
        m_runnerFlags18 &= ~0x10000u;
        return 0;
    }
    if (item->m_flags02 & 8) {
        m_speed3c = item->m_speed04;
        m_runnerFlags18 |= 0x20000;
        return 0;
    }
    if (item->m_flags02 & 0x10) {
        m_runnerFlags18 &= ~0x20000u;
        m_speed3c = 0.0f;
        return 0;
    }
    if (!m_actorBackPtrF0->IsLocalControlled()) return 0;
    Eva::EmVector dir = *m_actorBackPtrF0->vf12();
    if (item->m_flags02 & 1) dir = Eva::EmVector(item->m_dir08[0], item->m_dir08[1], item->m_dir08[2], 0.0f);
    if (item->m_flags02 & 0x20) {
        // To a point as the shot sees it.
        Eva::EmMatrix world = m_actorBackPtrF0->m_worldMat80;
        const Eva::EmVector base = world.Row(3);
        world.Row(3) = Eva::EmMathConst::vW;
        Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
        Eva::EmVector offset;
        offset.x = item->m_dir08[0];
        offset.y = item->m_dir08[1];
        offset.z = item->m_dir08[2];
        offset.w = 1.0f;
        Eva::EmMatrix turn = Eva::EmMathConst::mIdentity;
        turn.m[0][0] = -1.0f;
        turn.m[0][2] = -2.4335927e-08f;
        turn.m[2][0] = 2.4335927e-08f;
        turn.m[2][2] = -1.0f;
        turn.Row(3) = Eva::EmMathConst::vW;
        sub_140079ff0(&matrix, &offset);
        PostMultiplyMatrix(&matrix, &turn);
        PostMultiplyMatrix(&matrix, &world);
        sub_140079ff0(&matrix, &base);
        dir = Transform(Eva::EmMathConst::vW, matrix) - base;
    }
    if (item->m_flags02 & 0x400) {
        // To where the fighter looks.
        Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
        const Eva::EmVector base = m_actorBackPtrF0->m_worldMat80.Row(3);
        const Eva::EmVector look = m_actorBackPtrF0->GetOwner()->GetDir();
        sub_140079ff0(&matrix, &look);
        sub_140079ff0(&matrix, &base);
        dir = Transform(Eva::EmMathConst::vW, matrix) - base;
    }
    if (item->m_flags02 & 0xc0) {
        // Away from the direction by an angle that chance picks.
        Mob* owner = m_actorBackPtrF0->GetOwner();
        if (owner != nullptr) {
            float rate = 1.0f;
            if (item->m_flags02 & 0x40) {
                Eva::EmVector pos = Eva::EmMathConst::vZero;
                rate = 0.0f;
                if (MobStateUtil::GetTargetPos(owner, &pos)) {
                    Mob* target = m_actorBackPtrF0->m_target3d0;
                    if (target != nullptr && BattleUtil::IsInBattle(target) &&
                        (static_cast<unsigned int>(target->m_mode40 - 1) <= 1 || target->GetFormKind() == 12)) {
                        pos = owner->m_sub1fd0.GetPos();
                    }
                    const float nearest = item->m_farDistance20;
                    const float farthest = item->m_nearDistance24;
                    float distance = Length(pos - *m_actorBackPtrF0->vf11());
                    distance = distance < farthest ? farthest : (std::min)(distance, nearest);
                    if (nearest > farthest) rate = (distance - farthest) / (nearest - farthest);
                }
            }
            Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
            Eva::EmRandom& random = owner->m_rand0a0;
            const float most = item->m_maxAngle28 * 0.017453292f * rate;
            const float least = item->m_minAngle2c * 0.017453292f * rate;
            Eva::EmVector angles = Eva::EmMathConst::vZero;
            float angle = static_cast<float>(random.GetInt() % 100) * 0.01f * (most - least) + least;
            const float share = static_cast<float>(random.GetInt() % 100) * 0.01f;
            angles.x = share * angle;
            if (!(random.GetInt() & 1)) angle = -angle;
            angles.y = (1.0f - share) * angle;
            if ((item->m_flags02 & 0x80) && rand() % 2 == 0) angles.x = -angles.x;
            SetRotationXYZ(&matrix, angles.x, angles.y, angles.z);
            Eva::EmMatrix world;
            world.Row(0) = m_actorBackPtrF0->m_worldMat80.Row(0);
            world.Row(1) = m_actorBackPtrF0->m_worldMat80.Row(1);
            world.Row(2) = m_actorBackPtrF0->m_worldMat80.Row(2);
            world.Row(3) = Eva::EmMathConst::vZero;
            dir = Transform(-Eva::EmMathConst::vZ, Multiply(matrix, world));
        }
    }
    if ((item->m_flags02 & 0x100) && m_actorBackPtrF0->GetOwner() != nullptr) {
        m_lookRate180 = item->m_speed04;
        m_runnerFlags18 |= 0x200000;
        m_node290 = item->m_node01 - 1;
    }
    if (item->m_flags02 & 0x200) m_runnerFlags18 &= ~0x200000u;
    dir = Scale(dir, item->m_speed04);
    switch (item->m_mode00) {
    case 0:
        m_velocity60 = dir;
        break;
    case 1:
        m_velocity60 = dir + m_velocity60;
        break;
    case 2:
        m_acceleration70 = dir;
        break;
    case 3:
        m_acceleration70 = m_acceleration70 + dir;
        break;
    case 4:
        m_velocity60 = Eva::EmMathConst::vZero;
        m_acceleration70 = Eva::EmMathConst::vZero;
        break;
    }
    return 0;
}

int BsaRunner::RunReflect(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaReflectItem* item = section->GetItem<BsaReflectItem>(index);
    if (item != nullptr) {
    Mob* owner = m_actorBackPtrF0->GetOwner();
    if (item->m_mode00 == 0) {
        const int id = m_actorBackPtrF0->vf30();
        const int id2 = m_actorBackPtrF0->vf31();
        const short level = static_cast<short>(item->m_level04);
        const int super = static_cast<unsigned char>(item->m_super08) != 0;
        int ultimate = 0;
        int awoken = 0;
        switch (static_cast<unsigned char>(item->m_kind0c)) {
        case 0:
            ultimate = 0;
            awoken = 0;
            break;
        case 1:
            ultimate = 1;
            break;
        case 2:
            awoken = 1;
            break;
        case 3:
            awoken = 1;
            ultimate = 1;
            break;
        }
        owner->StartReflect(id, id2, item->m_scale10, level, super, ultimate, awoken, static_cast<unsigned char>(item->m_value14) != 0);
    } else if (item->m_mode00 == 1) {
        owner->StopReflect(1);
    }
    }
    return 0;
}

int BsaRunner::RunTime(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaTimeItem* item = section->GetItem<BsaTimeItem>(index);
    if (item == nullptr) return 0;
    if (item->m_mode0c >= 1) {
        dat_14157f960->SetSpeedScale(item->m_category04, item->m_id08, m_actorBackPtrF0->GetOwner(), item->m_scale00, item->m_duration10);
    } else {
        dat_14157f960->SetTimeScale(item->m_category04, item->m_id08, m_actorBackPtrF0->GetOwner(), item->m_scale00, item->m_duration10);
    }
    return 0;
}

int BsaRunner::RunLevel(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaLevelItem* item = section->GetItem<BsaLevelItem>(index);
    if (item == nullptr) return 0;
    if (item->m_clear06 == 0) {
        m_actorBackPtrF0->GetOwner()->AddSkillLevel(item->m_id00, item->m_kind02, item->m_amount04);
    } else {
        m_actorBackPtrF0->GetOwner()->ClearList6678(item->m_id00, item->m_kind02);
    }
    return 0;
}

int BsaRunner::RunEffectStart(const BsaSectionHeader* section, unsigned int index, const int* time) {
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    const BsaEffectStartItem* item = section->GetItem<BsaEffectStartItem>(index);
    MobVfxParam param;
    Eva::EmVector pos = m_actorBackPtrF0->m_prevPos40;
    pos.w = 1.0f;
    if (item->m_node06 >= 0) m_ownerF8.vf03(&pos, m_actorBackPtrF0->GetBoneNodeIndex(item->m_node06));
    Eva::EmVector position = pos;
    position = position + Eva::EmVector(item->m_offset0c[0], item->m_offset0c[1], item->m_offset0c[2], 1.0f);
    param.m_effectId00 = item->m_effect04;
    param.m_owner08 = &m_ownerF8;
    param.m_pos10 = position;
    param.m_dir20 = m_actorBackPtrF0->m_prevDir60;
    if ((item->m_flags08 & 0x100) && m_actorBackPtrF0->GetOwner() != nullptr) param.m_owner08 = &m_actorBackPtrF0->GetOwner()->m_vfx9e0;
    manager->Play(&param, item->m_type00, item->m_id02, item->m_flags08, -1, -1);
    return 0;
}

int BsaRunner::RunSpecial(const BsaSectionHeader* section, unsigned int index, const int* time) {
    const BsaSpecialItem* item = section->GetItem<BsaSpecialItem>(index);
    HitShape shape;
    std::memset(&shape, 0, sizeof(shape));
    GetItemShape(&shape, item);
    HitAttackVolume attack(shape);
    attack.m_hitId74 = GetHitId(&m_hits248, index);
    int layer = Hit::GetSpecialLayer36_37(m_actorBackPtrF0->GetOwner());
    if (m_fromNet294 != 0) layer = 0x37;
    attack.m_layer78 = layer;
    attack.m_ownerMobSlot7c = m_actorBackPtrF0->GetOwner()->m_index44;
    attack.m_onHitCallback80 = HandleSpecial;
    attack.m_callbackUserData88 = this;
    attack.m_userPtr90 = const_cast<BsaSpecialItem*>(item);
    attack.m_bdmEntryId9c = -1;
    if (m_fromNet294 != 0) attack.m_hitFlagsB4 |= 0x40000;
    if ((m_runnerFlags18 & 0x80000) || attack.m_shape00.m_type00 == 1) reinterpret_cast<unsigned int&>(attack.m_padD4) |= 1;
    Hit::GetInstancePtr()->AddAttack(attack, 0);
    return 0;
}

// An effect in the damage entry of a clash.
struct ClashEffect {
    std::int16_t m_effect00;  // -1 for none
    std::int16_t m_id02;
    std::int8_t m_type04;
    std::uint8_t m_pad05[3];
};
static_assert(sizeof(ClashEffect) == 0x08, "ClashEffect size");

inline float Saturate(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

inline int HasKey(const std::vector<int>& keys, int key) {
    for (std::vector<int>::const_iterator it = keys.begin(); keys.end() != it; ++it) {
        if (*it == key) return 1;
    }
    return 0;
}

// A direction of any heading, from 30 degrees down to straight up.
inline Eva::EmVector RandomUpward(const Eva::EmRandom& random) {
    const float up = random.GetFlt() * 1.5f - 0.5f;
    const float side = sqrtf(1.0f - up * up);
    const float angle = random.GetFlt() * 6.28318548f;
    Eva::EmVector dir(cosf(angle) * side, up, sinf(angle) * side, 0.0f);
    Normalize(dir);
    return Eva::EmVector(dir);
}

// 0x140259d20: a volume of RunHit has met a fighter, another shot or an action
// that works on shots. m_hits30 and the entry that follows use what it leaves in
// m_attrD8 and in the flags of the runner. The damage is not done here (Hit
// queues it for the fighter): a return before the hit counts means that the
// shot flies on.
void BsaRunner::HandleHit(void* data, const HitResultEntry* hit) {
    BsaRunner* runner = static_cast<BsaRunner*>(data);
    if (!BattleUtil::IsInBattle(hit->m_defender40) || runner == nullptr) return;
    switch (hit->m_attackerLayer38) {
    case HIT_LAYER_SHOT_PLAYER:
    case HIT_LAYER_SHOT_ENEMY:
    case 0x25:
    case HIT_LAYER_AUX_34:
    case HIT_LAYER_AUX_35:
        if (hit->m_attacker48 != nullptr && hit->m_attacker48->IsUntouchable()) return;
        break;
    }
    const BsaHitItem* item = static_cast<const BsaHitItem*>(hit->m_defenderUserPtr58);
    if (item == nullptr) return;
    // A volume of an action (flag 0x100) whose strength is not less ends the shot.
    if (hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_2A || hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_2B) {
        if (hit->m_unk8e >= item->m_power32) runner->Cancel(0);
        return;
    }
    // One that takes shots in (flag 0x10) gives its fighter ki, once per shot.
    if (hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_2C || hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_2D) {
        if (hit->m_unk8e < item->m_power32) return;
        if (!(runner->m_entryFlags1c & 0x800)) runner->Cancel(0);
        Actor* actor = runner->m_actorBackPtrF0;
        if (actor->m_actorFlags3e0 & SHOT_FLAG_ABSORBED) return;
        actor->m_actorFlags3e0 |= SHOT_FLAG_ABSORBED;
        Mob* absorber = hit->m_attacker48;
        if (absorber == nullptr || runner->m_bdmData08 == nullptr) return;
        const MobHitTable* table = MobFindHitTable(runner->m_bdmData08, item->m_lastDamage3e);
        if (table != nullptr) absorber->AddKi(static_cast<float>(table->m_entries[1].m_damage04), 0);
        return;
    }
    if ((hit->m_attackerLayer38 == HIT_LAYER_SHOT_PLAYER || hit->m_attackerLayer38 == HIT_LAYER_SHOT_ENEMY ||
         hit->m_attackerLayer38 == HIT_LAYER_AUX_34 || hit->m_attackerLayer38 == HIT_LAYER_AUX_35) && hit->m_attacker48 != nullptr) {
        Mob* mob = hit->m_attacker48;
        // The statuses 6 and 7 end a beam at once.
        if ((runner->m_entryFlags1c & 0x10) && (mob->vf77(-1) == 6 || mob->vf77(-1) == 7)) {
            runner->Cancel(1);
            return;
        }
        // Flies on past a fighter in one of these statuses, unless bit 31 of the
        // damage entry for the side that it comes from says that it hits him too.
        if (mob->vf77(-1) == 0xe || mob->vf77(-1) == 0x14 || mob->vf77(-1) == 0x15 || mob->vf77(-1) == 0x19) {
            const Eva::EmVector dir = -hit->m_hitDir10;
            const int side = BattleUtil::GetHitSide(mob, reinterpret_cast<const MobHitRecord*>(hit), &dir);
            if (static_cast<unsigned int>(side) > 9) return;
            const MobHitTable* table = MobFindHitTable(runner->m_bdmData08, runner->GetDamageId(item));
            if (table == nullptr) return;
            if (static_cast<int>(table->m_entries[side].m_flags64) >= 0) return;
        }
        if ((mob->m_flags58 & 0x100) && mob->GetFormKind() == 0xe) return;
        if (item->m_power32 <= 95) {
            if (mob->m_flags58 & 0x2000000) return;
            if ((mob->m_flags5c & 0x100) || mob->IsLowHealthFlag10() || mob->IsLowHealthFlag200()) {
                if (!mob->Func0CFFE0()) return;
            }
        }
        if (mob->m_flags5c & 0x1000) return;
        // Skills that reflect or counter shots up to a strength, each for some
        // kinds of skills (slots 0 to 3 super, 4 and 5 ultimate, 7 evasive).
        int reflected = 0;
        if ((mob->m_flags5c & 0x1000000) && item->m_power32 <= mob->GetCounter16Level()) {
            switch (runner->m_skillSlot118) {
            case 0:
            case 1:
            case 2:
            case 3:
                reflected = mob->Counter16Super();
                break;
            case 4:
            case 5:
                reflected = mob->Counter16Ultimate();
                break;
            case 7:
                reflected = 1;
                break;
            }
        }
        if (!reflected && (mob->m_flags60 & 4) && item->m_power32 <= mob->GetReflectLevel()) {
            switch (runner->m_skillSlot118) {
            case 0:
            case 1:
            case 2:
            case 3:
                reflected = mob->ReflectsSuper();
                break;
            case 4:
            case 5:
                reflected = mob->ReflectsUltimate();
                break;
            case 6:
            case 8:
                break;
            case 7:
            default:
                reflected = 1;
                break;
            }
        }
        if (!reflected && (mob->m_flags60 & 0x100) && item->m_power32 <= mob->GetCounter18Level()) {
            switch (runner->m_skillSlot118) {
            case 0:
            case 1:
            case 2:
            case 3:
                reflected = mob->Counter18Super();
                break;
            case 4:
            case 5:
                reflected = mob->Counter18Ultimate();
                break;
            case 7:
                reflected = 1;
                break;
            }
        }
        if (reflected) {
            if (runner->m_attrD8[item->m_attr31].m_unk04 == 0) runner->Cancel(0);
            runner->m_attrD8[item->m_attr31].m_unk04 = 1;
            return;
        }
    }
    // The hit counts. The shot stops for the frames of the damage entry, but
    // not against a perfect guard.
    const void* file = runner->m_bdmData08;
    if (file == nullptr) return;
    const MobHitTable* table = MobFindHitTable(file, runner->GetDamageId(item));
    if (table != nullptr && !(hit->m_attacker48 != nullptr && hit->m_attacker48->m_sub11d0.m_state3f0 == MOB_STATE_JUST_GUARD)) {
        runner->m_wait38 = table->m_entries[0].m_stop30 << 16;
    }
    // Without flag 0x10 the shot goes back to the contact, so that a fast one is
    // not drawn behind what it hit. Of several contacts the farthest one counts;
    // FollowOwner does the step.
    if (!(runner->m_entryFlags1c & 0x10)) {
        Actor* actor = runner->m_actorBackPtrF0;
        const Eva::EmVector end = *actor->vf11();
        const Eva::EmVector toHit = hit->m_hitPos00 - actor->m_prevPos40;
        const Eva::EmVector toEnd = end - actor->m_prevPos40;
        if (Dot(toHit, toEnd) > 0.0f) {
            const float rate = Saturate(1.0f / Length(toEnd) * Length(toHit));
            if (rate > runner->m_contactRate10c) runner->m_contactRate10c = rate;
        }
    }
    runner->m_runnerFlags18 |= 0x10;
    if (item->m_attr31 < 0) return;
    // Two shots have met. The stronger one goes on after its stop, and the contact
    // is none of its hits. Two equal ones pass each other if one of them was
    // deflected (m_unk8e says so for the other one). Else the shot has lost: it
    // keeps the place, and its strength if the other one is below 1500, for the
    // end of the entry.
    if (hit->m_attackerLayer38 == HIT_LAYER_GUARD_PLAYER || hit->m_attackerLayer38 == HIT_LAYER_GUARD_ENEMY) {
        Actor* actor = runner->m_actorBackPtrF0;
        if (actor != nullptr) {
            if (actor->vf16()) actor->vf25(hit);
            runner->m_clashPower120 = item->m_power32;
            const BsaHitItem* other = static_cast<const BsaHitItem*>(hit->m_attackerUserPtr60);
            if (other != nullptr) {
                if (item->m_power32 > other->m_power32) {
                    runner->m_clashPower120 = 0;
                    return;
                }
                if (item->m_power32 == other->m_power32 && (actor->vf23() || hit->m_unk8e > 0)) {
                    runner->m_clashPower120 = 0;
                    return;
                }
                if (item->m_power32 < other->m_power32 && other->m_power32 >= 1500) runner->m_clashPower120 = 0;
            }
            runner->m_clashPos130 = hit->m_hitPos00;
            runner->m_runnerFlags18 |= 0x20;
        }
    }
    const int hadContact = runner->m_attrD8[item->m_attr31].m_unk04;
    runner->m_attrD8[item->m_attr31].m_unk04 = 1;
    if (!(runner->m_runnerFlags18 & 0x20) && !hadContact && item->m_power32 == 95 && hit->m_defender40 != nullptr) {
        Core::BtlStats::GetInstancePtr()->Add8B8(hit->m_defender40->m_index44);
    }
}

// 0x14025a420: the body of the shot (RunClash) has met a melee attack or an
// action that deflects shots. From a strength of 100 on it can not be deflected.
void BsaRunner::HandleClash(void* data, const HitResultEntry* hit) {
    BsaRunner* runner = static_cast<BsaRunner*>(data);
    if (!BattleUtil::IsInBattle(hit->m_defender40) || runner == nullptr) return;
    Actor* actor = runner->m_actorBackPtrF0;
    if (actor == nullptr) return;
    const BsaClashItem* item = static_cast<const BsaClashItem*>(hit->m_defenderUserPtr58);
    if (item == nullptr) return;
    const MobHitTable* table = MobFindHitTable(runner->m_bdmData08, item->m_hitTable34);
    if (table != nullptr) {
        Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
        const ClashEffect* effects = reinterpret_cast<const ClashEffect*>(&table->m_entries[5].m_value10);
        for (int i = 0; i < 3; i++) {
            const ClashEffect& effect = effects[i];
            if (effect.m_effect00 < 0) continue;
            MobVfxParam param;
            param.m_effectId00 = effect.m_effect00;
            param.m_owner08 = &runner->m_ownerF8;
            param.m_pos10 = hit->m_hitPos00;
            param.m_dir20 = hit->m_hitDir10;
            manager->Play(&param, effect.m_type04, effect.m_id02, 0, -1, -1);
        }
    }
    // A melee attack takes from the strength of a shot that has one.
    switch (hit->m_attackerLayer38) {
    case HIT_LAYER_ATTACK_PLAYER:
    case HIT_LAYER_ATTACK_ENEMY:
        if (actor->vf16()) actor->vf25(hit);
        break;
    }
    Mob* mob = hit->m_attacker48;
    if (mob != nullptr && item->m_power32 < 100) {
        int sendsBack = 0;
        int throwsOff = 0;
        if (hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_30 || hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_31) {
            // The deflecting move of the guard (action 0x102) does not send the same shot back twice.
            if (actor->vf23() && mob->m_sub11d0.m_bacId0b8 == 0x102) {
                throwsOff = 1;
            } else {
                sendsBack = 1;
            }
        }
        if (hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_2E || hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_2F) throwsOff = 1;
        if (sendsBack || throwsOff) {
            if (sendsBack) {
                // Ends this shot and starts a new one of the other fighter, straight
                // to the fighter who fired; one per key of a net shot.
                runner->m_runnerFlags18 |= 2;
                actor->vf24();
                Manager* manager = dat_14157f960;
                Eva::EmVector dir = hit->m_defender40->m_pos1a70 - hit->m_hitPos00;
                Normalize(dir);
                const int key = actor->vf33();
                if (key == -1 || !HasKey(reinterpret_cast<const std::vector<int>&>(mob->m_sub1888), key)) {
                    Actor* shot = manager->SpawnShot(0, -1, actor->vf32(), &hit->m_hitPos00, &dir, mob, nullptr, nullptr, 0, -1);
                    if (shot != nullptr) {
                        const int newKey = actor->vf33();
                        if (newKey != -1) reinterpret_cast<std::vector<int>&>(mob->m_sub1888).push_back(newKey);
                        shot->vf24();
                    }
                }
            } else {
                // Flies off in a random direction around the one of the contact, at
                // half speed. The old velocity, doubled, becomes the acceleration.
                const Eva::EmVector up = RandomUpward(runner->m_random170);
                Eva::EmQuat turn;
                sub_140096fa0(&turn, &Eva::EmMathConst::vY, &hit->m_hitDir10);
                Eva::EmMatrix matrix;
                MatrixFromQuat(&matrix, &turn);
                const Eva::EmVector dir = Rotate(up, matrix);
                runner->m_acceleration70 = Scale(runner->m_velocity60, 2.0f);
                runner->m_runnerFlags18 |= 0x100;
                runner->m_velocity60 = Scale(Scale(dir, Length(runner->m_velocity60)), 0.5f);
            }
            ++mob->m_sub11d0.m_deflections6ac;
            mob->m_sub11d0.m_absorbs6a8 = 1;
            {
                MobVfxParam param;
                param.m_effectId00 = 11;
                param.m_owner08 = &runner->m_ownerF8;
                param.m_dir20 = hit->m_hitDir10;
                param.m_pos10 = hit->m_hitPos00;
                Vfx::Manager::GetInstancePtr()->Play(&param, 0, 2, 0, -1, -1);
            }
            Core::BtlStats::GetInstancePtr()->Add8BC(mob->m_index44);
        }
    }
    // Ends in a move that swallows it.
    if (hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_32 || hit->m_attackerLayer38 == HIT_LAYER_SPECIAL_33) {
        Mob* catcher = hit->m_attacker48;
        if (catcher != nullptr && item->m_power32 < 100) {
            runner->m_runnerFlags18 |= 2;
            catcher->m_flags54 |= 0x40000000;
        }
    }
}

// The way a fighter faces.
inline Eva::EmMatrix RotationFromAngles(float pitch, float yaw, float roll) {
    Eva::EmMatrix out;
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    out.Row(0) = identity.Row(0);
    out.Row(1) = identity.Row(1);
    out.Row(2) = identity.Row(2);
    out.Row(3) = identity.Row(3);
    const float sp = sinf(pitch);
    const float cp = cosf(pitch);
    const float sy = sinf(yaw);
    const float cy = cosf(yaw);
    const float sr = sinf(roll);
    const float cr = cosf(roll);
    out.m[0][0] = sy * sp * sr + cr * cy;
    out.m[0][1] = sr * cp;
    out.m[0][2] = sr * sp * cy - cr * sy;
    out.m[1][0] = cr * sp * sy - sr * cy;
    out.m[1][1] = cr * cp;
    out.m[1][2] = cy * sp * cr + sr * sy;
    out.m[2][0] = sy * cp;
    out.m[2][1] = -sp;
    out.m[2][2] = cy * cp;
    return out;
}

// 0x14025aaf0: a fighter stands in a volume of RunSpecial.
void BsaRunner::HandleSpecial(void* data, const HitResultEntry* hit) {
    if (hit == nullptr) return;
    BsaRunner* runner = static_cast<BsaRunner*>(data);
    if (!BattleUtil::IsInBattle(hit->m_defender40) || runner == nullptr) return;
    const BsaSpecialItem* item = static_cast<const BsaSpecialItem*>(hit->m_defenderUserPtr58);
    if (item == nullptr) return;
    Mob* mob = hit->m_attacker48;
    if (mob == nullptr) return;
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    Vfx::IVfxOwner* owner = &mob->m_vfx9e0;
    const int plays = manager->Func963B70(owner, item->m_effect38, item->m_type30, item->m_id34, -1);
    const std::uint32_t flags = item->m_flags54;
    if (!plays) {
        runner->RemoveEffect(item, owner);
    } else if ((flags & 0x40) || ((~flags & 1) && Contains(runner->m_effects2a0, item) && Contains(runner->m_effects2a0[item], owner))) {
        runner->SetEffectTime(item, owner, 1);
        return;
    }
    if (item->m_type30 == 1 && !(flags & 1) && BattleUtil::IsOverVoid(mob)) return;
    if ((flags & 4) && !CameraManager::GetInstancePtr()->IsShown(mob)) return;
    if ((flags & 8) && !mob->IsLocalPlayer()) return;
    MobVfxParam param;
    if (flags & 0x10) {
        param.m_pos10 = Eva::EmVector(item->m_offset3c[0], item->m_offset3c[1], item->m_offset3c[2], 1.0f);
    } else {
        Eva::EmMatrix bone = Eva::EmMathConst::mIdentity;
        mob->m_body4d8->vf72(bone, item->m_node32);
        param.m_pos10 = Transform(Eva::EmVector(item->m_offset3c[0], item->m_offset3c[1], item->m_offset3c[2], 1.0f), bone);
    }
    param.m_effectId00 = item->m_effect38;
    param.m_owner08 = owner;
    if (flags & 0x20) {
        param.m_dir20 = Eva::EmVector(item->m_direction48[0], item->m_direction48[1], item->m_direction48[2], 1.0f);
    } else {
        param.m_dir20 = g_mob_forwardv;
        const Eva::EmMatrix facing = RotationFromAngles(mob->m_motion1cb0[2], mob->m_motion1cb0[0], mob->m_motion1cb0[4]);
        Eva::EmMatrix turn;
        SetRotationXYZ(&turn, item->m_direction48[0], item->m_direction48[1], item->m_direction48[2]);
        param.m_dir20 = TransformNormal(g_mob_forwardv, Multiply(facing, turn));
    }
    if (flags & 2) {
        param.m_dir20.y += mob->m_sub1fd0.m_slope308;
        Normalize(param.m_dir20);
    }
    runner->AddEffect(item, owner, 1);
    manager->Play(&param, item->m_type30, item->m_id34, item->m_flags54, -1, -1);
}

void BsaRunner::GetItemShape(HitShape* shape, const void* data) {
    const BsaVolumeItem* item = static_cast<const BsaVolumeItem*>(data);
    if (m_actorBackPtrF0 == nullptr || item == nullptr) return;
    m_runnerFlags18 &= ~0x80000u;
    Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
    if (item->m_flags04 & 4) {
        matrix.m[0][3] = m_actorBackPtrF0->vf11()->x;
    } else {
        matrix = m_actorBackPtrF0->m_worldMat80;
    }
    const Eva::EmVector offset = Rotate(Eva::EmVector(item->m_offset08[0], item->m_offset08[1], item->m_offset08[2], 0.0f), matrix);
    shape->m_pos10 = *m_actorBackPtrF0->vf11() + offset;
    shape->m_pos10.w = 0.0f;
    switch (item->m_shape00) {
    case 0:
        shape->m_type00 = 0;
        shape->m_size20.x = item->m_radius14;
        m_radius110 = item->m_radius14;
        break;
    case 1: {
        shape->m_type00 = 1;
        shape->m_size20.x = item->m_radius14;
        if (item->m_flags04 & 1) {
            Actor* actor = m_actorBackPtrF0;
            m_runnerFlags18 |= 0x80000;
            const float length = Length(*actor->vf11() - actor->m_basePos20) - item->m_radius14 * 0.5f;
            shape->m_axisX30 = Eva::EmMathConst::vW;
            shape->m_axisY40 = Eva::EmVector(0.0f, 0.0f, length, 1.0f);
        } else {
            shape->m_axisX30 = Eva::EmVector(item->m_capsule.m_from18[0], item->m_capsule.m_from18[1], item->m_capsule.m_from18[2], 1.0f);
            shape->m_axisY40 = Eva::EmVector(item->m_capsule.m_to24[0], item->m_capsule.m_to24[1], item->m_capsule.m_to24[2], 1.0f);
        }
        shape->m_axisX30 = Rotate(reinterpret_cast<const Eva::EmVector&>(shape->m_axisX30), matrix);
        shape->m_axisY40 = Rotate(reinterpret_cast<const Eva::EmVector&>(shape->m_axisY40), matrix);
        m_radius110 = item->m_radius14;
        // The ground under a beam gets marks.
        char* stage = reinterpret_cast<char*>(Core::MainSystem::GetInstancePtr()->m_stage4a68);
        if (stage != nullptr && stage + 0xb50 != nullptr) {
            MobSub6430* beam = &m_actorBackPtrF0->GetOwner()->m_sub6430;
            if (beam != nullptr && beam->m_hasBeam020 == 0) {
                reinterpret_cast<Eva::EmVector&>(beam->m_beamPos050) = *m_actorBackPtrF0->vf11();
                beam->m_hasBeam020 = 1;
                beam->m_beamRadius0b4 = m_radius110 + 4.0f;
                switch (m_actorBackPtrF0->GetOwner()->GetFormKind()) {
                case 0:
                case 8:
                    beam->m_beamRadius0b4 = m_radius110 + 4.5f;
                    break;
                case 1:
                case 9:
                    beam->m_beamRadius0b4 = m_radius110 + 5.0f;
                    break;
                case 2:
                case 3:
                    beam->m_beamRadius0b4 = m_radius110 + 5.5f;
                    break;
                default:
                    beam->m_beamRadius0b4 = m_radius110 + 4.0f;
                    break;
                }
            }
        }
        break;
    }
    case 2: {
        Eva::EmMatrix rotation;
        SetRotationXYZ(&rotation, item->m_box.m_angles20[0], item->m_box.m_angles20[1], item->m_box.m_angles20[2]);
        shape->m_type00 = 2;
        shape->m_size20.x = item->m_radius14;
        shape->m_size20.y = item->m_box.m_height18;
        shape->m_size20.z = item->m_box.m_depth1c;
        reinterpret_cast<Eva::EmMatrix&>(shape->m_axisX30) = Multiply(rotation, matrix);
        shape->m_origin60 = Eva::EmMathConst::vW;
        m_radius110 = item->m_box.m_height18;
        break;
    }
    }
}

void BsaRunner::Move(float step) {
    if (m_runnerFlags18 & 0x40000) {
        m_actorBackPtrF0->m_pos30 = m_redirectTarget50;
        m_redirectTarget50 = Eva::EmMathConst::vZero;
        m_runnerFlags18 &= ~0x40000u;
    } else {
        Eva::EmVector goal = Eva::EmMathConst::vZero;
        int isNode = 0;
        if (m_runnerFlags18 & 0x10000) {
            // Turns to the target, as long as that is in front of it.
            Mob* owner = m_actorBackPtrF0->GetOwner();
            if (owner != nullptr && MobStateUtil::GetTargetPos(owner, &goal)) {
                Mob* target = m_actorBackPtrF0->m_target3d0;
                if (target != nullptr && BattleUtil::IsInBattle(target)) {
                    if (static_cast<unsigned int>(target->m_mode40 - 1) <= 1 || target->GetFormKind() == 12) {
                        goal = owner->m_sub1fd0.GetPos();
                    } else {
                        const signed char node = m_node290;
                        goal = target->m_pos1a70;
                        if (static_cast<unsigned char>(node) <= 0x22 && target->GetBody() != nullptr) {
                            target->GetBody()->vf66(&goal, node);
                            isNode = 1;
                        }
                    }
                }
                Eva::EmVector dir = goal - *m_actorBackPtrF0->vf11();
                Normalize(dir);
                const float angle = acosf(Clamp(Dot(dir, *m_actorBackPtrF0->vf12()), -1.0f, 1.0f));
                if (Abs(angle) > m_homingAngle40 * 0.017453292f) m_runnerFlags18 &= ~0x10000u;
                if (m_runnerFlags18 & 0x10000) {
                    Eva::EmVector way = m_velocity60;
                    Eva::EmVector to = goal - *m_actorBackPtrF0->vf11();
                    if (!isNode) to.y += 1.0f;
                    to.w = 0.0f;
                    if (LengthSquared(way) > 0.1f && LengthSquared(to) > 0.1f) {
                        Normalize(way);
                        Normalize(to);
                        Eva::EmVector turn = m_turnRate80 * to;
                        if (step > 1.1920929e-07f) turn = Scale(Scale(turn, step), 60.0f);
                        way = way + turn;
                        Normalize(way);
                        m_velocity60 = Scale(way, Length(m_velocity60));
                    }
                }
            }
        }
        if (m_runnerFlags18 & 0x200000) {
            // Stands still and looks at the target.
            m_velocity60 = Eva::EmMathConst::vZero;
            m_acceleration70 = Eva::EmMathConst::vZero;
            m_followVelocity160 = Eva::EmMathConst::vZero;
            Mob* owner = m_actorBackPtrF0->GetOwner();
            if (owner != nullptr && MobStateUtil::GetTargetPos(owner, &goal)) {
                Mob* target = m_actorBackPtrF0->m_target3d0;
                if (target != nullptr && BattleUtil::IsInBattle(target)) {
                    if (static_cast<unsigned int>(target->m_mode40 - 1) <= 1 || target->GetFormKind() == 12) {
                        goal = owner->m_sub1fd0.GetPos();
                    } else {
                        goal = target->GetCenterPos();
                        const signed char node = m_node290;
                        if (static_cast<unsigned char>(node) <= 0x22 && target->GetBody() != nullptr) target->GetBody()->vf66(&goal, node);
                    }
                }
                Eva::EmVector dir = *m_actorBackPtrF0->vf12();
                const Eva::EmVector front = -Eva::EmMathConst::vZ;
                Eva::EmVector to = goal - *m_actorBackPtrF0->vf11();
                Normalize(dir);
                Normalize(to);
                Eva::EmQuat turn;
                Eva::EmQuat turnTo;
                sub_140096fa0(&turn, &front, &dir);
                sub_140096fa0(&turnTo, &front, &to);
                Slerp(turn, turnTo, m_lookRate180);
                Eva::EmMatrix matrix;
                MatrixFromQuat(&matrix, &turn);
                const Eva::EmVector look = Rotate(front, matrix);
                m_actorBackPtrF0->vf09(&look);
            }
        }
        if (m_runnerFlags18 & 0x800000) {
            // Comes back to the fighter.
            Mob* owner = m_actorBackPtrF0->GetOwner();
            if (owner != nullptr) {
                const signed char node = m_node290;
                goal = owner->m_pos1a70;
                if (static_cast<unsigned char>(node) <= 0x22 && owner->GetBody() != nullptr) {
                    owner->GetBody()->vf66(&goal, node);
                    isNode = 1;
                }
                if (m_turnAtOnce28c == 0) {
                    Eva::EmVector dir = goal - *m_actorBackPtrF0->vf11();
                    Normalize(dir);
                    const float angle = acosf(Clamp(Dot(dir, *m_actorBackPtrF0->vf12()), -1.0f, 1.0f));
                    if (Abs(angle) > m_homingAngle40 * 0.017453292f) m_runnerFlags18 &= ~0x800000u;
                }
                if (m_runnerFlags18 & 0x800000) {
                    Eva::EmVector way = m_velocity60;
                    Eva::EmVector to = goal - *m_actorBackPtrF0->vf11();
                    if (!isNode) to.y += 1.0f;
                    to.w = 0.0f;
                    if (LengthSquared(way) > 0.1f && LengthSquared(to) > 0.1f) {
                        Normalize(way);
                        Normalize(to);
                        if (m_turnAtOnce28c == 0) {
                            to = way + m_turnRate80 * to;
                            Normalize(to);
                        } else {
                            m_turnAtOnce28c = 0;
                        }
                        m_velocity60 = Scale(to, Length(m_velocity60));
                    }
                }
            }
        }
        m_velocity60 = m_velocity60 + Scale(m_acceleration70, step);
        if ((m_runnerFlags18 & 0x80000) && !m_actorBackPtrF0->IsLocalControlled()) step = 0.0f;
        const Eva::EmVector move = Scale(m_followVelocity160 + m_velocity60, step);
        m_actorBackPtrF0->vf07(&move);
    }
    if (LengthSquared(m_velocity60) > 0.001f) m_actorBackPtrF0->vf09(&m_velocity60);
}

void BsaRunner::FollowOwner() {
    if (m_contactRate10c > 0.0f) {
        Actor* actor = m_actorBackPtrF0;
        const Eva::EmVector way = Scale(*actor->vf11() - actor->m_prevPos40, m_contactRate10c);
        m_actorBackPtrF0->m_pos30 = m_actorBackPtrF0->m_prevPos40 + way;
        m_contactRate10c = 0.0f;
    }
    const Eva::EmVector* pos = m_actorBackPtrF0->vf11();
    m_actorBackPtrF0->m_prevPos40 = *pos;
    m_actorBackPtrF0->m_worldMat80.Row(3) = *pos;
    const Eva::EmVector* dir = m_actorBackPtrF0->vf12();
    m_actorBackPtrF0->m_prevDir60 = *dir;
    if (!(m_entryFlags1c & 0x100)) return;
    int isLoose = 0;
    Mob* owner = m_actorBackPtrF0->GetOwner();
    if (owner != nullptr) {
        if ((m_entryFlags1c & 0x1000) && MobStateUtil::IsDamageState(owner->m_sub11d0.m_state3f0)) isLoose = 1;
        if ((m_entryFlags1c & 0x2000) && owner->Func0CFFE0()) {
            MobStatsB0 stats = owner->m_stats0b0;
            if (stats.m_hp0bc <= 1.0f) isLoose = 1;
        }
        if ((m_entryFlags1c & 0x4000) && owner->vf62()) isLoose = 1;
    }
    if (!isLoose) {
        Eva::EmMatrix world = Eva::EmMathConst::mIdentity;
        m_actorBackPtrF0->GetOwnerAttachMatrix(&world);
        if (!(m_runnerFlags18 & 1)) {
            Actor* actor = m_actorBackPtrF0;
            const unsigned int flags = actor->m_actorFlags3e0;
            Eva::EmVector look;
            if (flags & SHOT_FLAG_SPAWN_FLAG_BIT7) {
                // Keeps its place in front of the fighter.
                Eva::EmMatrix inverse;
                InvertMatrix(&inverse, &m_matrix90);
                const Eva::EmMatrix change = Multiply(inverse, world);
                const Eva::EmVector offset = actor->m_spawnOffsetC0;
                Eva::EmVector place;
                if (flags & SHOT_FLAG_NORMALIZE_BASIS) {
                    Eva::EmMatrix unscaled;
                    unscaled.Row(0) = Scale(world.Row(0), 1.0f / Length(world.Row(0)));
                    unscaled.Row(1) = Scale(world.Row(1), 1.0f / Length(world.Row(1)));
                    unscaled.Row(2) = Scale(world.Row(2), 1.0f / Length(world.Row(2)));
                    place = Rotate(offset, unscaled) + world.Row(3);
                } else {
                    place = Rotate(offset, world) + world.Row(3);
                }
                look = Rotate(g_mob_forwardv, world);
                look.w = 0.0f;
                Normalize(look);
                m_velocity60 = Rotate(m_velocity60, change);
                actor->m_basePos20 = place;
                m_actorBackPtrF0->m_pos30 = place;
            } else {
                Eva::EmMatrix inverse;
                InvertMatrix(&inverse, &m_matrix90);
                const Eva::EmMatrix change = Multiply(inverse, world);
                const Eva::EmVector base = actor->m_basePos20 + (world.Row(3) - m_matrix90.Row(3));
                const Eva::EmVector place = Rotate(*actor->vf11(), change) + change.Row(3);
                look = Rotate(*m_actorBackPtrF0->vf12(), change);
                m_velocity60 = Rotate(m_velocity60, change);
                m_actorBackPtrF0->m_basePos20 = base;
                m_actorBackPtrF0->m_pos30 = place;
            }
            m_actorBackPtrF0->vf09(&look);
        }
        m_matrix90 = world;
    } else if (m_runnerFlags18 & 1) {
        Eva::EmMatrix world = Eva::EmMathConst::mIdentity;
        m_actorBackPtrF0->GetOwnerAttachMatrix(&world);
        m_matrix90 = world;
    }
}

void ShotVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_actor08 != nullptr) {
        out = m_actor08->m_worldMat80;
        out.Row(3) = m_actor08->m_basePos20;
    }
}

void ShotVfxOwner::vf10(Eva::EmVector& out) {
    out = m_actor08 != nullptr ? m_actor08->m_prevDir60 : -Eva::EmMathConst::vZ;
}

// The model of the fighter.
int ShotVfxOwner::vf14() {
    if (m_actor08 != nullptr && m_actor08->GetOwner() != nullptr) return m_actor08->GetOwner()->m_stats0b0.m_model0c;
    return -1;
}

int ShotVfxOwner::vf06(void* arg) {
    if (m_actor08 != nullptr) return m_actor08->GetBoneNodeIndex(static_cast<int>(reinterpret_cast<std::intptr_t>(arg)));
    return -1;
}

void ShotVfxOwner::GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {
    if (m_actor08 != nullptr && static_cast<int>(node) >= 0) {
        Eva::EmMatrix matrix = m_actor08->m_worldMat80;
        out = matrix.Row(3);
    }
}

void ShotVfxOwner::vf09(void* out, unsigned int node) {
    if (m_actor08 != nullptr && static_cast<int>(node) >= 0) {
        const Eva::EmMatrix matrix(m_actor08->m_worldMat80);
        Eva::EmVector* rotation = static_cast<Eva::EmVector*>(out);
        SetRotationFromBasis(rotation, &matrix);
    }
}

void ShotVfxOwner::vf02(void* out, unsigned int node) {
    if (m_actor08 != nullptr && static_cast<int>(node) >= 0) *static_cast<Eva::EmMatrix*>(out) = m_actor08->m_worldMat80;
}

// How far the effect reaches: from where the shot began to where it is.
void ShotVfxOwner::vf15(Eva::EmVector& out) {
    out = Eva::EmMathConst::vOne;
    if (m_actor08 != nullptr) out.z *= Length(m_actor08->m_prevPos40 - m_actor08->m_basePos20);
}

Vfx::EffectSfix32 ShotVfxOwner::GetMotionStep() {
    Vfx::EffectSfix32 step;
    step.value = static_cast<int>(Common::GetFrameDelta() * (60.0f * 65536.0f));
    if (m_actor08 != nullptr) step.value = m_actor08->m_vfxOwnerD0.m_currentTime28 - m_actor08->m_vfxOwnerD0.m_previousTime2c;
    return step;
}

void ShotVfxOwner::vf11(Eva::EmVector& out) {
    out = -Eva::EmMathConst::vY;
}

int ShotVfxOwner::IsVisible() {
    Mob* owner = m_actor08->GetOwner();
    if (owner != nullptr) {
        if (!BattleUtil::IsInBattle(owner)) return 0;
        if (owner->vf65()) return 0;
        if (!owner->IsOnScreen()) return 0;
        if (!owner->vf44()) return 0;
    }
    return 1;
}

int ShotVfxOwner::vf04() const {
    return m_actor08 != nullptr ? m_actor08->vf14() : 0;
}

// The node of a name.
int ShotVfxOwner::vf00(void* arg) {
    if (m_actor08 != nullptr) {
        const int bone = FindBoneIndex(static_cast<const char*>(arg));
        if (bone != -1) return m_actor08->GetBoneNodeIndex(bone);
    }
    return -1;
}

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
