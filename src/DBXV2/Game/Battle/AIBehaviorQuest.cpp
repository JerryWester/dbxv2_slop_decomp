#include "Game/Battle/AIBehaviorQuest.h"

#include <math.h>
#include <string.h>
#include <string>
#include <vector>

#include "Game/Battle/BattleAI.h"
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Common/FrameTiming.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

namespace XG {
namespace Game {
namespace Battle {

extern Core::MainSystem* g_1415681c0;

// The character of a quest: only the slots that this unit calls.
class AiQuestCast {
public:
#define XG_AI_CAST_SLOT(n) virtual void vf##n() = 0;
#define XG_AI_CAST_SLOTS(t)                                                                       \
    XG_AI_CAST_SLOT(t##0) XG_AI_CAST_SLOT(t##1) XG_AI_CAST_SLOT(t##2) XG_AI_CAST_SLOT(t##3)       \
    XG_AI_CAST_SLOT(t##4) XG_AI_CAST_SLOT(t##5) XG_AI_CAST_SLOT(t##6) XG_AI_CAST_SLOT(t##7)       \
    XG_AI_CAST_SLOT(t##8) XG_AI_CAST_SLOT(t##9)
    XG_AI_CAST_SLOTS(0)
    XG_AI_CAST_SLOT(10) XG_AI_CAST_SLOT(11) XG_AI_CAST_SLOT(12) XG_AI_CAST_SLOT(13)
    virtual void vf14(int stage) = 0;
    virtual void vf15(int stage, int target, int arg3, int arg4) = 0;
    XG_AI_CAST_SLOT(16) XG_AI_CAST_SLOT(17) XG_AI_CAST_SLOT(18) XG_AI_CAST_SLOT(19)
    XG_AI_CAST_SLOTS(2) XG_AI_CAST_SLOTS(3) XG_AI_CAST_SLOTS(4) XG_AI_CAST_SLOTS(5) XG_AI_CAST_SLOTS(6)
    XG_AI_CAST_SLOTS(7)
    XG_AI_CAST_SLOT(80) XG_AI_CAST_SLOT(81) XG_AI_CAST_SLOT(82) XG_AI_CAST_SLOT(83) XG_AI_CAST_SLOT(84)
    virtual int GetIndex() = 0;  // [85] GUESS: of the fighter
    XG_AI_CAST_SLOT(86)
    virtual int GetStage() = 0;  // [87] GUESS
#undef XG_AI_CAST_SLOTS
#undef XG_AI_CAST_SLOT

    int GetTarget() const { return m_target360; }

    unsigned char m_unk008[0x2f4];
    unsigned int m_flags2fc;  // 0x800000 while the fighter changes the stage
    unsigned char m_unk300[0x60];
    int m_target360;  // of the gate to come out of
};

// A thing that a quest puts on the stage.
struct AiQuestObject {
    int GetState();                      // 0x14021c260, a shared body
    const Eva::EmVector* GetPosition();  // 0x1403d0e40, a shared body
};
struct AiQuestObjects {
    AiQuestObject* sub_1408015c0(int index);  // not reviewed

    void* m_unk00;
    std::vector<AiQuestObject*> m_objects08;
};

// Lets a fighter talk.
struct AiQuestTalk {
    void sub_1407bac00(Mob* speaker, int talk, int arg3, int arg4, int arg5);  // not reviewed
};
struct AiQuestTalkOwner {
    AiQuestTalk* Get();  // 0x140022660, a shared body
};

// The quest system: only what this unit uses.
struct AiQuestSystem {
    void CountGate(int index) { ++m_gateCounts3ec[index]; }

    unsigned char m_unk000[0x3ec];
    int m_gateCounts3ec[14];  // by fighter
    unsigned char m_unk424[0x4e4];
    void* m_unk908;
    unsigned char m_unk910[0x8];
    AiQuestObjects* m_objects918;
    unsigned char m_unk920[0x20];
    AiQuestTalkOwner* m_talk940;
};
extern AiQuestSystem* g_1415681b8;

// The gates of the stages, battle system +0x6f38.
struct AiGate {
    const char* m_name00;
    int m_target08;
};
struct AiGates {
    AiGate* Find(int stage, int target);              // 0x14014af70
    AiGate* FindByName(int stage, const char* name);  // 0x14014afc0
};

// The path finder of the AI.
struct AiMovePath {
    // The next point on the way to `goal`.
    Eva::EmVector sub_14007b5c0(const Eva::EmVector& goal, float arg2, float arg3, int arg4);

    unsigned char m_unk00[0x10];
    int m_failed10;
    int m_unk14;
};

// How far a fighter stays from the one that it follows.
struct AiFollowRanges {
    float m_unk00;
    float m_near04;
    float m_far08;
    float m_dash0c;
};

const AiFollowRanges* sub_140085f90(BattleAIMemory& memory);
AiQuestCast* sub_140086440(int eventId);
int sub_140086570(int eventId);  // GUESS: the stage of the fighter
int sub_140086720(int index, int other);
void sub_14006cd50(int arg1, int eventId);  // not reviewed

namespace {

inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}
inline bool IsEqual(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
inline float Length(const Eva::EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }
inline float LengthSquared(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline Eva::EmVector Flat(Eva::EmVector v) {
    Eva::EmVector r;
    r.x = v.x;
    r.y = 0.0f;
    r.z = v.z;
    r.w = 0.0f;
    return r;
}

// A row of the matrix, scaled. The copy of the row keeps the order of the sums in Turn.
inline Eva::EmVector Scale(const Eva::EmVector& row, float scale) {
    Eva::EmVector r = row;
    r.v = _mm_mul_ps(r.v, _mm_set1_ps(scale));
    return r;
}
inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}
inline Eva::EmVector Turn(Eva::EmVector v, const Eva::EmMatrix& m) {
    return Add(Add(Scale(m.Row(0), v.x), Scale(m.Row(1), v.y)), Scale(m.Row(2), v.z));
}

inline int GetStage(const Core::MainSystem* system) { return system->m_stage6f20; }
inline MapWorld* GetFirstMap() {
    if (static_cast<int>(g_141587a58.size()) <= 0) return nullptr;
    return g_141587a58[0];
}
inline AiGates& GetGates(Core::MainSystem* system) {
    return *reinterpret_cast<AiGates*>(reinterpret_cast<unsigned char*>(system) + 0x6f38);
}

}  // namespace

AIBehaviorQuest::AIBehaviorQuest()
    : m_step08(0), m_ally0c(0), m_heightTime10(0.0f), m_goal20(Eva::EmMathConst::vZero), m_object30(nullptr) {}

// Leaves the battle, in the great battle mode with an action of its own.
inline int AIBehaviorQuest::Leave(BattleAIMemory& memory) {
    switch (m_step08) {
        case 0:
            if (g_1415681c0->IsGbbMode()) {
                if (!MobStateUtil::IsIdle(memory.m_owner) || memory.m_owner == nullptr) return 1;
                memory.m_owner->ChangeState(0x42);
                memory.FinishOrder();
            }
            ++m_step08;
            return 1;
        case 1:
            if (!Func867C0(memory.m_owner)) return 1;
            if (memory.m_owner != nullptr) sub_14006cd50(memory.m_arg_int0, memory.m_owner->GetEventId());
            memory.Func7CB50(1);
            return 0;
    }
    return 0;
}

int AIBehaviorQuest::Update(Fix16 seconds, BattleAIMemory& memory) {
    if (memory.m_owner == nullptr) return 0;
    switch (memory.m_order) {
        case ORDER_PERFORM:
            return Perform(memory);
        case ORDER_FOLLOW:
            return Follow(seconds, memory);
        case ORDER_GO_TO_GATE:
            return GoToGate(memory);
        case ORDER_ENTER_GATE:
            return EnterGate(memory);
        case ORDER_LEAVE_GATE:
            return LeaveGate(memory);
        case ORDER_FETCH:
            return Fetch(seconds, memory);
        case ORDER_LEAVE:
            return Leave(memory);
    }
    return 0;
}

inline AiMovePath* AIBehaviorQuest::GetPath(Mob* mob) {
    BattleAI* ai = reinterpret_cast<BattleAI*>(mob->GetStatusHook());
    return ai != nullptr ? reinterpret_cast<AiMovePath*>(ai->m_obj2b0) : nullptr;
}

// All callers here pass no target; retail still compares it with the fighter.
inline void AIBehaviorQuest::Aim(MobTarget& aim, Mob* mob, Mob* target) {
    if (target != nullptr) {
        aim.m_target_mode164 = 0;
        aim.m_value170 = 1;
        aim.m_value174 = 1;
    } else {
        aim.m_target_mode164 = -1;
    }
    aim.m_target050 = target;
    if (target == mob) {
        aim.m_part058 = -1;
        aim.m_value170 = 0;
        return;
    }
    aim.m_part058 = 0;
}

// Goes into the gate that it stands at. Those who aim at it stop that.
int AIBehaviorQuest::EnterGate(BattleAIMemory& memory) {
    if (memory.m_gated8 == nullptr) return 0;
    Core::MainSystem* system = g_1415681c0;
    switch (m_step08) {
        case 0:
            Aim(memory.m_owner->m_sub1fd0, memory.m_owner, nullptr);
            for (int i = 0; i < 14; ++i) {
                Mob* mob = system->GetMob(i);
                if (mob == nullptr) continue;
                Mob* aimed = mob->GetAimed();
                if (aimed != nullptr && aimed->m_index44 == memory.m_owner->m_index44) Aim(mob->m_sub1fd0, mob, nullptr);
            }
            ++m_step08;
            break;
        case 1: {
            AiQuestCast* cast = sub_140086440(memory.m_owner->GetEventId());
            if (cast == nullptr) break;
            const int index = memory.m_owner->m_index44;
            if (memory.m_owner->m_sub11d0.m_bacId0b8 != 0xd5) memory.m_owner->PlayAction(0xd5);
            if (!memory.m_owner->Action().IsCurrentAnimFinished()) break;
            AiGate* gate = GetGates(system).FindByName(cast->GetStage(), memory.m_gated8->m_name.c_str());
            if (gate != nullptr && cast->GetIndex() == index && cast->GetStage() == GetStage(system)) {
                cast->vf15(cast->GetStage(), gate->m_target08, 1, 0);
            }
            g_1415681b8->CountGate(index);
            return 0;
        }
    }
    return 1;
}

// Comes out of the gate on the other stage.
int AIBehaviorQuest::LeaveGate(BattleAIMemory& memory) {
    if (memory.m_owner->GetCommand() == nullptr) return 0;
    Core::MainSystem* system = g_1415681c0;
    switch (m_step08) {
        case 0: {
            AiQuestCast* cast = sub_140086440(memory.m_owner->GetEventId());
            if (cast == nullptr) return 0;
            AiGate* gate = GetGates(system).Find(cast->GetStage(), cast->GetTarget());
            if (gate == nullptr) {
                cast->m_flags2fc &= ~0x800000;
                return 0;
            }
            MapWorld* map = GetFirstMap();
            if (map != nullptr) {
                for (int i = 0; i < static_cast<int>(map->m_objects.size()); ++i) {
                    MapObject* object = map->GetObject(i);
                    if (object != nullptr && strcmp(object->m_name.c_str(), gate->m_name00) == 0) {
                        memory.m_gated8 = object;
                        break;
                    }
                }
            }
            if (memory.m_gated8 == nullptr) {
                cast->m_flags2fc &= ~0x800000;
                return 0;
            }
            if (map != nullptr) {
                Eva::EmVector position;
                Eva::EmVector way;
                BattleUtil::GetStagePoint(gate->m_name00, map, &position, &way);
                memory.m_owner->SetPos(&position, 0);
                float pitch = 0.0f;
                BattleUtil::DirToAngles(&way, nullptr, &pitch, nullptr);
                memory.m_owner->SetDir(&way, 1);
                memory.m_owner->SetPitch(-pitch, 0);
                memory.m_owner->m_flags54 |= 0x8000000;
                memory.m_owner->m_flags74 |= 0x800;
            }
            ++m_step08;
            break;
        }
        case 1:
            m_step08 = 2;
            break;
        case 2: {
            AiQuestCast* cast = sub_140086440(memory.m_owner->GetEventId());
            if (cast == nullptr) return 0;
            MobSub11D0& action = memory.m_owner->m_sub11d0;
            if (action.m_bacId0b8 == 0xd6 && reinterpret_cast<MobAction&>(action).IsCurrentAnimFinished()) {
                cast->m_flags2fc &= ~0x800000;
                return 0;
            }
            if (memory.m_owner->m_sub11d0.m_bacId0b8 != 0xd6) {
                memory.m_owner->ChangeState(0x3b);
                memory.m_owner->PlayAction(0xd6);
                memory.m_owner->SetAirborne();
                cast->vf21();
                cast->vf14(cast->GetStage());
            } else if (memory.m_owner->vf65()) {
                memory.m_owner->vf64(0);
            }
            break;
        }
    }
    return 1;
}

// Stays close to the nearest ally, and goes after it to another stage.
int AIBehaviorQuest::Follow(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) return 0;
    if (memory.m_owner->GetAimed() != nullptr) return 0;
    if (memory.Func7CF40()) return 0;
    Core::MainSystem* system = g_1415681c0;
    switch (m_step08) {
        case 0: {
            const int self = memory.m_owner->m_index44;
            float nearest = 9999.0f;
            for (int i = 0; i < 14; ++i) {
                if (!sub_140086720(self, i) || !system->sub_140156480(self, i)) continue;
                Mob* mob = system->GetMob(i);
                switch (mob->GetControlKind()) {
                    case 1:
                    case 3:
                        continue;
                }
                if (mob->vf65()) continue;
                const float distance = Length(Subtract(mob->m_pos1a70, memory.m_owner->m_pos1a70));
                if (nearest > distance) {
                    nearest = distance;
                    m_ally0c = mob->m_index44;
                    ++m_step08;
                }
            }
            break;
        }
        case 1: {
            const AiFollowRanges* ranges = sub_140085f90(memory);
            Mob* ally = system->GetMob(m_ally0c);
            if (ally == nullptr || ally->vf62()) return 0;
            if (ally->GetQuestCastValue() != memory.m_owner->GetQuestCastValue()) {
                memory.m_order = ORDER_FOLLOW;
                memory.m_gated8 = nullptr;
                memory.m_arg_int0 = ally->GetQuestCastValue();
                return GoToGate(memory);
            }
            Eva::EmVector goal = ally->GetCenterPos();
            if (AiMovePath* path = GetPath(memory.m_owner)) {
                goal = path->sub_14007b5c0(goal, 1.0f, 1.0f, 1);
                if (path->m_failed10) {
                    path->m_failed10 = 0;
                    path->m_unk14 = 0;
                }
            }
            const float height = goal.y - memory.m_owner->GetCenterPos().y;
            unsigned int buttons;
            if (height > 1.0f) {
                buttons = 0x800000;
            } else if (height < -1.0f) {
                buttons = 0x200000;
            } else {
                buttons = 0;
            }
            if (buttons != 0) {
                m_heightTime10 += seconds.ToFloat();
                if (m_heightTime10 > 60.0f) {
                    m_heightTime10 = 60.0f;
                } else {
                    buttons = 0;
                }
            } else {
                m_heightTime10 = 0.0f;
            }
            const Eva::EmVector way = Subtract(Flat(memory.m_owner->GetPos1a70()), Flat(ally->GetPos1a70()));
            command->vf40(0.0f, 0.0f);
            command->vf38(buttons);
            if (sqrtf(way.x * way.x + way.y * way.y + way.z * way.z) > ranges->m_far08 + 3.0f) ++m_step08;
            break;
        }
        case 2: {
            const AiFollowRanges* ranges = sub_140085f90(memory);
            Mob* ally = system->GetMob(m_ally0c);
            if (ally == nullptr || ally->vf62()) return 0;
            if (ally->GetQuestCastValue() != memory.m_owner->GetQuestCastValue()) {
                memory.m_order = ORDER_FOLLOW;
                memory.m_gated8 = nullptr;
                memory.m_arg_int0 = ally->GetQuestCastValue();
                return GoToGate(memory);
            }
            Eva::EmVector goal = ally->GetCenterPos();
            if (AiMovePath* path = GetPath(memory.m_owner)) {
                goal = path->sub_14007b5c0(goal, 1.0f, 1.0f, 1);
                if (path->m_failed10) {
                    path->m_failed10 = 0;
                    path->m_unk14 = 0;
                }
            }
            const float distance = Length(Subtract(Flat(memory.m_owner->GetPos1a70()), Flat(ally->GetPos1a70())));
            command->vf40(0.0f, 0.0f);
            const float height = goal.y - memory.m_owner->GetCenterPos().y;
            unsigned int buttons;
            if (height > 1.0f) {
                buttons = 0x800000;
            } else if (height < -1.0f) {
                buttons = 0x200000;
            } else {
                buttons = 0;
            }
            if (buttons != 0) {
                m_heightTime10 += seconds.ToFloat();
                if (m_heightTime10 > 60.0f) {
                    m_heightTime10 = 60.0f;
                } else {
                    buttons = 0;
                }
            } else {
                m_heightTime10 = 0.0f;
            }
            if (distance <= ranges->m_near04) {
                command->vf38(buttons);
                m_step08 = 1;
                return 1;
            }
            const Eva::EmVector way = Subtract(goal, memory.m_owner->m_pos1a70);
            command->vf40(way.x, way.z);
            if (distance > ranges->m_dash0c) buttons |= 0x20;
            command->vf38(buttons);
            break;
        }
    }
    return 1;
}

// Plays the actions 0x552 to 0x554; the second one lasts until the argument of
// the order is 1.
int AIBehaviorQuest::Perform(BattleAIMemory& memory) {
    switch (m_step08) {
        case 0: {
            Mob* owner = memory.m_owner;
            Eva::EmVector way = Subtract(Eva::EmMathConst::vW, owner->m_pos1a70);
            if (owner->GetAimed() != nullptr) way = Subtract(memory.m_position70, owner->m_pos1a70);
            owner->SetDir(&way, 0);
            memory.m_owner->PlayAction(0x552);
            ++m_step08;
            return 1;
        }
        case 1:
            if (memory.m_owner->Action().IsCurrentAnimFinished()) {
                memory.m_owner->PlayAction(0x553);
                ++m_step08;
            }
            return 1;
        case 2:
            if (MobStateUtil::IsDamageState(memory.m_owner->m_sub11d0.m_state3f0)) {
                memory.Func7D730(2, 1);
                return 0;
            }
            if (memory.m_owner->m_flags54 & 0x30) {
                Mob* owner = memory.m_owner;
                Eva::EmVector way = Subtract(Eva::EmMathConst::vW, owner->m_pos1a70);
                if (owner->GetAimed() != nullptr) way = Subtract(memory.m_position70, owner->m_pos1a70);
                owner->SetDir(&way, 0);
            }
            if (memory.m_arg_int0 == 1) ++m_step08;
            return 1;
        case 3:
            memory.m_owner->PlayAction(0x554);
            ++m_step08;
            return 1;
        case 4:
            if (!memory.m_owner->Action().IsCurrentAnimFinished()) return 1;
            break;
    }
    return 0;
}

// Goes to the nearest thing of the quest and presses the button there; gives
// up when the time is over, and does not choose that thing again.
int AIBehaviorQuest::Fetch(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) return 0;
    if (MobStateUtil::IsDamageState(memory.m_owner->m_sub11d0.m_state3f0)) {
        memory.m_queue1d8.m_stopped30 = 1;
        memory.m_queue1d8.m_time28 = 0.0f;
        return 0;
    }
    memory.m_queue1d8.m_time28 += Common::GetFrameDelta();
    if (memory.m_queue1d8.m_time28 > 20.0f) {
        memory.m_queue1d8.m_stopped30 = 1;
        memory.m_queue1d8.m_time28 = 0.0f;
        if (m_object30 != nullptr) memory.m_queue1d8.m_object20 = m_object30;
        return 0;
    }
    switch (m_step08) {
        case 0: {
            int found = 0;
            AiQuestObjects* objects = g_1415681b8->m_objects918;
            if (objects == nullptr) return 0;
            for (int i = 0; i < static_cast<int>(objects->m_objects08.size()); ++i) {
                AiQuestObject* object = objects->sub_1408015c0(i);
                if (object == nullptr || object->GetState() != 0) continue;
                if (memory.m_queue1d8.m_object20 != nullptr && object == memory.m_queue1d8.m_object20) continue;
                const Eva::EmVector* position = object->GetPosition();
                const Mob* owner = memory.m_owner;
                const float distance = Length(Subtract(*position, owner->GetPos1a70()));
                const float nearest = Length(Subtract(m_goal20, owner->GetPos1a70()));
                if (distance < nearest || IsEqual(m_goal20, Eva::EmMathConst::vZero)) {
                    m_goal20 = *object->GetPosition();
                    found = 1;
                    m_object30 = object;
                }
            }
            if (!found) return 0;
            ++m_step08;
            break;
        }
        case 1: {
            if (AiMovePath* path = GetPath(memory.m_owner)) {
                m_goal20 = path->sub_14007b5c0(m_goal20, 1.0f, 1.0f, 1);
                if (path->m_failed10) ++m_step08;
            }
            const Eva::EmVector way = Subtract(m_goal20, memory.m_owner->m_pos1a70);
            command->vf40(way.x, way.z);
            const float height = m_goal20.y - memory.m_owner->GetPos1a70().y;
            command->vf38(height > 1.0f ? 0x800000 : height < -1.0f ? 0x200000 : 0);
            if (Length(Subtract(m_goal20, memory.m_owner->m_pos1a70)) < 1.5f) ++m_step08;
            break;
        }
        case 2:
            if (m_object30 != nullptr) {
                ++memory.m_queue1d8.m_count2c;
                memory.m_queue1d8.m_time28 = 0.0f;
                command->vf38(4);
            }
            ++m_step08;
            break;
        default:
            return 0;
    }
    return 1;
}

// Goes to the gate that leads to the stage of the order, turns to it and goes in.
int AIBehaviorQuest::GoToGate(BattleAIMemory& memory) {
    Mob* owner = memory.m_owner;
    Command* command = owner->GetCommand();
    if (command == nullptr) return 0;
    AiQuestSystem* quest = g_1415681b8;
    switch (m_step08) {
        case 0:
            memory.m_gated8 = nullptr;
            if (quest->m_talk940 != nullptr && quest->m_talk940->Get() != nullptr) {
                quest->m_talk940->Get()->sub_1407bac00(owner, 3, 1, -1, 0);
            }
            ++m_step08;
            break;
        case 1: {
            if (memory.m_gated8 != nullptr) break;
            if (quest->m_unk908 == nullptr) return 0;
            const int stage = sub_140086570(owner->GetEventId());
            std::string name;
            if (g_1415681c0 != nullptr) {
                AiGate* gate = GetGates(g_1415681c0).Find(stage, memory.m_arg_int0);
                if (gate != nullptr) name = gate->m_name00;
            }
            if (name.empty()) return 0;
            MapWorld* map = GetFirstMap();
            if (map != nullptr) {
                for (int i = 0; i < static_cast<int>(map->m_objects.size()); ++i) {
                    MapObject* object = map->GetObject(i);
                    if (object != nullptr && strcmp(object->m_name.c_str(), name.c_str()) == 0) {
                        memory.m_gated8 = object;
                        ++m_step08;
                        break;
                    }
                }
            }
            break;
        }
        case 2: {
            if (memory.m_gated8 == nullptr) return 0;
            Eva::EmVector goal = memory.m_gated8->m_matrix.Row(3);
            if (AiMovePath* path = GetPath(owner)) goal = path->sub_14007b5c0(goal, 1.0f, 1.0f, 1);
            const Eva::EmVector way = Subtract(goal, memory.m_owner->m_pos1a70);
            command->vf40(way.x, way.z);
            const float height = goal.y - memory.m_owner->GetPos1a70().y;
            command->vf38(height > 1.0f ? 0x800020 : height < -1.0f ? 0x200020 : 0x20);
            if (LengthSquared(Subtract(Flat(goal), Flat(memory.m_owner->GetPos1a70()))) < 9.0f) ++m_step08;
            break;
        }
        case 3: {
            const Eva::EmMatrix& gate = memory.m_gated8->m_matrix;
            const Eva::EmVector place = Add(gate.Row(3), Turn(Eva::EmVector(0.0f, 0.0f, 10.0f, 0.0f), gate));
            owner->SetPos(&place, 0);
            Eva::EmVector way = Turn(Eva::EmMathConst::vZ, memory.m_gated8->m_matrix);
            const float length = Length(way);
            if (length != 0.0f) way.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), _mm_load_ps(&way.x));
            const Eva::EmVector back(-way.x, -way.y, -way.z, -way.w);
            memory.m_owner->SetDir(&back, 1);
            memory.m_owner->ChangeState(1);
            ++m_step08;
            break;
        }
        case 4:
            m_step08 = 0;
            memory.m_order = ORDER_ENTER_GATE;
            // falls through
        default:
            return EnterGate(memory);
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
