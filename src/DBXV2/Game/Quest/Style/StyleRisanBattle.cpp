// The battles on several stages at once, styles 4 and 5 (see the header).
#include "Game/Quest/QuestCommandViews.h"

#include "Eva/EmMath.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/StageGateTable.h"
#include "Game/Common/StringUtil.h"
#include "Game/Quest/QuestBGM.h"
#include "Game/Quest/Style/StyleRisanBattle.h"
#include "XG/HavokWorld.h"
#include "XG/MapObject.h"

namespace XG {
namespace Game {
namespace Battle {
void sub_140032a20(char* output, const char* format, ...);  // a sprintf
}  // namespace Battle

namespace Quest {

int sub_140771dd0(AreaChange* change);
int sub_140816010();  // how many fighters the own side has. GUESS

namespace Style {

// The map objects of the present stage (dat_1415827e8). GUESS: names.
struct RisanMapObjects {
    MapBodyId* FindBody(int object);          // 0x1402698c0
    MapObject* Get(int object);               // 0x140269940
    MapObject* FindByName(const char* name);  // 0x140269980
    void Enable(int object);                  // 0x140269a00
    void Disable(int object);                 // 0x140269a80
    int PlayEffect(int kind, int effect, const Eva::EmVector* position, const Eva::EmVector* direction,
                   MapObject* object);         // 0x140267e80
    void StopEffect(int handle, int at_once);  // 0x140267f00
    void SetHitCallback(int object, void (*callback)(void*, const void*, void*, void*), void* data);  // 0x14026a5d0
    void sub_14026a930(MapObject* object);

    unsigned char m_unknown000[0x928];
    int m_stage928;
};
extern RisanMapObjects* g_1415827e8;

// The broken objects of each stage (dat_1415822c8).
struct RisanBreakRecord {
    void sub_14026f4b0(int stage, int object);
};
extern RisanBreakRecord* g_1415822c8;

struct RisanMap {
    unsigned char m_unknown00[0x70];
    HavokWorld* m_world70;
};
extern std::vector<RisanMap*> g_141587a58;

// The rates of the boss, by the number of fighters on its stage (0x1414c2060).
struct RisanRates {
    float m_rates00[15];
};
extern const RisanRates g_risanRates[];

void OnHoleHit(void* object, const void* hit, void* a, void* guard);  // 0x14081daa0

static const char* g_gateOutFormat = "GATE_EXP_OUT_";
static const char* g_gateOutName = "GATE_EXP_OUT_0";
static const char* g_gateInName = "GATE_EXP_IN";
static const char* g_portFormat = "RISAN_BLOW_FIRE_PORT_";
static const char* g_holeFormat = "hRISAN_Worm_Hole_";

enum HoleEffect {
    kHoleHit = 0x5f0,
    kHoleOpen = 0x5f1,
    kHoleBreak = 0x5f2,
};

// Bits of the casts.
enum {
    kCastOut = 2,             // 2f8: beaten or not there yet
    kCastIn = 4,              // 2f8
    kCastBossStrong = 0x40000,  // 2fc
    kCastIsBoss = 8,          // 304, from the quest file
    kCastIsGuard = 0x10,      // 304
};

inline EventCast* AsCast(StyleCast* cast) { return reinterpret_cast<EventCast*>(cast); }
// The slot is named after the character, but it gives the stage of the cast.
inline int GetCastStage(EventCast* cast) { return cast->GetCharaCode(); }
inline bool IsOnStage(int stage, EventCast* cast) { return stage == cast->GetCharaCode(); }
// Whether a bit was set (or cleared) since the last update.
inline int IsChanged2fc(EventCast* cast, unsigned int mask, int on) {
    if (on) {
        return !(cast->m_snapFlags46c & mask) && (cast->m_flagWord2fc & mask);
    }
    return (cast->m_snapFlags46c & mask) && !(cast->m_flagWord2fc & mask);
}
inline int CountCasts(CommandQuest* quest) {
    if (quest->m_casts960 == nullptr) {
        return 0;
    }
    return quest->m_casts960->GetCount();
}
inline bool IsStage(int stage) { return stage >= 0 && static_cast<unsigned int>(stage) < StyleRisanBattle::kStageCount; }

inline Eva::EmVector Sum(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}
// A direction turned by a matrix.
inline Eva::EmVector Turn(Eva::EmVector v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline StyleRisanBattle::Group* StyleRisanBattle::FindGroupInline(int stage) {
    for (unsigned int i = 0; i < kGroupCount; i++) {
        if (m_groups16a8[i].m_out18 != nullptr && m_groups16a8[i].m_out18->m_target24 == stage) {
            return &m_groups16a8[static_cast<int>(i)];
        }
    }
    return nullptr;
}

inline StyleRisanBattle::Group* StyleRisanBattle::FindGroupOf(EventCast* guard) {
    for (unsigned int i = 0; i < kGroupCount; i++) {
        if (m_groups16a8[i].m_guard00 == guard) {
            return &m_groups16a8[static_cast<int>(i)];
        }
    }
    return nullptr;
}

__forceinline StyleRisanBattle::Gate* StyleRisanBattle::SetGateInline(int list, int index, const char* name, int stage,
                                                               int target, int open) {
    CommandBattle* battle = g_1415681c0;
    if (battle != nullptr && static_cast<unsigned int>(list) <= kListCount - 1 &&
        index >= 0 && static_cast<unsigned int>(index) < kGateCount) {
        m_gates24[list][index].m_stage20 = stage;
        m_gates24[list][index].m_target24 = target;
        Gate* gate = &m_gates24[list][index];
        Common::CopyString(gate->m_name00, sizeof(gate->m_name00), name);
        battle->m_gates6f38.SetGate(stage, index, gate->m_name00, target, open);
        return gate;
    }
    return nullptr;
}

__forceinline void StyleRisanBattle::SwitchGate(int stage, int on) {
    CommandBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        // Written out: with IsStage the stage is loaded before the test of the battle.
        if (stage >= 0 && static_cast<unsigned int>(stage) < kStageCount && m_centre18 == battle->m_stage6f20) {
            battle->m_gates6f38.SetUnknown10(m_centre18, stage, on);
        }
    }
}

__forceinline void StyleRisanBattle::StopHoleEffectInline(Group* group) {
    if (group == nullptr) {
        return;
    }
    RisanMapObjects* objects = g_1415827e8;
    if (objects != nullptr && FindHole(group->m_index08) != nullptr && group->m_effect34 >= 0) {
        objects->StopEffect(group->m_effect34, 1);
        group->m_effect34 = -1;
    }
}

StyleRisanBattle::StyleRisanBattle(int layout)
    : m_layout10(layout), m_boss14(-1), m_centre18(-1), m_count1c(0), m_strength20(-1), m_step18a0(nullptr), m_portName18a8("") {
    ClearGroups();
}

void StyleRisanBattle::vf06() {
    CommandQuest* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    RisanMapObjects* objects = g_1415827e8;
    if (objects == nullptr) {
        return;
    }
    EventCast* boss = quest->GetCast(m_boss14);
    if (boss != nullptr) {
        boss->m_flagWord2fc &= ~kCastBossStrong;
    }
    for (int i = 0; i < kGroupCount; i++) {
        Group* group = &m_groups16a8[i];
        EventCast* guard = group->m_guard00;
        if (guard == nullptr) {
            continue;
        }
        MapObject* hole = FindHole(group->m_index08);
        if (hole == nullptr) {
            continue;
        }
        objects->SetHitCallback(hole->GetIndex(), OnHoleHit, guard);
        if (objects->m_stage928 == m_centre18) {
            if (guard->m_flagWord2f8 & kCastOut) {
                hole->SetFlag10000(0);
                objects->sub_14026a930(hole);
            } else {
                hole->Reset(1);
            }
        }
    }
    UpdateHoles();
    ResetHoleBodies();
    m_strength20 = -1;
}

void StyleRisanBattle::vf12(StyleCast* cast) {
    EventCast* guard = AsCast(cast);
    if (guard == nullptr || FindGroupOf(guard) == nullptr) {
        return;
    }
    Group* group = FindGroupOf(guard);
    if (group == nullptr) {
        return;
    }
    RisanMapObjects* objects = g_1415827e8;
    if (objects == nullptr) {
        return;
    }
    MapObject* hole = FindHole(group->m_index08);
    if (hole != nullptr) {
        objects->sub_14026a930(hole);
        objects->Disable(hole->GetIndex());
        PlayHoleEffect(group, 1, kHoleBreak);
        SwitchGate(group->m_stage20, 1);
    }
}

void StyleRisanBattle::vf17(int command, int index) {
    switch (command) {
    case kEnableGate:
        if (index < 0) {
            if (g_1415681b8 != nullptr) {
                const short* stages = g_1415681b8->m_stages468;
                if (stages != nullptr) {
                    for (int i = 1; i < kListCount; i++) {
                        int stage = stages[i];
                        if (IsStage(stage)) {
                            SwitchGate(stage, 1);
                        }
                    }
                }
            }
        } else {
            Group* group = GetGroup(index);
            if (group != nullptr) {
                EnableGate(group->m_stage20);
            }
        }
        break;
    case kDisableGate:
        if (index < 0) {
            DisableGates();
        } else {
            Group* group = GetGroup(index);
            if (group != nullptr) {
                DisableGate(group->m_stage20);
            }
        }
        break;
    case kShowHole:
        if (index < 0) {
            if (g_1415681b8 != nullptr) {
                const short* stages = g_1415681b8->m_stages468;
                if (stages != nullptr) {
                    for (int i = 1; i < kListCount; i++) {
                        int stage = stages[i];
                        if (IsStage(stage)) {
                            ShowHole(stage);
                        }
                    }
                }
            }
        } else {
            Group* group = GetGroup(index);
            if (group != nullptr) {
                ShowHole(group->m_stage20);
            }
        }
        break;
    case kHideHole:
        if (index < 0) {
            HideHoles();
        } else {
            Group* group = GetGroup(index);
            if (group != nullptr) {
                HideHole(group->m_stage20);
            }
        }
        break;
    case kPlayHoleHit: {
        RisanMapObjects* objects = g_1415827e8;
        if (objects != nullptr) {
            Group* group = GetGroup(index);
            if (group != nullptr) {
                MapObject* hole = FindHole(group->m_index08);
                if (hole != nullptr) {
                    // The game does not set the offset that it turns.
                    Eva::EmVector offset;
                    Eva::EmMatrix matrix = hole->m_matrix;
                    Eva::EmVector position = matrix.Row(3);
                    offset = Sum(Turn(offset, hole->m_matrix), Eva::EmMathConst::vW);
                    objects->PlayEffect(1, kHoleHit, &position, &offset, hole);
                }
            }
        }
        break;
    }
    }
}

void StyleRisanBattle::vf16() {
    ClearGroups();
    m_boss14 = -1;
    m_centre18 = -1;
    m_count1c = 0;
}

int StyleRisanBattle::vf15() {
    CommandQuest* quest = g_1415681b8;
    int is_empty = 1;
    int is_leaving = 0;
    if (quest != nullptr) {
        for (unsigned int i = 0; i < quest->GetSideCount(); i++) {
            EventCast* cast = quest->GetSideCast(i);
            if (cast != nullptr && cast->m_flags2f8.b5 && !cast->IsActionDone()) {
                int centre = m_centre18;
                if (cast->GetCharaCode() == centre) {
                    is_empty = 0;
                } else if (cast->IsLeaving()) {
                    is_leaving = 1;
                }
            }
        }
    }
    if (!is_empty || is_leaving) {
        return 0;
    }
    return 2;
}

int StyleRisanBattle::GetType() {
    switch (m_layout10) {
    case kLayoutStar:
        return 4;
    case kLayoutChain:
        return 5;
    }
    return 4;
}

EventCast* StyleRisanBattle::FindGuardOfHole(int object) {
    if (g_1415827e8 == nullptr) {
        return nullptr;
    }
    MapObject* target = g_1415827e8->Get(object);
    if (target == nullptr) {
        return nullptr;
    }
    EventCast* guard = nullptr;
    if (g_1415681c0 != nullptr) {
        for (int i = 0; i < m_count1c; i++) {
            Group* group = GetGroup(i);
            if (group != nullptr && group->m_guard00 != nullptr) {
                MapObject* hole = FindHole(group->m_index08);
                if (hole != nullptr && hole == target) {
                    guard = group->m_guard00;
                    break;
                }
            }
        }
    }
    return guard;
}

EventCast* StyleRisanBattle::FindGuard(int stage) {
    if (g_1415681c0 != nullptr) {
        Group* group = FindGroupInline(stage);
        if (group != nullptr) {
            return group->m_guard00;
        }
    }
    return nullptr;
}

StyleRisanBattle::Group* StyleRisanBattle::FindGroup(int stage) { return FindGroupInline(stage); }

void StyleRisanBattle::vf02() {
    CommandQuest* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    ClearGroups();
    const short* stages = quest->m_stages468;
    if (stages == nullptr) {
        return;
    }
    CommandBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        battle->m_gates6f38.ClearStates();
        battle->m_gates6f38.Clear();
    }
    int previous = stages[0];
    m_centre18 = previous;
    int count = 0;
    if (previous >= 0) {
        for (int i = 1; i < kListCount; i++) {
            int stage = stages[i];
            if (!IsStage(stage)) {
                continue;
            }
            switch (m_layout10) {
            case kLayoutStar:
                if (static_cast<unsigned int>(count) < kGroupLimit) {
                    std::string format(g_gateOutFormat);
                    format += "%d";
                    char name[0x80];
                    Battle::sub_140032a20(name, format.c_str(), count);
                    m_groups16a8[count].m_from10 = m_centre18;
                    m_groups16a8[count].m_stage20 = stage;
                    m_groups16a8[count].m_out18 = SetGate(0, count, name, m_centre18, stage, 1);
                    m_groups16a8[count].m_in28 = SetGateInline(i, 0, g_gateInName, stage, m_centre18, 1);
                    m_groups16a8[count].m_index08 = count;
                    m_groups16a8[count].m_isNextToCentre0c = 1;
                }
                break;
            case kLayoutChain:
                if (static_cast<unsigned int>(count) < kGroupLimit) {
                    m_groups16a8[count].m_from10 = previous;
                    m_groups16a8[count].m_stage20 = stage;
                    m_groups16a8[count].m_out18 = SetGateInline(i - 1, 0, g_gateOutName, previous, stage, 0);
                    m_groups16a8[count].m_in28 = SetGateInline(i, 1, g_gateInName, stage, previous, 0);
                    m_groups16a8[count].m_index08 = count;
                    m_groups16a8[count].m_isNextToCentre0c = previous == m_centre18;
                    previous = stage;
                }
                break;
            }
            count++;
            if (static_cast<unsigned int>(count) >= kGroupLimit) {
                count = kGroupLimit;
            }
        }
    }
    m_count1c = count;
}

int StyleRisanBattle::IsRunning() const { return reinterpret_cast<const CommandStyleFlags*>(this)->m_isRunning08; }
int StyleRisanBattle::IsActive() const { return reinterpret_cast<const CommandStyleFlags*>(this)->m_isActive08; }

void StyleRisanBattle::vf03(StyleCast* setup, StyleCast* cast) {
    if (setup != nullptr && cast != nullptr && (AsCast(cast)->m_flags304 & kCastIsBoss)) {
        m_boss14 = AsCast(cast)->GetPlayerIndex();
    }
}

void StyleRisanBattle::vf05() {
    CommandQuest* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    RisanBreakRecord* record = g_1415822c8;
    for (int i = 0; i < CountCasts(quest); i++) {
        EventCast* cast = QmlIdToEventCast(i);
        if (cast == nullptr || !(cast->m_flags304 & kCastIsGuard)) {
            continue;
        }
        cast->m_flagWord2f8 |= kCastIn;
        if (cast->IsSpawned() && !(cast->m_flagWord2fc & 0x80000)) {
            cast->PlayEffect(0, 1, 0);
        }
        cast->m_flagWord2f8 |= kCastOut;
        cast->m_flagWord2fc |= 2;
        Group* group = FindGroupInline(GetCastStage(cast));
        if (group != nullptr && group->m_guard00 == nullptr) {
            group->m_guard00 = cast;
            group->m_effect34 = -1;
            MapObject* hole = FindHole(group->m_index08);
            if (hole != nullptr) {
                record->sub_14026f4b0(m_centre18, hole->GetIndex());
            }
        }
    }
    if (m_boss14 < 0) {
        xv2p_DprintfPatched2("Error! RisanBoss Unregistered!");
    }
    ResetHoleBodies();
}

void StyleRisanBattle::Update(float dt) {
    if (m_step18a0 != nullptr) {
        (this->*m_step18a0)(dt);
    }
    BringBeatenBack(dt);
    sub_140820a40(dt);
    UpdateStrength();
    if (g_1415681b8 != nullptr && g_1415681b8->m_bgm950 != nullptr) {
        g_1415681b8->m_bgm950->SetFlag(2, reinterpret_cast<const CommandStyleFlags*>(this)->m_isRunning08);
    }
}

void StyleRisanBattle::UpdateHoles() {
    for (int i = 0; i < kGroupCount; i++) {
        Group* group = &m_groups16a8[i];
        EventCast* guard = group->m_guard00;
        if (guard == nullptr) {
            continue;
        }
        CommandBattle* battle = g_1415681c0;
        if (battle == nullptr) {
            continue;
        }
        RisanMapObjects* objects = g_1415827e8;
        if (objects == nullptr) {
            continue;
        }
        MapObject* hole = FindHole(group->m_index08);
        if (hole == nullptr || group->m_from10 != battle->m_stage6f20 || m_centre18 != battle->m_stage6f20) {
            continue;
        }
        int is_in = guard->m_flags2f8.b2;
        int is_out = guard->m_flagWord2f8 & kCastOut;
        if (!is_out && is_in) {
            hole->ClearFlag10000(1);
            PlayHoleEffect(group, 1, kHoleOpen);
            objects->Enable(hole->GetIndex());
            battle->m_gates6f38.SetUnknown10(m_centre18, group->m_stage20, 0);
        } else if (is_out || !is_in) {
            hole->SetFlag10000(0);
            StopHoleEffect(group);
            objects->Disable(hole->GetIndex());
            battle->m_gates6f38.SetUnknown10(m_centre18, group->m_stage20, 1);
        }
    }
}

// 0 to 3.
inline float LimitRate(float rate) {
    rate = rate < 0.0f ? 0.0f : rate;
    return rate > g_141112ee0 ? g_141112ee0 : rate;
}

void StyleRisanBattle::SetRates(EventCast* cast, const float* rates) {
    EventMobSpec& spec = cast->m_spec40;
    spec.SetRate0(rates[0]);
    spec.SetRate1(rates[1]);
    spec.SetRate2(rates[2]);
    if (rates[3] >= 0.0f) spec.SetRate3(rates[3]);
    if (rates[4] >= 0.0f) spec.SetRate4(rates[4]);
    if (rates[5] >= 0.0f) spec.SetRate5(rates[5]);
    if (rates[6] >= 0.0f) spec.SetRate6(rates[6]);
    if (rates[7] >= 0.0f) spec.SetRate7(rates[7]);
    if (rates[8] >= 0.0f) spec.SetRate8(rates[8]);
    if (rates[9] >= 0.0f) spec.SetRate9(rates[9]);
    if (rates[10] >= 0.0f) spec.SetRate10(rates[10]);
    if (rates[11] >= 0.0f) spec.SetRate11(rates[11]);
    if (rates[12] >= 0.0f) spec.SetRate12(rates[12]);
    if (rates[13] >= 0.0f) spec.SetRate13(LimitRate(rates[13]));
    if (rates[14] >= 0.0f) spec.SetRate14(LimitRate(rates[14]));
}

const char* StyleRisanBattle::GetPortName(int number) {
    if (g_1415681b8 != nullptr && g_1415681b8->GetHost() != nullptr) {
        std::string format(g_portFormat);
        format += "%d";
        char name[0x80];
        Battle::sub_140032a20(name, format.c_str(), number);
        m_portName18a8 = name;
    }
    return m_portName18a8.c_str();
}

MapObject* StyleRisanBattle::FindHole(int index) {
    if (index < 0) {
        return nullptr;
    }
    std::string name("");
    {
        std::string format(g_holeFormat);
        format += "%d";
        char buffer[0x80];
        Battle::sub_140032a20(buffer, format.c_str(), index);
        name = buffer;
    }
    return g_1415827e8 != nullptr ? g_1415827e8->FindByName(name.c_str()) : nullptr;
}

int StyleRisanBattle::IsFighting(int index) {
    CommandQuest* quest = g_1415681b8;
    if (quest != nullptr) {
        EventCast* cast = quest->GetCast(index);
        if (cast != nullptr && !cast->IsActionDone() && IsOnStage(m_centre18, cast) && GetCastStage(cast) >= 0 &&
            cast->m_value3a4 != kStageCount) {
            return 1;
        }
    }
    return 0;
}

StyleRisanBattle::Gate* StyleRisanBattle::SetGate(int list, int index, const char* name, int stage, int target,
                                                  int open) {
    return SetGateInline(list, index, name, stage, target, open);
}

void StyleRisanBattle::DisableGate(int stage) { SwitchGate(stage, 0); }

void StyleRisanBattle::DisableGates() {
    if (g_1415681b8 != nullptr) {
        const short* stages = g_1415681b8->m_stages468;
        if (stages != nullptr) {
            for (int i = 1; i < kListCount; i++) {
                int stage = stages[i];
                if (IsStage(stage)) {
                    SwitchGate(stage, 0);
                }
            }
        }
    }
}

void StyleRisanBattle::EnableGate(int stage) { SwitchGate(stage, 1); }

void StyleRisanBattle::HideHole(int stage) {
    CommandBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    RisanMapObjects* objects = g_1415827e8;
    if (objects != nullptr && IsStage(stage) && m_centre18 == battle->m_stage6f20) {
        Group* group = FindGroup(stage);
        if (group != nullptr && group->m_guard00 != nullptr) {
            MapObject* hole = FindHole(group->m_index08);
            if (hole != nullptr) {
                hole->SetFlag10000(0);
                StopHoleEffect(group);
                objects->Disable(hole->GetIndex());
            }
        }
    }
}

void StyleRisanBattle::HideHoles() {
    if (g_1415681b8 != nullptr) {
        const short* stages = g_1415681b8->m_stages468;
        if (stages != nullptr) {
            for (int i = 1; i < kListCount; i++) {
                int stage = stages[i];
                if (IsStage(stage)) {
                    HideHole(stage);
                }
            }
        }
    }
}

void StyleRisanBattle::ShowHole(int stage) {
    CommandBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    RisanMapObjects* objects = g_1415827e8;
    if (objects != nullptr && IsStage(stage) && m_centre18 == battle->m_stage6f20) {
        Group* group = FindGroup(stage);
        if (group != nullptr && group->m_guard00 != nullptr) {
            MapObject* hole = FindHole(group->m_index08);
            if (hole != nullptr) {
                hole->ClearFlag10000(1);
                PlayHoleEffect(group, 1, kHoleOpen);
                objects->Enable(hole->GetIndex());
            }
        }
    }
}

void StyleRisanBattle::ResetHoleBodies() {
    RisanMapObjects* objects = g_1415827e8;
    if (objects == nullptr || static_cast<int>(g_141587a58.size()) <= 0 || g_141587a58[0] == nullptr) {
        return;
    }
    HavokWorld* world = g_141587a58[0]->m_world70;
    if (world == nullptr) {
        return;
    }
    for (int i = 0; i < m_count1c; i++) {
        Group* group = GetGroup(i);
        if (group != nullptr) {
            MapObject* hole = FindHole(group->m_index08);
            if (hole != nullptr) {
                const MapBodyId* body = objects->FindBody(hole->GetIndex());
                if (body != nullptr) {
                    world->QueueMotionType(*body, 0);
                }
            }
        }
    }
}

// Those who are beaten on another stage come to the stage of the boss.
void StyleRisanBattle::BringBeatenBack(float dt) {
    CommandBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    CommandQuest* quest = g_1415681b8;
    if (quest == nullptr || Cast::sub_140818ac0() || quest->m_casts960 == nullptr) {
        return;
    }
    unsigned int count = quest->m_casts960->GetCastCount();
    for (unsigned int i = 0; i < count; i++) {
        EventCast* cast = quest->GetSideCast(i);
        if (cast == nullptr || !cast->m_flags2f8.b5 || GetCastStage(cast) == m_centre18 ||
            !(cast->m_flagWord2f8 & kCastOut)) {
            continue;
        }
        if (cast->IsLocal()) {
            if (!quest->IsDemoRunning()) {
                cast->ResetMotion();
                AreaChange* change = quest->m_areaChange908;
                change->SetupFade(cast->GetTeam(), m_centre18, nullptr, 1, 3, 2.0f, 0.1f, -1, -1);
            }
        } else {
            cast->vf15(cast->GetCharaCode(), m_centre18, 1, 1);
            Battle::Mob* mob = cast->vf37();
            if (mob != nullptr) {
                mob->vf61();
            }
            int shown = battle->m_stage6f20;
            int stage = GetCastStage(cast);
            int is_leaving = cast->IsLeaving();
            if (shown == stage) {
                if (!is_leaving) {
                    cast->Warp(m_centre18, 1);
                    cast->ResetMotion();
                    cast->JoinAlly();
                }
            } else {
                if (!is_leaving) {
                    cast->m_flagWord2fc |= 8;
                }
                cast->ResetMotion();
                cast->vf22();
            }
        }
    }
}

void StyleRisanBattle::WaitForDemo(float dt) {
    CommandQuest* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_areaChange908 != nullptr && sub_140771dd0(quest->m_areaChange908)) {
            return;
        }
        if (g_1415681c0 != nullptr && quest->m_casts960 != nullptr) {
            unsigned int count = quest->m_casts960->GetCastCount();
            for (unsigned int i = 0; i < count; i++) {
                EventCast* cast = quest->GetSideCast(i);
                if (cast != nullptr && cast->m_flags2f8.b5 && cast->m_kind2dc == 1 && !cast->m_flags2fc.b16) {
                    cast->m_flags2fc.b17 = 1;
                }
            }
        }
    }
    m_step18a0 = nullptr;
}

// The boss gets its rates by the number of fighters on its stage. While some of
// the own side are elsewhere it is strong, with an aura. Without guards it has
// the rates for all fighters.
void StyleRisanBattle::UpdateStrength() {
    const CommandStyleFlags* flags = reinterpret_cast<const CommandStyleFlags*>(this);
    if (flags->m_isRunning08 || !flags->m_isActive08) {
        return;
    }
    CommandQuest* quest = g_1415681b8;
    if (quest == nullptr || g_1415681c0 == nullptr || g_1415681c0->m_stage6f20 != m_centre18) {
        return;
    }
    EventCast* boss = quest->FindCast(m_boss14);
    if (boss == nullptr) {
        return;
    }
    Battle::Mob* mob = boss->vf37();
    if (mob == nullptr) {
        return;
    }
    int count = 0;
    for (unsigned int i = 0; i < quest->GetSideCount(); i++) {
        EventCast* cast = quest->GetSideCast(i);
        if (cast != nullptr && cast->m_flags2f8.b5 && IsOnStage(m_centre18, cast) && !cast->vf67() &&
            cast->m_kind2dc != 2) {
            count++;
        }
    }
    if (count < sub_140816010()) {
        boss->m_flagWord2fc |= kCastBossStrong;
    } else {
        boss->m_flagWord2fc &= ~kCastBossStrong;
    }
    if (count >= 0 && count < sub_140816010()) {
        SetRates(boss, g_risanRates[count].m_rates00);
    }
    if (!flags->m_hasGuards08) {
        SetRates(boss, g_risanRates[sub_140816010()].m_rates00);
        boss->m_flagWord2fc &= ~kCastBossStrong;
        count = sub_140816010();
    }
    if (m_strength20 != count) {
        boss->vf39(0);
    }
    m_strength20 = count;
    if (IsChanged2fc(boss, kCastBossStrong, 1)) {
        Battle::MobVfxA00* aura = mob->GetAura();
        if (aura != nullptr) {
            mob->GetFlags58() |= 0x20000000;
            aura->Func102810();
        }
    }
    if (IsChanged2fc(boss, kCastBossStrong, 0)) {
        Battle::MobVfxA00* aura = mob->GetAura();
        if (aura != nullptr) {
            aura->Hide();
            mob->GetFlags58() &= ~0x20000000;
            aura->Func102950();
        }
    }
}

void StyleRisanBattle::PlayHoleEffect(Group* group, int kind, int effect) {
    if (group == nullptr) {
        return;
    }
    RisanMapObjects* objects = g_1415827e8;
    if (objects == nullptr) {
        return;
    }
    MapObject* hole = FindHole(group->m_index08);
    if (hole == nullptr) {
        return;
    }
    if (group->m_effect34 >= 0) {
        StopHoleEffectInline(group);
    }
    Eva::EmVector position = hole->m_matrix.Row(3);
    group->m_effect34 = objects->PlayEffect(kind, effect, &position, nullptr, hole);
}

void StyleRisanBattle::StopHoleEffect(Group* group) { StopHoleEffectInline(group); }

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
