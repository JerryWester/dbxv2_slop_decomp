#include "Game/Battle/Shot/ShotVfxOwner.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "Game/Battle/Command.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobSound.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Battle/NeBattleShotAttrAttack.h"
#include "Game/Battle/Shot/Actor.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/System/RenderSettings.h"
#include "Game/Vfx/Manager.h"

// The time of a BSA entry and what runs its items. The items themselves and
// the start and end of an entry are in ShotVfxOwner.cpp.

// What a cast through the stage meets (GUESS: names).
struct ShotStageHit {
    float m_pos00[4];
    float m_normal10[4];
    unsigned char m_pad20[0x34];
    int m_layer54;
    unsigned char m_pad58[0x14];
    std::uint8_t m_flags6c;  // 1: the normal points to the other side
};
static_assert(sizeof(ShotStageHit) == 0x70, "ShotStageHit size");
struct ShotStageWorld {
    __int64 GetMaterial(const ShotStageHit* hit);  // 0x14030a180, what the ground is made of
};
struct ShotStage {
    unsigned char m_pad00[0x70];
    ShotStageWorld* m_world70;
};

int sub_140144560(ShotStageWorld* world, const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, std::vector<ShotStageHit>* hits);
void sub_140171480(XG::Game::Battle::Core::MainSystemSubCBD8* part, XG::Game::Battle::Mob* mob, const XG::Eva::EmVector* pos);
// Marks and dust on the ground (GUESS: names).
struct ShotGroundEffects {
    void Spawn(ShotStage* world, const XG::Eva::EmMatrix* transform, const XG::Eva::EmVector* normal, std::uint64_t material,
               float innerRadius, float outerRadius, float height, short isStill, int layer, float scale);  // 0x140275290
    void sub_1402775a0();
    unsigned char m_pad000[0x22c];
    float m_height22c;
    float m_height230;
};
struct ShotStageParts {
    unsigned char m_pad000[0xb50];
    ShotGroundEffects m_groundb50;
};
extern ShotStageParts* g_1415827e8;           // the stage
extern std::vector<ShotStage*> g_141587a58;

int sub_140195e60(const void* bcmFile, const void* bcmEntry);  // index of a BCM entry

namespace XG {
namespace Game {
namespace Battle {
namespace Shot {

namespace {

// Seconds in frames, 16.16 fixed point.
inline int ToFrames(float seconds) {
    return static_cast<int>(seconds * 60.0f * 65536.0f);
}

inline void Subtract(int& frames, float seconds) { frames -= ToFrames(seconds); }

inline float ToSeconds(int frames) {
    return (static_cast<float>(frames >> 16) + static_cast<float>(frames & 0xffff) / 65536.0f) / 60.0f;
}

inline float LengthSquared(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }

inline float Abs(float value) {
    reinterpret_cast<unsigned int&>(value) &= 0x7fffffff;
    return value;
}

inline Eva::EmVector Scale(const Eva::EmVector& v, float scale) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(scale));
    return r;
}

inline Eva::EmVector MakePoint(const Eva::EmVector& v) {
    Eva::EmVector r;
    r.x = v.x;
    r.y = v.y;
    r.z = v.z;
    r.w = 1.0f;
    return r;
}

inline ShotStageWorld* GetStageWorld() {
    if (g_1415827e8 != nullptr && static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0] != nullptr) return g_141587a58[0]->m_world70;
    return nullptr;
}

// Effects that stay where they start: 103 and 104, 113 and 114 and so on to 174.
inline int IsWorldEffect(short id) {
    return id == 103 || id == 104 || id == 113 || id == 114 || id == 123 || id == 124 || id == 133 || id == 134 ||
           id == 143 || id == 144 || id == 153 || id == 154 || id == 163 || id == 164 || id == 173 || id == 174;
}

}  // namespace

// Counts the hits of the last frame, then looks for the reasons to end the
// entry: every attribute has hit as often as it may, one of them has and the
// entry ends with a hit (bit 1 of its flags), the shot is too far from the
// middle of the stage, or it has met the stage on the way since the last frame.
int BsaRunner::CheckEnd() {
    int isUsedUp = m_wait38 <= 0;
    int hasFull = 0;
    int unlimited = 0;
    for (int i = 0; i < m_attrD8.size(); i++) {
        ShotAttrEntry& attr = m_attrD8[i];
        const short before = attr.m_current00;
        if (m_actorBackPtrF0->IsLocalControlled() && attr.m_unk04 != 0) attr.m_current00++;
        if (attr.m_max02 == -1) unlimited++;
        if (attr.m_max02 == 0 || attr.m_current00 < attr.m_max02) isUsedUp = 0;
        if (attr.m_max02 > 0 && attr.m_current00 >= attr.m_max02) hasFull = 1;
        attr.m_unk04 = 0;
        // The other machines take over the number of hits.
        if (m_actorBackPtrF0->IsLocalControlled() && before != attr.m_current00) {
            Mob* owner = m_actorBackPtrF0->m_owner3c8;
            if (owner != nullptr) {
                NeBattleShotAttrAttack::GetInstancePtr()->Queue(owner->m_index44, m_actorBackPtrF0, i, attr.m_current00, attr.m_current00 >= attr.m_max02);
            }
        }
    }
    if (unlimited != m_attrD8.size() ? isUsedUp : 0) {
        // Nothing is left to hit with; it no longer turns to its target.
        m_runnerFlags18 = (m_runnerFlags18 & ~0x10000u) | 0x80;
        if ((m_runnerFlags18 & 0x20) || (m_entryFlags1c & 2)) {
            Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
            if (battle != nullptr && m_clashPower120 >= 100 && (m_runnerFlags18 & 0x20)) {
                sub_140171480(&battle->m_subcbd8, m_actorBackPtrF0->m_owner3c8, &m_clashPos130);
            }
            m_runnerFlags18 &= ~0x200000u;
            return 1;
        }
    }
    if (hasFull && (m_entryFlags1c & 2)) {
        m_runnerFlags18 &= ~0x200000u;
        return 1;
    }
    if (m_runnerFlags18 & 0x40) return 0;
    if (Abs(m_actorBackPtrF0->vf11()->x) > m_range11c) return 1;
    if (Abs(m_actorBackPtrF0->vf11()->y) > m_range11c) return 1;
    if (Abs(m_actorBackPtrF0->vf11()->z) > m_range11c) return 1;

    ShotStageWorld* world = GetStageWorld();
    if (world != nullptr) {
        const Eva::EmVector* last = &m_actorBackPtrF0->m_prevPos40;
        if (VectorsDiffer(m_actorBackPtrF0->vf11(), last) || !(m_runnerFlags18 & 8)) {
            float radius = m_radius110 > 0.0f ? m_radius110 : 0.5f;
            const Eva::EmVector ahead = Scale(*m_actorBackPtrF0->vf12(), radius);
            Eva::EmVector to = MakePoint(*m_actorBackPtrF0->vf11() + ahead);
            Eva::EmVector from = m_actorBackPtrF0->m_prevPos40;
            if (!(m_runnerFlags18 & 8)) {
                // The first time the way begins at the fighter.
                Mob* owner = m_actorBackPtrF0->m_owner3c8;
                if (m_actorBackPtrF0->vf35() != 0 && owner != nullptr) {
                    const Eva::EmVector start = owner->m_pos1a70;
                    from = Eva::EmVector(start.x, from.y, start.z, 1.0f);
                } else {
                    from = from - ahead;
                }
            }
            from.w = 1.0f;
            int isStopped = 0;
            std::vector<ShotStageHit> hits;
            if (sub_140144560(world, &from, &to, 0x1b, &hits)) {
                // It does not meet the same place again.
                radius = (std::min)(radius, 3.0f);
                for (const ShotStageHit& hit : hits) {
                    Eva::EmVector pos(hit.m_pos00[0], hit.m_pos00[1], hit.m_pos00[2], hit.m_pos00[3]);
                    Eva::EmVector normal(hit.m_normal10[0], hit.m_normal10[1], hit.m_normal10[2], hit.m_normal10[3]);
                    normal.w = 1.0f;
                    pos.w = 1.0f;
                    if (LengthSquared(m_vec140 - pos) < radius * radius) continue;
                    if (hit.m_flags6c & 1) normal = Scale(normal, -1.0f);
                    const int layer = hit.m_layer54;
                    const int material = static_cast<int>(world->GetMaterial(&hit));
                    if (layer == 6 && (m_runnerFlags18 & 0x600)) continue;
                    if (layer == 7) continue;
                    m_vec140 = pos;
                    Eva::EmVector point = MakePoint(pos);
                    if (OnStageHit(&point, &normal, layer, material)) isStopped = 1;
                }
            }
            m_runnerFlags18 |= 8;
            if (isStopped) return 1;
        }
    }
    return 0;
}

// The shot has met the stage: plays the effects and sounds that the entry has
// for this and leaves marks on the ground. Layer 6 lets the shot through (water,
// GUESS), layer 1 is the ground. Bits 2 and 3 of the entry say whether the
// contact ends the entry: bit 3 on the ground, bit 2 anywhere.
int BsaRunner::OnStageHit(Eva::EmVector* pos, const Eva::EmVector* normal, int layer, int material) {
    int hasEffect = 0;
    int isGiant = 0;
    for (unsigned short i = 0; i < m_entry00->m_stageEffectCount04; i++) {
        const BsaStageEffectItem* item = m_entry00->GetStageEffect(i);
        if (item == nullptr || item->m_effect04 < 0) continue;
        MobVfxParam param;
        const short effect = item->m_effect04;
        param.m_effectId00 = effect;
        param.m_owner08 = &m_ownerF8;
        param.m_pos10 = *pos;
        param.m_dir20 = *normal;
        param.m_value50 = 1;
        param.m_value5c = layer;
        param.m_value60 = material;
        param.m_value64 = 10;
        param.m_value58 = 0x24;
        if (item->m_type00 == 0 && item->m_id02 <= 0 && IsWorldEffect(effect)) param.m_value58 = 0x20;
        if (item->m_type00 == 6 && m_skillSlot118 >= 0) {
            Mob* owner = m_actorBackPtrF0->m_owner3c8;
            if (owner != nullptr) {
                const MobStatsB0::SkillData* skill = owner->m_stats0b0.GetSkills()[m_skillSlot118].m_data00;
                if (skill != nullptr && std::strcmp(skill->m_code00, "LFO") == 0 && effect == 0x14) param.m_value58 &= ~4;
            }
        }
        if (layer == 6 && (item->m_type00 != 1 || (m_runnerFlags18 & 0x800))) continue;
        Vfx::Manager::GetInstancePtr()->Play(&param, item->m_type00, item->m_id02, 0, -1, -1);
        hasEffect = 1;
    }
    Mob* owner = m_actorBackPtrF0->m_owner3c8;
    if (owner != nullptr) {
        MobSound* sound = owner->GetSound();
        if (sound != nullptr) {
            for (unsigned short i = 0; i < m_entry00->m_stageSoundCount06; i++) {
                const BsaStageSoundItem* item = m_entry00->GetStageSound(i);
                if (item == nullptr || item->m_cue04 < 0) continue;
                int kind = 0;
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
                sound->Play(kind, item->m_cue04, 0);
            }
        }
        if (owner->GetFormKind() == 12) {
            pos->y += 1.0f;
            hasEffect = 1;
            isGiant = 1;
        }
    }
    if (layer == 6) {
        m_runnerFlags18 |= 0x800;
        return 0;
    }
    if (hasEffect && (layer == 1 || layer == 2) && g_1415827e8 != nullptr) {
        ShotGroundEffects* ground = &g_1415827e8->m_groundb50;
        if (ground != nullptr && static_cast<int>(g_141587a58.size()) > 0) {
            ShotStage* world = g_141587a58[0];
            if (world != nullptr && world->m_world70 != nullptr && Core::MainSystem::GetInstancePtr() != nullptr &&
                !Core::MainSystem::GetInstancePtr()->IsMenuShown()) {
                Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
                Eva::EmVector up = Eva::EmMathConst::vW;
                matrix.Row(0) = Eva::EmMathConst::mIdentity.Row(0);
                matrix.Row(1) = Eva::EmMathConst::mIdentity.Row(1);
                matrix.Row(2) = Eva::EmMathConst::mIdentity.Row(2);
                matrix.Row(3) = *pos + Scale(*normal, 0.1f);
                up = *normal;
                matrix.m[3][3] = 1.0f;
                up.w = 1.0f;
                const float height = ground->m_height22c;
                float smallHeight = ground->m_height230;
                const float radius = m_radius110;
                auto spawn = [&](float inner, float outer, float size, short isStill, int level, int count) {
                    for (int i = 0; i < count; i++) {
                        ground->Spawn(world, &matrix, &up, static_cast<unsigned int>(material), inner, outer, size, isStill, level, radius);
                    }
                };
                auto spawnGiant = [height, &spawn](int level) {
                    spawn(30.0f, 15.0f, height, 2, level, 1);
                    spawn(20.0f, 15.0f, height, 2, level, 2);
                    spawn(15.0f, 15.0f, height, 2, level, 3);
                };
                Mob* fighter = m_actorBackPtrF0->m_owner3c8;
                const MobSub6430* beam = fighter != nullptr ? &fighter->m_sub6430 : nullptr;
                if (beam != nullptr && beam->m_hasBeam020 != 0) {
                    if (isGiant) {
                        spawnGiant(1);
                        ground->sub_1402775a0();
                    } else {
                        Common::System::RenderSettingDesc desc;
                        Common::System::RenderSettings::GetDesc(desc);
                        const int isEnhanced = desc.unk2c;
                        if (isEnhanced == 0) smallHeight = height;
                        spawn(10.0f, 10.0f, smallHeight, 0, 1, isEnhanced ? 1 : 3);
                        spawn(15.0f, 15.0f, height, isEnhanced ? 0 : 2, 1, isEnhanced ? 1 : 2);
                        ground->sub_1402775a0();
                    }
                } else if (isGiant) {
                    spawnGiant(0);
                    ground->sub_1402775a0();
                } else {
                    spawn(10.0f, 10.0f, smallHeight, 0, 0, 1);
                    spawn(10.0f, 10.0f, height, 0, 0, 1);
                    ground->sub_1402775a0();
                }
            }
        }
    }
    if (layer == 1) {
        m_runnerFlags18 |= 0x200;
        if (m_actorBackPtrF0->m_owner3c8 != nullptr) m_actorBackPtrF0->m_owner3c8->GetFlags58() |= 0x1000000;
        if (m_entryFlags1c & 8) return 1;
    }
    m_runnerFlags18 |= 0x400;
    if (!(m_entryFlags1c & 4)) return 0;
    return 1;
}

// The input that began the action, as a number in the file of the skill. A
// shot from another machine has none.
int BsaRunner::GetInputIndex() {
    if (m_fromNet294 == 0) {
        Mob* owner = m_actorBackPtrF0->m_owner3c8;
        if (owner != nullptr) {
            const Command* command = reinterpret_cast<const Command*>(owner->m_state4e8);
            if (command != nullptr) {
                const BcmFile* file = m_skillSlot118 == -1 ? command->m_baseBcmD50 : command->m_skillBcmD58[m_skillSlot118];
                if (file != nullptr && m_bcmEntry10 != nullptr) return sub_140195e60(file, m_bcmEntry10);
            }
        }
    }
    return -1;
}

// An item that hits several times can have another damage for the hits after
// the first one, and one for the last.
short BsaRunner::GetDamageId(const BsaHitItem* item) {
    short damage = item->m_damage3a;
    const signed char attr = item->m_attr31;
    if (attr >= 0) {
        const short last = item->m_lastDamage3e;
        if (last >= 0 && item->m_hits30 == m_attrD8[attr].m_current00 + 1) return last;
        const short next = item->m_nextDamage3c;
        if (next >= 0 && m_attrD8[attr].m_current00 > 0) damage = next;
    }
    return damage;
}

// An item keeps the number of its hit until the hits are cleared, so that it
// does not hit the same fighter on every frame.
int BsaRunner::GetHitId(HitIds* ids, unsigned int index) {
    HitIds::iterator it = ids->find(index);
    unsigned int id;
    if (it != ids->end()) {
        id = it->second;
    } else {
        id = Hit::AllocHitId();
        ids->insert(std::make_pair(index, id));
    }
    return id;
}

void BsaRunner::LimitLastStep() {
    const int frame = ToFrames(1.0f / Common::GetNominalFrameRate());
    if (m_previousTime2c < m_currentTime28 - frame) m_previousTime2c = m_currentTime28 - frame;
}

int BsaRunner::RunNothing(const BsaSectionHeader* section, unsigned int index, const int* time) { return 0; }

// Runs the items of the types whose bits are set, type by type. An item runs
// from its first frame on: either once, in the step that reaches the frame, or
// in every step until its last frame.
int BsaRunner::RunItems(int types) {
    if (m_entry00 == nullptr) return 0;
    typedef int (BsaRunner::*Handler)(const BsaSectionHeader* section, unsigned int index, const int* time);
    const Handler handlers[] = {
        &BsaRunner::RunCondition,    // 0
        &BsaRunner::RunMove,         // 1
        &BsaRunner::RunMotion,       // 2
        &BsaRunner::RunHit,          // 3
        &BsaRunner::RunClash,        // 4
        &BsaRunner::RunNothing,      // 5
        &BsaRunner::RunEffectStart,  // 6
        &BsaRunner::RunSound,        // 7
        &BsaRunner::RunScreen,       // 8
        &BsaRunner::RunHp,           // 9
        &BsaRunner::RunLevel,        // 10
        &BsaRunner::RunEffectEnd,    // 11
        &BsaRunner::RunTime,         // 12
        &BsaRunner::RunReflect,      // 13
        &BsaRunner::RunSpecial,      // 14
    };
    const int isOnce[] = {0, 1, 0, 0, 0, 1, 1, 1, 1, 0, 1, 0, 1, 1, 0};
    for (int type = 0; type < sizeof(handlers) / sizeof(handlers[0]); type++) {
        if (!(types & (1 << type))) continue;
        const BsaSectionHeader* section = m_entry00->FindSection(type);
        if (section == nullptr) continue;
        const BsaFrames* frames = section->GetFrames();
        for (unsigned int i = 0; i < section->m_itemCount06; i++) {
            const int first = frames[i].m_first00 << 16;
            if (m_currentTime28 < first) continue;
            if (isOnce[type]) {
                if (m_previousTime2c >= first) continue;
            } else {
                if (m_currentTime28 >= frames[i].m_last02 << 16) continue;
            }
            const int time = m_currentTime28;
            const int result = (this->*handlers[type])(section, i, &time);
            if (result != 0) return result;
        }
    }
    return 0;
}

// The time stands still in the first step, for a frame after a hit and while
// the entry waits. At its last frame the entry is over or begins again.
int BsaRunner::AdvanceTime(float step) {
    if (m_entry00 == nullptr) return 0;
    if (m_runnerFlags18 & 1) return 1;
    m_previousTime2c = m_currentTime28;
    if ((m_runnerFlags18 & 0x30) == 0x10) {
        if (m_wait38 > 0) m_runnerFlags18 |= 0x40;
        m_unk2e0 = 0x10000 - ToFrames(step);
        if (m_unk2e0 < 0) m_unk2e0 = 0;
        return 1;
    }
    if (m_runnerFlags18 & 0x400000) {
        m_runnerFlags18 &= ~0x400000u;
        return 1;
    }
    if (m_unk2e0 != 0) {
        Subtract(m_unk2e0, step);
        if (m_unk2e0 >= 0) return 1;
        step = -ToSeconds(m_unk2e0);
        m_unk2e0 = 0;
    }
    if (m_wait38 > 0) {
        Subtract(m_wait38, step);
        return 1;
    }
    Subtract(m_currentTime28, -step);
    if (m_currentTime28 >= m_entry00->m_end16 << 16) {
        if (!(m_entryFlags1c & 1)) return 0;
        const short length = m_entry00->m_end16 - m_entry00->m_loopStart18;
        m_currentTime28 -= length << 16;
        m_previousTime2c = m_currentTime28 - ToFrames(step);
        m_loops34++;
    }
    m_runnerFlags18 &= ~0x60u;
    return 1;
}

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
