#include "Game/Battle/Shot/ShotVfxOwner.h"

#include <cmath>
#include <cstring>

#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobSound.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Battle/Shot/Actor.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Vfx/Manager.h"

extern const float g_shotRanges140fa80c0[];  // by MainSystemSession::m_kind0c

namespace XG {
namespace Game {
namespace Battle {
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
      m_unk3c(0),
      m_unk40(0),
      m_redirectTarget50(Eva::EmMathConst::vZero),
      m_velocity60(Eva::EmMathConst::vZero),
      m_vec70(Eva::EmMathConst::vZero),
      m_vec80(Eva::EmMathConst::vZero),
      m_matrix90(Eva::EmMathConst::mIdentity),
      m_unkd0(0),
      m_actorBackPtrF0(nullptr),
      m_state108(-1),
      m_unk10c(0),
      m_unk110(0),
      m_damageRate114(1.0f),
      m_skillSlot118(-1),
      m_range11c(200.0f),
      m_unk120(0),
      m_vec130(Eva::EmMathConst::vW),
      m_vec140(Eva::EmMathConst::vW),
      m_timeScale150(0.0f),
      m_followVelocity160(Eva::EmMathConst::vZero),
      m_unk180(0),
      m_unk288(0),
      m_nextEntry28a(-1),
      m_unk28c(0),
      m_unk290(-1),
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
    m_unk3c = 0;
    m_unk40 = 0;
    m_redirectTarget50 = Eva::EmMathConst::vZero;
    m_velocity60 = Eva::EmMathConst::vZero;
    m_vec70 = Eva::EmMathConst::vZero;
    m_vec80 = Eva::EmMathConst::vZero;
    m_matrix90 = Eva::EmMathConst::mIdentity;
    m_unkd0 = 0;
    m_state108 = -1;
    m_unk10c = 0;
    m_unk110 = 0;
    m_damageRate114 = 1.0f;
    m_skillSlot118 = -1;
    m_unk120 = 0;
    m_vec130 = Eva::EmMathConst::vW;
    m_vec140 = Eva::EmMathConst::vW;
    m_vec140.y = -m_range11c;
    m_timeScale150 = 0.0f;
    m_followVelocity160 = Eva::EmMathConst::vZero;
    m_unk180 = 0;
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
    m_unk3c = 0;
    m_unk40 = 0;
    m_redirectTarget50 = Eva::EmMathConst::vZero;
    m_velocity60 = Eva::EmMathConst::vZero;
    m_vec70 = Eva::EmMathConst::vZero;
    m_vec80 = Eva::EmMathConst::vZero;
    m_unkd0 = 0;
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
    if (!(m_runnerFlags18 & 2)) sub_14025b7d0(m_loops34 <= 0 ? 0x7ff8 : 0x7e38);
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
            const BsaHitItem* item = section->GetHitItem(i);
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
        if (sub_140258960()) Cancel(0);
        if (!sub_14025ba00(step)) Cancel(0);
    } else {
        m_runnerFlags18 &= ~0x100000u;
    }
    sub_14025c7e0();
    m_nextEntry28a = -1;
    Mob* owner = m_actorBackPtrF0->m_owner3c8;
    if (owner != nullptr && static_cast<unsigned int>(owner->m_sub1fd0.m_target_mode164) <= 1) {
        Mob* target = owner->m_sub1fd0.m_target050;
        if (target != nullptr && target->m_sub11d0.GetStateId() != 0x20) m_followVelocity160 = Eva::EmMathConst::vZero;
    }
    if (!(m_runnerFlags18 & 0x40)) {
        while (sub_14025b7d0(m_loops34 <= 0 ? 7 : 5)) {
        }
        sub_14025bb50(step);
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

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
