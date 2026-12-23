#include "XG/Heap.h"
#include "Game/Battle/BattleAI.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateShareBase.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

// The battle system: only what the AI uses.
struct BattleAISystem {
    unsigned char m_unk0000[0x3bb8];
    void* m_ai_file;  // +0x3bb8
};
extern BattleAISystem* g_1415681c0;

struct BattleAIRules {
    unsigned char m_unk000[0x388];
    unsigned int m_blocked_skills;  // +0x388
};

// A dragon ball of the battle: only what the AI uses.
struct BattleAIBall {
    unsigned char m_unk00[0x8];
    int m_unk08;  // -1 for none
    unsigned char m_unk0c[0x54];
    void* m_unk60;
};

// Two more queries of the object at Mob (Mob +0xb10).
struct BattleAITargetQuery {
    int Func108480();    // 0x140108480
    float Func107120();  // 0x140107120, frames
};
int sub_140086650();
int sub_140085e40(Mob* mob);
int sub_140085e70(Mob* mob);
void* sub_140064940();
void sub_140069c10(void* self, Mob* mob, int kind, Fix16 time, int arg);  // 0x140069c10
BattleAIBall* sub_1401f3ba0(void* service, int ball);
unsigned int sub_14008d730(BattleAIMemory* memory);
unsigned int sub_14008d6b0();
// Not reviewed.
int sub_140086640(Mob* mob);
int sub_140086830(Mob* mob);
int sub_140086cd0(Mob* mob, int slot, int arg3, int arg4);  // asks about the skill in this slot
const int* sub_1400bbfb0(Mob* mob, Mob* other);
const void* sub_140085f90(BattleAIMemory& memory);

// The gauges of the limit burst of both sides, battle system +0x4ef0.
struct BattleAIBurstGauges {
    int IsUsed(int side);                     // 0x14016e6c0
    int sub_14016e640(int side, float time);  // not reviewed
};
int xv2p_ProtectIsGbbMode();       // 0x140086cb0
int sub_140818520(int mob_index);  // 0x140818520

BattleAI::BattleAI(Mob* mob)
    : m_mob(mob),
      m_file(nullptr),
      m_behaviors(nullptr),
      m_unk260(0),
      m_unk264(-1),
      m_unk268(-1),
      m_unk26c(-1.0f),
      m_unk270(-1.0f),
      m_unk274(-1.0f),
      m_unk278(nullptr),
      m_unk280(nullptr),
      m_unk288(-1.0f),
      m_unk28c(-1),
      m_unk290(0),
      m_unk291(0),
      m_unk294(0),
      m_unk298(-1),
      m_obj2a0(nullptr),
      m_obj2a8(nullptr),
      m_obj2b0(nullptr),
      m_obj2b8(nullptr),
      m_has_goal(0),
      m_goal_kind(0),
      m_unk2c8(0),
      m_unk2cc(1),
      m_unk2d0(0),
      m_unk2d4(0),
      m_unk2d8(0),
      m_unk320(-1),
      m_unk324(-1),
      m_unk328(-1),
      m_struggle360(0.0f),
      m_unk364(-1),
      m_counting(0),
      m_unk36c(0),
      m_counter(0.0f),
      m_unk374(1) {
    m_entries330.resize(250);
    m_entries348.resize(250);
    Reset();
}

int BattleAI::GetMode() const {
    return m_memory.m_mode;
}

void* BattleAI::GetFile(int own) {
    if (own == 0 && m_memory.Func7CF60()) {
        return g_1415681c0->m_ai_file;
    }
    return m_file;
}

// A skill cannot be used if its slot is empty or if the rules block it.
int BattleAI::IsSkillUnusable(int action, const BattleAIRules* rules) {
    unsigned int bit;
    int slot;
    switch (action) {
        case 5: bit = 0x01; slot = 0; break;
        case 8: bit = 0x02; slot = 1; break;
        case 9: bit = 0x04; slot = 2; break;
        case 10: bit = 0x08; slot = 3; break;
        case 11: bit = 0x10; slot = 4; break;
        case 12: bit = 0x20; slot = 5; break;
        case 13: bit = 0x80; slot = 7; break;
        case 96: bit = 0x40; slot = 6; break;
        default: return 0;
    }
    if (reinterpret_cast<const MobSkillSlot*>(m_mob->m_stats0b0.GetSkills())[slot].m_info00 == nullptr) return 1;
    if (rules != nullptr && (rules->m_blocked_skills & bit) == bit) return 1;
    return 0;
}

int BattleAI::Func06FA10(int arg) {
    return m_memory.Func7D030(arg);
}

void BattleAI::Func06FFE0() {
    if (m_obj2a8 != nullptr) m_obj2a8->Func81F70(&m_memory);
}

void BattleAI::ClearCounter() {
    m_counting = 0;
    m_unk36c = 0;
    m_counter = 0.0f;
}

void BattleAI::Restart() {
    if (m_obj2a8 != nullptr) {
        m_obj2a8->Func81FF0();
        Func0760C0(Fix16::FromInt(0));
    }
}

void BattleAI::vf01() {
    m_unk2d8 = 1;
}

void BattleAI::Func070060(int arg) {
    m_memory.Func7D460(arg);
}

void BattleAI::SetMode(int mode) {
    m_memory.m_mode = mode;
    m_memory.m_action = -1;
    m_memory.Func7D460(0);
}

void BattleAI::SetAction(unsigned int action) {
    if (action <= 18) m_memory.m_action = action;
}

void BattleAI::SetUnk328(int value) {
    m_unk328 = value;
}

void BattleAI::SetUnk320(int value) {
    m_unk320 = value;
}

void BattleAI::SetFile(void* file) {
    m_file = file;
}

void BattleAI::Func0700D0(int arg) {
    m_memory.Func7D6E0(arg);
}

// Sends the fighter to a place; what it does at the moment is stopped.
void BattleAI::SetGoal(int kind, int unk0, int unk1, float x, float y, float z) {
    m_memory.Func7D730(4, 1);
    m_memory.Func7D710(kind);
    m_memory.m_arg_int0 = unk0;
    m_memory.m_arg_int1 = unk1;
    m_memory.m_arg_float0 = x;
    m_memory.m_arg_float1 = y;
    m_memory.m_arg_float2 = z;
    m_memory.m_time60 = Fix16::FromInt(0);
    m_memory.m_time64 = Fix16::FromInt(500);
    m_memory.m_action = -1;
    StopBehavior();
    m_has_goal = 1;
    m_goal_kind = kind;
}

void BattleAI::SetUnk2A0(int value) {
    if (m_obj2a0 != nullptr) m_obj2a0->m_unk1c = value;
}

void BattleAI::SetUnk324(int value) {
    m_unk324 = value;
}

void BattleAI::Func0701D0(int arg) {
    m_memory.Func7D810(arg);
}

// The kind of the command that a fighter carries out, -1 for none.
static inline int GetReceiver(const MobState4E8* state) {
    const Command* command = reinterpret_cast<const Command*>(state);
    if (command != nullptr && command->m_curBcmNodeDA8 != nullptr) return command->m_curBcmNodeDA8->m_receiverType4c;
    return -1;
}

void BattleAI::vf02(Fix16 seconds) {
    if (!IsActive()) return;
    Func075720(seconds);
    for (int i = 0; i < 3; ++i) {
        Mob* mob = GetWatched(i);
        if (mob != nullptr) {
            m_watched[i].m_bac_id = mob->m_sub11d0.m_bacId0b8;
            m_watched[i].m_receiver = GetReceiver(mob->m_state4e8);
            m_watched[i].m_flags = mob->m_flags54;
            m_watched[i].m_unk0c = mob->m_value1f30;
            m_watched[i].m_state = mob->m_sub11d0.m_state3f0;
        }
    }
}

// Carries out the goal of SetGoal. A fighter that stands or takes damage first
// gets full ki and, unless its stamina is broken, full stamina. Returns 0 when
// the goal is over.
inline int BattleAI::UpdateGoal(Fix16 seconds) {
    if (!(m_memory.m_flags_e0 & 4)) return 0;
    int result = 0;
    switch (m_has_goal) {
        case 2:
            if (m_behaviors != nullptr) result = m_behaviors->Update(seconds, m_memory);
            break;
        case 1: {
            int special = m_mob->m_mode40 != 1 && m_mob->m_mode40 != 2;
            unsigned int state = m_mob->m_sub11d0.m_state3f0;
            if (state <= 2 || state == 13 || (special && MobStateUtil::IsDamageState(state))) {
                MobStatsB0 stats = m_mob->m_stats0b0;
                stats.m_ki05c = stats.m_maxKi060;
                if (!m_mob->Func0CFFE0()) stats.m_hp0bc = stats.m_factor0c0;
                m_mob->m_stats0b0 = stats;
                m_has_goal = 2;
                result = 1;
            } else {
                if (m_behaviors != nullptr) result = m_behaviors->Update(seconds, m_memory);
            }
            break;
        }
    }
    if (result) return 1;
    m_has_goal = 0;
    m_memory.Func7D730(4, 0);
    return 0;
}

// The update of the AI: a counter goes first, then what the AI knows is brought
// up to date, then come the actions in which buttons are pressed quickly, the
// goal, and last the choice of a new order.
void BattleAI::vf03(Fix16 seconds) {
    m_unk374 = 1;
    if (m_unk2d8) Reset();
    if (!IsActive()) {
        if (m_obj2a0 != nullptr) m_obj2a0->Func7F310(m_obj2a8);
        Command* command = reinterpret_cast<Command*>(m_mob->m_state4e8);
        if (command != nullptr) command->vf40(0.0f, 0.0f);
        m_unk374 = 0;
        return;
    }
    if (UpdateCounter(seconds)) {
        m_unk374 = 0;
        return;
    }
    Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
    m_memory.m_unk1c0 = sub_140085e70(m_mob);
    m_memory.m_unk1c4 = sub_140085e40(m_mob);
    m_memory.Func7DB80();
    Command* command = reinterpret_cast<Command*>(m_mob->m_state4e8);
    if (command != nullptr) command->vf40(0.0f, 0.0f);
    void* object = sub_140064940();
    if (object != nullptr) {
        if (m_unk2d0) sub_140069c10(object, m_mob, 11, Fix16::FromInt(2), 0);
        if (m_unk2d4) sub_140069c10(object, m_mob, 12, Fix16::FromInt(2), 0);
    }
    void* service = battle->m_db4a70;
    if (service != nullptr) {
        for (unsigned int i = 0; i < 7; ++i) {
            if (!m_memory.m_free_ball14c[i]) {
                BattleAIBall* ball = sub_1401f3ba0(service, i);
                if (ball->m_unk60 != nullptr && ball->m_unk08 != -1) {
                    m_memory.m_unk130[i] = 0;
                    m_memory.m_free_ball14c[i] = 1;
                }
            }
        }
    }
    m_memory.Func7D830(seconds);
    Func070810(seconds);
    // In eight actions one button is pressed again and again.
    switch (m_mob->m_sub11d0.m_bacId0b8) {
        case 0x51:
        case 0x52:
        case 0x53:
        case 0x54:
        case 200:
        case 201:
        case 202:
        case 203:
            if (Fix16::FromRaw(m_mob->m_sub11d0.m_value0d0).ToFloat() / Common::GetNominalFrameRate() >= 5.0f) {
                int frame = static_cast<int>(Fix16::FromRaw(m_mob->m_sub11d0.m_value0d0).ToFloat());
                if (frame % 10 == 0) {
                    if (command != nullptr) command->vf38(0x800000);
                    m_unk374 = 0;
                    return;
                }
            }
            break;
    }
    if (m_mob->m_sub11d0.m_state3f0 == 0x12 && GetReceiver(m_mob->m_state4e8) != 7) {
        m_struggle360 += Common::GetFrameDelta();
        if (m_struggle360 >= 8.0f) {
            unsigned int buttons = sub_14008d730(&m_memory);
            if (buttons == 0) buttons = sub_14008d6b0();
            if (command != nullptr) command->vf38(buttons);
            m_struggle360 = 0.0f;
        }
    } else {
        m_struggle360 = 0.0f;
    }
    if (UpdateGoal(seconds)) {
        m_unk374 = 0;
        return;
    }
    if (m_obj2a0 != nullptr) m_obj2a0->Func7F310(m_obj2a8);
    Func0760C0(seconds);
}

// GUESS: the counter to an attack. In nine of ten cases the fighter picks a
// moment within 80 percent of the time that is left, 30 frames at most. If it
// is in one of the listed states by then, its buttons are pressed. Returns 1
// when that happened.
int BattleAI::UpdateCounter(Fix16 seconds) {
    if (!m_mob->m_sub_b10.Func108630()) {
        m_counting = 0;
        m_unk36c = 0;
        m_counter = 0.0f;
        return 0;
    }
    if (m_counting == 0) {
        if (reinterpret_cast<BattleAITargetQuery&>(m_mob->m_sub_b10).Func108480()) {
            if (sub_140086650()) {
                m_counter = 0.0f;
                m_counting = 1;
                return 0;
            }
            Mob* mob = m_mob;
            if (mob->m_rand090.GetInt() % 100 < 90) {
                m_counting = 1;
                float longest = reinterpret_cast<BattleAITargetQuery&>(m_mob->m_sub_b10).Func107120() * 0.8f;
                if (!(longest > 0.0f)) {
                    m_counter = 0.0f;
                } else {
                    longest = (std::min)(longest, 30.0f);
                    float time = mob->m_rand090.GetFlt() * longest;
                    m_counter = time < 0.0f ? 0.0f : (std::min)(longest, time);
                }
            }
        }
        return 0;
    }
    m_counter -= seconds.ToFloat();
    if (m_counter < 0.0f) {
        if (xv2p_ProtectIsGbbMode() && sub_140818520(m_memory.m_owner->m_index44)) return 0;
        Mob* owner = m_memory.m_owner;
        switch (owner->m_sub11d0.m_state3f0) {
            case 1:
            case 2:
            case 3:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 13:
            case 21: {
                Command* command = reinterpret_cast<Command*>(owner->m_state4e8);
                command->vf38(0);
                command->vf38(0x42);
                return 1;
            }
        }
    }
    return 0;
}

namespace {

inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}
inline Eva::EmVector Flat(const Eva::EmVector& v) {
    Eva::EmVector r;
    r.x = v.x;
    r.y = 0.0f;
    r.z = v.z;
    r.w = v.w;
    return r;
}
inline void Normalize(Eva::EmVector* v) {
    const float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length != 0.0f) v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
}
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Abs(float v) {
    *reinterpret_cast<unsigned int*>(&v) &= 0x7fffffff;
    return v;
}
inline float ToSeconds(Fix16 time) { return time.ToFloat() / Common::GetNominalFrameRate(); }

// Whether the fighter is in one of the states and in one of the actions. An
// empty list allows everything, two empty lists nothing.
inline int IsIn(Mob* mob, int state, const std::vector<int>& states, const std::vector<int>& actions) {
    if (states.empty() && actions.empty()) return 0;
    if (!states.empty()) {
        std::vector<int>::const_iterator it = states.begin();
        while (state != *it) {
            ++it;
            if (it == states.end()) return 0;
        }
    }
    if (actions.empty()) return 1;
    const int action = MobStateUtil::GetBacId(mob);
    for (std::vector<int>::const_iterator it = actions.begin(); it != actions.end(); ++it) {
        if (action == *it) return 1;
    }
    return 0;
}

// Whether a second command of the skill has one of the bits 0x31000 in its
// conditions (not reviewed what they mean).
inline int HasConditions31000(BcmFile* file) {
    if (file == nullptr) return 0;
    BcmEntry* entry = file->GetRootEntry();
    if (entry == nullptr) return 0;
    entry = file->ResolveOffset(entry->m_childOffset34);
    while (entry != nullptr) {
        BcmEntry* child = file->ResolveOffset(entry->m_childOffset34);
        if (child != nullptr && (child->m_activatorConditions18 & 0x31000)) return 1;
        entry = file->ResolveOffset(entry->m_siblingOffset30);
    }
    return 0;
}

inline int HasHealth(const MobStatsB0& stats, int percent) {
    if (stats.m_value50 / stats.m_factor054 >= percent * 0.01f) return 1;
    return 0;
}
inline int HasLessHealth(const MobStatsB0& stats, int percent) {
    if (stats.m_value50 / stats.m_factor054 < percent * 0.01f) return 1;
    return 0;
}
inline int GetBars(float value) { return static_cast<int>(value) / 100; }
inline int HasBars(int unlimited, float value, int bars) {
    if (unlimited) return 1;
    if (GetBars(value) >= bars) return 1;
    return 0;
}
inline int HasFewerBars(int unlimited, float value, int bars) {
    if (unlimited) return 0;
    if (GetBars(value) < bars) return 1;
    return 0;
}
inline int IsLocal(Mob* mob) {
    const int index = mob->GetIndex();
    return Core::MainSystem::GetInstancePtr()->m_session7c.GetLocalIndex() == index;
}
// 0 above, 1 level, 2 below.
inline int IsWhere(float height, int where) {
    switch (where) {
        case 0:
            if (height > 1.0f) return 1;
            break;
        case 1:
            if (Abs(height) < 1.0f) return 1;
            break;
        case 2:
            if (height < -1.0f) return 1;
            break;
    }
    return 0;
}
inline BattleAIBurstGauges& GetGauges(Core::MainSystem* battle) {
    return reinterpret_cast<BattleAIBurstGauges&>(battle->m_sub4ef0);
}
inline int IsBurstTimeReached(Core::MainSystem* battle, Mob* mob) {
    Core::MainSystemSub58* clock = &battle->m_sub58;
    if (clock == nullptr) return 0;
    const float time = clock->sub_14017aad0();
    return GetGauges(battle).sub_14016e640(battle->GetSide(mob->GetIndex()), time);
}
// The same as Mob::GetAimed, with the two limits compared one by one.
inline Mob* GetTarget(const MobTarget& aim) {
    if (aim.m_target_mode164 >= 2) return nullptr;
    if (aim.m_target_mode164 < 0) return nullptr;
    return aim.m_target050;
}

}  // namespace

// Whether a rule of the AI file applies now: each of its conditions has to be
// met. A rule without any condition always applies. Three groups of orders
// can be switched off. The first conditions hold the code of CanJudge, the later
// ones call it, as in retail.
int BattleAI::CheckRule(const BattleAIRule* rule, int needs08) {
    int result = 0;
    if (needs08 && rule->m_unk08 == 0) return 0;
    int empty = 0;
    for (int i = 0; i < 3; ++i) {
        Mob* mob = GetWatched(rule->m_who[i]);
        if (mob == nullptr) {
            if (!m_memory.Func7CF40() && rule->m_conditions[i] != CONDITION_NONE) {
                result = 0;
                break;
            }
            mob = m_mob;
        }
        const int condition = rule->m_conditions[i];
        switch (condition) {
            case CONDITION_HEALTH_FROM:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = HasHealth(mob->m_stats0b0, rule->m_values[i]);
                break;
            case CONDITION_HEALTH_BELOW:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = HasLessHealth(mob->m_stats0b0, rule->m_values[i]);
                break;
            case CONDITION_RANGE_0:
                result = IsInRange(0, rule->m_who[i], -1);
                break;
            case CONDITION_RANGE_1:
                result = IsInRange(1, rule->m_who[i], -1);
                break;
            case CONDITION_RANGE_2:
                result = IsInRange(2, rule->m_who[i], -1);
                break;
            case CONDITION_RANGE_3:
                result = IsInRange(3, rule->m_who[i], -1);
                break;
            case CONDITION_RANGE_0_VALUE:
                result = IsInRange(0, rule->m_who[i], rule->m_values[i]);
                break;
            case CONDITION_RANGE_1_VALUE:
                result = IsInRange(1, rule->m_who[i], rule->m_values[i]);
                break;
            case CONDITION_RANGE_2_VALUE:
                result = IsInRange(2, rule->m_who[i], rule->m_values[i]);
                break;
            case CONDITION_RANGE_3_VALUE:
                result = IsInRange(3, rule->m_who[i], rule->m_values[i]);
                break;
            case CONDITION_DAMAGED:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                if (mob == m_mob) m_unk2cc = 0;
                result = MobStateUtil::IsDamageState(mob->m_sub11d0.m_state3f0);
                break;
            case CONDITION_KI_FROM:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = HasBars(mob->m_flags58 & 0x20000, mob->m_stats0b0.m_ki05c, rule->m_values[i]);
                break;
            case CONDITION_KI_BELOW:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = HasFewerBars(mob->m_flags58 & 0x20000, mob->m_stats0b0.m_ki05c, rule->m_values[i]);
                break;
            case CONDITION_CHANCE: {
                const int chance = rule->m_values[i];
                result = static_cast<int>(static_cast<unsigned int>(m_mob->m_rand090.GetInt()) % 100) <= chance;
                break;
            }
            case CONDITION_ALLY_FIGHTS:
                result = IsFighting(rule->m_values[i], 1);
                break;
            case CONDITION_ENEMY_FIGHTS:
                result = IsFighting(rule->m_values[i], 0);
                break;
            case CONDITION_TARGET_LOOKS_AWAY: {
                Mob* target = m_mob->GetAimed();
                if (target != nullptr && IsLocal(target) && !MobStateUtil::IsInSight(target, m_mob)) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_GUARDS:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = !MobStateUtil::IsNotGuardState(mob->m_sub11d0.m_state3f0);
                break;
            case CONDITION_18:
            case CONDITION_19:
                break;
            case CONDITION_STAMINA_FROM: {
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                const int bars = rule->m_values[i];
                if (mob->Func0CFFE0()) {
                    result = 0;
                    break;
                }
                result = HasBars(mob->m_flags58 & 0x80000, mob->m_stats0b0.m_hp0bc, bars);
                break;
            }
            case CONDITION_STAMINA_BELOW: {
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                const int bars = rule->m_values[i];
                if (mob->Func0CFFE0()) {
                    result = 0;
                    break;
                }
                result = HasFewerBars(mob->m_flags58 & 0x80000, mob->m_stats0b0.m_hp0bc, bars);
                break;
            }
            case CONDITION_STAMINA_BREAK:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                if (mob->m_mode40 == 1 || mob->m_mode40 == 2) {
                    if (mob->Func0CFFE0()) {
                        m_unk2cc = 0;
                        result = 1;
                    } else {
                        result = 0;
                    }
                } else {
                    result = mob->Func0CFFE0();
                }
                break;
            case CONDITION_TARGET_SIDE: {
                const int side = rule->m_values[i];
                result = BattleUtil::GetSide(&m_mob->GetDir1cd0(), &m_memory.m_target_way) == side;
                break;
            }
            case CONDITION_HEIGHT:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsAtHeight(mob, rule->m_values[i]);
                break;
            case CONDITION_GIANT_STATE_4:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsGiantState(mob, 4);
                break;
            case CONDITION_GIANT_STATE_7:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsGiantState(mob, 7);
                break;
            case CONDITION_AIMS_GIANT_4:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = AimsAtGiant(mob, 4);
                break;
            case CONDITION_AIMS_GIANT_6:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = AimsAtGiant(mob, 6);
                break;
            case CONDITION_AIMS_GIANT_7:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = AimsAtGiant(mob, 7);
                break;
            case CONDITION_GIANT_GAUGE_FROM:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = CheckGiantGauge(mob, rule->m_values[i], 1);
                break;
            case CONDITION_GIANT_GAUGE_BELOW:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = CheckGiantGauge(mob, rule->m_values[i], 0);
                break;
            case CONDITION_TARGET_ABOVE_OR_BELOW: {
                // Out of reach because of the height, but not farther than the value.
                float most = static_cast<float>(rule->m_values[i]);
                if (!(most > 0.0f)) most = 1.0f;
                const Eva::EmVector own = m_mob->m_pos1a70;
                Eva::EmVector goal = Eva::EmMathConst::vZero;
                Mob* target = GetTarget(m_mob->m_sub1fd0);
                if (rule->m_who[i] == 2) {
                    target = m_memory.m_target48;
                } else if (m_memory.Func7CF40()) {
                    goal = m_memory.m_position70;
                }
                if (target != nullptr) goal = target->m_pos1a70;
                const float height = goal.y - own.y;
                if (Abs(height) >= most) {
                    result = 0;
                    break;
                }
                float size = 1.0f;
                if (m_mob->m_body4d8 != nullptr) size = m_mob->m_body4d8->vf98();
                if (Abs(height) < size * 1.7f) {
                    result = 0;
                    break;
                }
                if (goal.y < own.y) {
                    if (m_memory.m_unk1c4) {
                        result = 1;
                    } else {
                        result = 0;
                    }
                } else if (m_memory.m_unk1c0) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_ULTIMATE: {
                const int slot = mob->Action().GetActiveSkillSlot();
                if (slot < 4 || slot > 5) {
                    result = 0;
                    break;
                }
                if (sub_140086cd0(mob, slot, 15, 0)) {
                    result = 1;
                    break;
                }
                const MobSkillInfo* skill = mob->GetSkillInfo(slot);
                if (skill != nullptr && skill->m_id0a == 220) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_SUPER: {
                const int slot = mob->Action().GetActiveSkillSlot();
                if (slot >= 0 && slot <= 3 && sub_140086cd0(mob, slot, 15, 0)) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_LEFT_DOWN_RECOVERY: {
                const int who = rule->m_who[i];
                if (who != 3 && m_watched[who].m_state == MOB_STATE_DOWN_RECOVERY &&
                    mob->m_sub11d0.m_state3f0 != MOB_STATE_DOWN_RECOVERY) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_TIME_FROM: {
                const float least = static_cast<float>(rule->m_values[i]);
                result = m_memory.m_time10c.ToFloat() / Common::GetNominalFrameRate() >= least;
                break;
            }
            case CONDITION_TIME_BELOW: {
                const float end = static_cast<float>(rule->m_values[i]);
                result = m_memory.m_time10c.ToFloat() / Common::GetNominalFrameRate() < end;
                break;
            }
            case CONDITION_TIMER_0_FROM:
                result = CheckTimer(0, static_cast<float>(rule->m_values[i]), 1);
                break;
            case CONDITION_TIMER_0_BELOW:
                result = CheckTimer(0, static_cast<float>(rule->m_values[i]), 0);
                break;
            case CONDITION_TIMER_1_FROM:
                result = CheckTimer(1, static_cast<float>(rule->m_values[i]), 1);
                break;
            case CONDITION_TIMER_1_BELOW:
                result = CheckTimer(1, static_cast<float>(rule->m_values[i]), 0);
                break;
            case CONDITION_TIMER_2_FROM:
                result = CheckTimer(2, static_cast<float>(rule->m_values[i]), 1);
                break;
            case CONDITION_TIMER_2_BELOW:
                result = CheckTimer(2, static_cast<float>(rule->m_values[i]), 0);
                break;
            case CONDITION_TIMER_3_FROM:
                result = CheckTimer(3, static_cast<float>(rule->m_values[i]), 1);
                break;
            case CONDITION_TIMER_3_BELOW:
                result = CheckTimer(3, static_cast<float>(rule->m_values[i]), 0);
                break;
            case CONDITION_45:
                result = Check190(1);
                break;
            case CONDITION_46:
                result = Check190(0);
                break;
            case CONDITION_STARTED_SKILL: {
                const int action = mob->m_sub11d0.m_bacId0b8;
                if (action == GetLastBacId(rule->m_who[i]) || action < 300) {
                    result = 0;
                    break;
                }
                const int other = GetReceiver(mob->m_state4e8) != 7;
                const int state = mob->m_sub11d0.m_state3f0;
                const int kind = mob->GetRunningSkillKind();
                const int skill = state == MOB_STATE_SKILL ? other : 0;
                if (kind != 2 && kind != 11 && skill) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_VALUE_1F30_SET: {
                const int who = rule->m_who[i];
                if (mob->m_value1f30 != 0 && (who == 3 || m_watched[who].m_unk0c == 0)) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_BLOWN_DOWN:
            case CONDITION_HIT:
            case CONDITION_LIES: {
                int kind = -1;
                switch (mob->m_sub11d0.m_state3f0) {
                    case MOB_STATE_BOUND:
                    case MOB_STATE_DOWN:
                    case MOB_STATE_WAKEUP:
                    case MOB_STATE_DOWN_RECOVERY:
                        kind = 2;
                        break;
                    case MOB_STATE_DAMAGE:
                    case MOB_STATE_DAMAGE_AIR:
                    case MOB_STATE_YOROKE_DAMAGE:
                        kind = 1;
                        break;
                    case MOB_STATE_FLOAT_DOWN:
                    case MOB_STATE_BLOW_DOWN:
                    case MOB_STATE_SPIN_DOWN:
                        kind = 0;
                        break;
                }
                result = kind == condition - CONDITION_BLOWN_DOWN;
                break;
            }
            case CONDITION_ENDED_BLAST: {
                const int who = rule->m_who[i];
                const int receiver = GetReceiver(mob->m_state4e8);
                const int before = GetLastReceiver(who);
                if (receiver != 7 && before == 7) {
                    result = 1;
                    break;
                }
                const int action = GetLastBacId(who);
                if (mob->m_sub11d0.m_bacId0b8 != 430 && action == 430) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_HEIGHT_TO_ME: {
                const int where = rule->m_values[i];
                if (mob == m_mob) {
                    result = 0;
                    break;
                }
                float height = mob->GetPos1a70().y - m_mob->m_pos1a70.y;
                if (m_memory.Func7CF40()) height = m_memory.m_position70.y - m_mob->m_pos1a70.y;
                result = IsWhere(height, where);
                break;
            }
            case CONDITION_LEVEL_ABOVE:
                result = CheckLevel(mob, rule->m_values[i], rule->m_who[i], 1);
                break;
            case CONDITION_LEVEL_UP_TO:
                result = CheckLevel(mob, rule->m_values[i], rule->m_who[i], 0);
                break;
            case CONDITION_ACTION_0:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsInAction(mob, 0, 0);
                break;
            case CONDITION_ACTION_1:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsInAction(mob, 1, 0);
                break;
            case CONDITION_ACTION_2:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsInAction(mob, 2, 0);
                break;
            case CONDITION_ACTION_3:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsInAction(mob, 3, 0);
                break;
            case CONDITION_ACTION_4:
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                result = IsInAction(mob, 4, rule->m_values[i]);
                break;
            case CONDITION_ACTION_5: {
                if (rule->m_who[i] == 1 && m_memory.Func7D140()) return 0;
                std::vector<int> states;
                std::vector<int> actions;
                states.push_back(MOB_STATE_SKILL);
                actions.push_back(419);
                if (!IsIn(mob, mob->m_sub11d0.m_state3f0, states, actions)) {
                    result = 0;
                    break;
                }
                result = 1;
                break;
            }
            case CONDITION_ACTION_6:
                if (!CanJudge(rule->m_who[i])) return 0;
                result = IsInAction(mob, 6, 0);
                break;
            case CONDITION_ULTIMATE_ID: {
                const int id = rule->m_values[i];
                const int slot = mob->Action().GetActiveSkillSlot();
                if (slot < 4 || slot > 5 || !sub_140086cd0(mob, slot, 15, 0)) {
                    result = 0;
                    break;
                }
                const MobSkillInfo* skill = mob->GetSkillInfo(slot);
                if (skill != nullptr && skill->m_id0a == id) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            }
            case CONDITION_AIMS_OTHER_GIANT_4:
                if (!CanJudge(rule->m_who[i])) return 0;
                result = AimsAtOtherGiant(mob, 4);
                break;
            case CONDITION_AIMS_OTHER_GIANT_6:
                if (!CanJudge(rule->m_who[i])) return 0;
                result = AimsAtOtherGiant(mob, 6);
                break;
            case CONDITION_ENEMIES_ON_GROUND: {
                const int least = rule->m_values[i];
                Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
                int count = 0;
                for (int j = 0; j < 14; ++j) {
                    if (battle->GetMob(j) == nullptr || battle->sub_140156480(m_mob->m_index44, j)) continue;
                    Mob* other = battle->GetMob(j);
                    if ((other->m_flags54 & 0x30) && !other->IsLowInAir(-1.0f)) ++count;
                }
                result = least < count;
                break;
            }
            case CONDITION_HEIGHT_68:
                if (!CanJudge(rule->m_who[i])) return 0;
                result = IsAtHeight(mob, rule->m_values[i]);
                break;
            case CONDITION_OTHER_GIANT_GAUGE_FROM:
                if (!CanJudge(rule->m_who[i])) return 0;
                result = CheckOtherGiantGauge(mob, rule->m_values[i], 1);
                break;
            case CONDITION_OTHER_GIANT_GAUGE_BELOW:
                if (!CanJudge(rule->m_who[i])) return 0;
                result = CheckOtherGiantGauge(mob, rule->m_values[i], 0);
                break;
            case CONDITION_SKILL_PHASE:
                if (!CanJudge(rule->m_who[i])) return 0;
                if (mob->m_sub11d0.m_state3f0 != MOB_STATE_SKILL ||
                    reinterpret_cast<Command*>(mob->m_state4e8)
                            ->m_bufferedResultEA0.m_resolvedEntry20.m_receiverType4c != 1) {
                    result = 0;
                    break;
                }
                switch (rule->m_values[i]) {
                    case 1:
                        if (mob->Action().IsCurrentAnimFinished()) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    case 2:
                        if (mob->Action().HasActiveAnimEntry()) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    default:
                        result = 1;
                        break;
                }
                break;
            case CONDITION_LIST_HAS: {
                if (!CanJudge(rule->m_who[i])) return 0;
                result = m_memory.m_queue1d8.Has(static_cast<short>(rule->m_values[i]));
                break;
            }
            case CONDITION_LIST_LACKS: {
                if (!CanJudge(rule->m_who[i])) return 0;
                result = m_memory.m_queue1d8.Lacks(static_cast<short>(rule->m_values[i]));
                break;
            }
            case CONDITION_NEAR_GROUND: {
                if (!CanJudge(rule->m_who[i])) return 0;
                const int most = rule->m_values[i];
                const Eva::EmVector position = mob->GetPos();
                if (position.y - mob->GetGroundHeight() > static_cast<float>(most)) {
                    result = 0;
                } else {
                    result = 1;
                }
                break;
            }
            case CONDITION_TRANSFORMATION:
                if (!CanJudge(rule->m_who[i])) return 0;
                switch (rule->m_values[i]) {
                    case 0:
                        if (mob->GetFormKind() == -1) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    case 1:  // on the way
                        if (mob->m_sub11d0.m_state3f0 == MOB_STATE_SKILL &&
                            reinterpret_cast<Command*>(mob->m_state4e8)
                                    ->m_bufferedResultEA0.m_resolvedEntry20.m_receiverType4c == 4 &&
                            mob->GetFormKind() != -1 && mob->Action().HasActiveAnimEntry()) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    default:
                        if (mob->GetFormKind() != -1) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                }
                break;
            case CONDITION_LIMIT_BURST: {
                if (!CanJudge(rule->m_who[i])) return 0;
                Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
                switch (rule->m_values[i]) {
                    case 0:
                        if (mob->m_sub11d0.m_state3f0 == MOB_STATE_OVERLIMIT) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    case 1:
                        if (GetGauges(battle).IsUsed(battle->GetSide(mob->m_index44))) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    case 2:
                        if (GetGauges(battle).IsUsed(battle->GetSide(mob->m_index44))) {
                            result = IsBurstTimeReached(battle, mob);
                        } else {
                            result = 0;
                        }
                        break;
                    case 4:
                        if (GetGauges(battle).IsUsed(battle->GetSide(mob->m_index44))) {
                            result = !IsBurstTimeReached(battle, mob);
                        } else {
                            result = 0;
                        }
                        break;
                    default:
                        if (!GetGauges(battle).IsUsed(battle->GetSide(mob->m_index44))) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                }
                break;
            }
            case CONDITION_BLOCKS:
                result = mob->m_sub11d0.m_state3f0 == MOB_STATE_DAMAGE_GUARD;
                break;
            case CONDITION_SUPER_TYPE: {
                const int type = rule->m_values[i];
                const int slot = mob->Action().GetActiveSkillSlot();
                if (slot < 0 || slot > 3) {
                    result = 0;
                    break;
                }
                const MobStatsB0::SkillData* skill = mob->m_stats0b0.GetSkills()[slot].m_data00;
                if (skill == nullptr) {
                    result = 0;
                    break;
                }
                if (!sub_140086cd0(mob, slot, 0, skill->m_unk34)) {
                    result = 0;
                    break;
                }
                switch (type) {
                    case 0:
                        switch (static_cast<short>(skill->m_kind36)) {
                            case 1:
                            case 6:
                            case 10:
                                result = 1;
                                break;
                            default:
                                result = 0;
                                break;
                        }
                        break;
                    case 1:
                        if (skill->m_kind36 == 0 || skill->m_kind36 == 5 || skill->m_kind36 == 9) {
                            result = 1;
                        } else {
                            result = 0;
                        }
                        break;
                    case 2:
                        result = HasConditions31000(reinterpret_cast<Command*>(mob->m_state4e8)->m_skillBcmD58[slot]);
                        break;
                    default:
                        result = 0;
                        break;
                }
                break;
            }
            case CONDITION_PARTNERS_DOWN: {
                const int wanted = rule->m_values[i];
                int count = 0;
                Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
                if (battle != nullptr) {
                    for (int j = 0; j < 14; ++j) {
                        Mob* other = battle->GetMob(j);
                        if (other == nullptr || other->vf65()) continue;
                        if (!battle->Func156210(mob->m_index44, other->m_index44)) continue;
                        if (!battle->sub_140156480(mob->m_index44, other->m_index44)) continue;
                        if (other->vf62()) ++count;
                    }
                }
                result = wanted > 0 ? count == wanted : count >= 1;
                break;
            }
            case CONDITION_TARGET_FACING:
                result = CheckTargetFacing(mob, rule->m_values[i]);
                break;
            case CONDITION_ACTION_7:
                result = IsInAction(mob, 7, 0);
                break;
            case CONDITION_HOLDS: {
                const int free = rule->m_values[i];
                if (mob->m_mode40 != 3 || m_mob == nullptr) {
                    result = 0;
                    break;
                }
                const int holds = m_mob->Func0BAE60();
                switch (free) {
                    case 0:
                        result = holds;
                        break;
                    case 1:
                        result = !holds;
                        break;
                    default:
                        result = 0;
                        break;
                }
                break;
            }
            case CONDITION_COOLDOWN_OVER:
                if (m_memory.Func7CEA0(rule->m_values[i]) > 0.0f) {
                    result = 0;
                } else {
                    result = 1;
                }
                break;
            case CONDITION_COOLDOWN_RUNS:
                if (m_memory.Func7CEA0(rule->m_values[i]) > 0.0f) {
                    result = 1;
                } else {
                    result = 0;
                }
                break;
            case CONDITION_PLAYER:
                switch (mob->GetControlKind()) {
                    case 0:
                    case 2:
                        result = 1;
                        break;
                    default:
                        result = 0;
                        break;
                }
                break;
            case CONDITION_COMPUTER:
                switch (mob->GetControlKind()) {
                    case 1:
                    case 3:
                        result = 1;
                        break;
                    default:
                        result = 0;
                        break;
                }
                break;
            case CONDITION_NONE:
                ++empty;
                continue;
        }
        if (!result) break;
    }
    if (empty == 3) result = 1;
    switch (rule->m_order) {
        case 20:
            if (m_memory.m_flags_e0 & 1) result = 0;
            break;
        case 22: {
            // Not while its target aims at it.
            Mob* target = m_mob->GetAimed();
            if (target != nullptr && target->m_index44 == m_mob->m_index44) result = 0;
            break;
        }
        case 32:
        case 33:
        case 34:
            if (m_memory.m_flags_e0 & 0x40) result = 0;
            break;
    }
    return result;
}

// Whether the fighter is in an action of this kind. Kind 4 has two parts.
int BattleAI::IsInAction(Mob* mob, int kind, int part) {
    int result = 0;
    std::vector<int> states;
    std::vector<int> actions;
    switch (kind) {
        case 0:
            states.push_back(MOB_STATE_GUARD);
            break;
        case 1:
            states.push_back(MOB_STATE_SKILL);
            actions.push_back(600);
            actions.push_back(610);
            actions.push_back(620);
            actions.push_back(630);
            actions.push_back(640);
            break;
        case 2:
            states.push_back(MOB_STATE_SKILL);
            actions.push_back(360);
            break;
        case 3:
            states.push_back(MOB_STATE_SKILL);
            actions.push_back(460);
            actions.push_back(461);
            break;
        case 4: {
            states.push_back(MOB_STATE_SKILL);
            const std::vector<int> first = {440, 441};
            const std::vector<int> second = {445, 446};
            switch (part) {
                case 0:
                    actions.insert(actions.end(), first.begin(), first.end());
                    break;
                case 1:
                    actions.insert(actions.end(), second.begin(), second.end());
                    break;
                case 2:
                    actions.insert(actions.end(), first.begin(), first.end());
                    actions.insert(actions.end(), second.begin(), second.end());
                    break;
            }
            break;
        }
        case 5:
            states.push_back(MOB_STATE_SKILL);
            actions.push_back(419);
            break;
        case 6:
            states.push_back(MOB_STATE_SWAY);
            break;
        case 7:
            states.push_back(MOB_STATE_JUST_GUARD);
            states.push_back(MOB_STATE_JUST_GUARD_DAMAGE);
            break;
        default:
            return result;
    }
    if (IsIn(mob, mob->m_sub11d0.m_state3f0, states, actions)) result = 1;
    return result;
}

int BattleAI::Check190(int set) {
    if (m_memory.m_unk188 == 0) return 0;
    if (set) {
        if (m_memory.m_unk190 < 0.0f) return 0;
    } else {
        if (m_memory.m_unk194 < 0.0f) return 0;
        if (!(m_memory.m_unk190 < 0.0f)) return 0;
    }
    return 1;
}

int BattleAI::CheckOtherGiantGauge(Mob* mob, int percent, int from) {
    if (!sub_140086640(mob)) return 0;
    const int enough = mob->GetVal672c() / mob->GetVal6728() >= percent * 0.01f;
    const int less = !enough;
    return from ? enough : less;
}

int BattleAI::AimsAtOtherGiant(Mob* mob, int state) {
    Mob* target = mob->GetAimed();
    if (target != nullptr && sub_140086640(target) && *sub_1400bbfb0(target, m_mob) == state) return 1;
    return 0;
}

int BattleAI::CheckTimer(int index, float seconds, int from) {
    if (static_cast<unsigned int>(index) >= 4) return 0;
    const int over = ToSeconds(m_memory.m_times110[index]) >= seconds;
    const int below = !over;
    return from ? over : below;
}

// Whether the fighter with this index is in the battle, not down, and on this
// side (ally 1) or on the other one (0).
int BattleAI::IsFighting(int index, int ally) {
    Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
    Mob* mob = battle->GetMob(index);
    if (mob != nullptr && !mob->vf62() && !mob->vf65() && battle->sub_140156480(index, m_mob->m_index44) == ally) {
        return 1;
    }
    return 0;
}

int BattleAI::IsGiantState(Mob* mob, int state) {
    if (!sub_140086830(mob)) return 0;
    return mob->Func0BBE70() == state;
}

int BattleAI::CheckGiantGauge(Mob* mob, int percent, int from) {
    if (!sub_140086830(mob)) return 0;
    const int enough = mob->GetVal672c() / mob->GetVal6728() >= percent * 0.01f;
    const int less = !enough;
    return from ? enough : less;
}

int BattleAI::AimsAtGiant(Mob* mob, int state) {
    Mob* target = mob->GetAimed();
    if (target != nullptr && sub_140086830(target) && *sub_1400bbfb0(target, m_mob) == state) return 1;
    return 0;
}

// Compares the level of the fighter, or the highest level of the enemies if
// the rule names the target.
int BattleAI::CheckLevel(Mob* mob, int level, int who, int above) {
    if (level < 0) return 0;
    int highest = 0;
    switch (who) {
        case 0:
        case 2:
            highest = mob->m_stats0b0.m_level04c;
            break;
        case 1: {
            Core::MainSystem* battle = Core::MainSystem::GetInstancePtr();
            if (battle != nullptr) {
                for (int i = 0; i < 14; ++i) {
                    Mob* other = battle->GetMob(i);
                    if (other == nullptr || battle->sub_140156480(other->m_index44, m_mob->m_index44)) continue;
                    if (other->m_stats0b0.m_level04c > highest) highest = other->m_stats0b0.m_level04c;
                }
            }
            break;
        }
    }
    if (above) {
        if (level >= highest) return 0;
    } else {
        if (level < highest) return 0;
    }
    return 1;
}

// Where the goal is: 0 above the head of the fighter, 1 at the head, 2 below.
int BattleAI::IsAtHeight(Mob* mob, int height) {
    sub_140085f90(m_memory);
    Eva::EmVector head = Eva::EmMathConst::vW;
    m_mob->m_body4d8->vf66(&head, 4);
    const float goal = m_memory.m_position70.y - m_mob->m_pos1a70.y;
    int where = 1;
    if (goal < head.y) {
        where = 2;
    } else if (goal >= head.y + 0.5f) {
        where = 0;
    }
    return height == where;
}

int BattleAI::IsInRange(unsigned int range, int who, int value) {
    Mob* target = GetTarget(m_mob->m_sub1fd0);
    unsigned int now = m_memory.m_unk6c;
    if (who == 2) {
        target = m_memory.m_target48;
        now = m_memory.m_range90;
    }
    if (m_memory.Func7CF40() || target != nullptr) return now == range;
    return 0;
}

// How the target stands to the fighter: 0 looks at it, 1 looks away, 2 and 3
// the sides.
int BattleAI::CheckTargetFacing(Mob* mob, int facing) {
    Mob* target = m_mob->GetAimed();
    if (target == nullptr) return 0;
    Eva::EmVector way = Flat(Subtract(m_mob->m_pos1a70, target->m_pos1a70));
    Eva::EmVector look = target->GetDir1cd0();
    look.y = 0.0f;
    Normalize(&look);
    Normalize(&way);
    int result = 0;
    switch (facing) {
        case 0:
        case 1:
            result = Dot(way, look) > 1.2167964e-08f;
            if (facing == 1) result = !result;
            break;
        case 2:
        case 3:
            result = BattleUtil::GetSide(&look, &way) == facing;
            break;
    }
    return result;
}

// Whether a rule may ask about this fighter; Func7D140 can forbid it for the
// target.
int BattleAI::CanJudge(int who) {
    if (who == 1 && m_memory.Func7D140()) return 0;
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
