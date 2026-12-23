#include "Game/Battle/AIBehaviorMove.h"

#include <math.h>
#include <string.h>

#include "Game/Battle/BattleAI.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Common/FrameTiming.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

namespace XG {
namespace Game {
namespace Battle {

// The battle system: only what this unit uses.
struct AiMoveSystem {
    unsigned char m_unk0000[0x3960];
    MapWorld* m_map3960;
};
extern AiMoveSystem* g_1415681c0;

// The global rates of the battle: only what this unit uses.
struct AiMoveRates {
    unsigned char m_unk00[0x98];
    float m_eyes98;
    float m_reach9c;
    unsigned int m_unka0;
    unsigned int m_percent0a4;  // how often the speed is 0
    unsigned int m_percent1a8;  // how often it is 1, else 2
};
struct AiMoveRatesOwner {
    const AiMoveRates* sub_1402f5220();
};
extern AiMoveRatesOwner* dat_141568320;

// The path finder of the AI.
struct AiMovePath {
    // The next point on the way to `goal`.
    Eva::EmVector sub_14007b5c0(const Eva::EmVector& goal, float arg2, float arg3, int arg4);

    unsigned char m_unk00[0x10];
    int m_failed10;
};

// An order that follows the one that ends.
struct BattleAIOrder {
    BattleAIOrder() : m_unk0c(-1.0f), m_unk10(-1.0f), m_unk14(0) {}

    int m_order;
    int m_unk04;
    int m_unk08;
    float m_unk0c;
    float m_unk10;
    int m_unk14;
    short m_unk18;
    short m_unk1a;
};

// The nearest hit of a ray in the physics world.
struct AiMoveHitBody {
    void Clear() {
        m_unk00 = 0xffffff;
        m_unk04 = 0xffff;
        m_unk08 = -1;
        m_layer0c = 0;
        m_unk10 = -1;
        m_unk18 = 0;
    }

    unsigned int m_unk00;
    unsigned short m_unk04;
    int m_unk08;
    int m_layer0c;
    int m_unk10;
    unsigned __int64 m_unk18;
};
struct AiMoveHit {
    void Clear() {
        m_position00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_unk68 = 0;
        m_query28.Clear();
        m_hit48.Clear();
    }

    Eva::EmVector m_position00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    AiMoveHitBody m_query28;
    AiMoveHitBody m_hit48;
    unsigned __int64 m_unk68;
};

int sub_1401441a0(const Eva::EmVector* from, Eva::EmVector* to, int layers);
int sub_1401441f0(const Eva::EmVector* from, const Eva::EmVector* to, int layers, int arg4, void* arg5, AiMoveHit* hit);
int sub_140278bd0(const Eva::EmVector* direction, const Eva::EmVector* reference);
int sub_1400867c0(Mob* mob);
float sub_14004deb0(Fix16 seconds);

namespace {

inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_sub_ps(a.v, b.v));
    return r;
}
inline float Length(const Eva::EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }
inline void Normalize(Eva::EmVector* v) {
    const float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
inline Eva::EmVector Scale(Eva::EmVector v, float scale) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(scale), _mm_load_ps(&v.x)));
    return r;
}
inline void NormalizeWay(Eva::EmVector* v) {
    const float length = Length(*v);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}
inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
inline float Abs(float value) {
    int bits = *reinterpret_cast<int*>(&value) & 0x7fffffff;
    return *reinterpret_cast<float*>(&bits);
}

inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}
// The states of a fighter in which it can start to dash (GUESS).
inline int CanDashFrom(int state) {
    return state == 1 || state == 2 || state == 3 || state == 8 || state == 11 || state == 12 || state == 13;
}

}  // namespace

inline Mob* AIBehaviorMove::GetTarget(Mob* mob) { return mob->m_sub1fd0.GetTarget(); }

inline int AIBehaviorMove::HasTarget(BattleAIMemory& memory) {
    Mob* mob = memory.m_owner;
    return static_cast<unsigned int>(mob->m_sub1fd0.m_target_mode164) <= 1 && mob->m_sub1fd0.m_target050 != nullptr;
}

inline int AIBehaviorMove::GetDashButton(int speed) {
    if (speed == 2) {
        if (m_dashed08) {
            m_dashed08 = 0;
            return 0;
        }
        m_dashed08 = 1;
        return 0x20;
    }
    return speed == 3 ? 0 : 0x20;
}

inline void AIBehaviorMove::NoteHeight(BattleAIMemory& memory) {
    m_heights20[m_index18] = Abs(m_height1c - memory.m_owner->m_pos1a70.y);
    ++m_index18;
    m_height1c = memory.m_owner->GetPos1a70().y;
    if (m_index18 >= HEIGHT_COUNT) {
        m_index18 = 0;
    }
}

AIBehaviorMove::AIBehaviorMove()
    : m_dashed08(0),
      m_reverse0c(0),
      m_step10(0),
      m_step14(0),
      m_index18(-1),
      m_height1c(0.0f),
      m_unk70(1),
      m_time74(Fix16::FromInt(0)),
      m_mutual78(0),
      m_frames7c(0),
      m_previous80(Eva::EmMathConst::vZero),
      m_position90(Eva::EmMathConst::vZero) {
    for (int i = 0; i < HEIGHT_COUNT; ++i) {
        m_heights20[i] = 0.0f;
    }
}

int AIBehaviorMove::GetId() const { return 5; }

void AIBehaviorMove::ChooseSide(BattleAIMemory& memory, int* reverse) {
    if (memory.m_time60.value != 0) {
        return;
    }
    *reverse = 0;
    if (memory.m_arg_int0 < 0) {
        memory.m_arg_int0 = memory.m_owner->m_rand090.GetInt() & 1;
    }
    if (memory.m_arg_int0 == 0) {
        *reverse = 1;
    }
    if (memory.m_arg_int0 == 3) {
        *reverse = 1;
    }
}

int AIBehaviorMove::IsInRange(int range, BattleAIMemory& memory, int other) {
    Mob* target;
    int current;
    if (!other) {
        target = GetTarget(memory.m_owner);
        current = memory.m_unk6c;
    } else {
        target = memory.m_target48;
        current = memory.m_range90;
    }
    if (memory.Func7CF40() || target != nullptr) {
        switch (range) {
            case 0:
                if (current == 0) return 1;
                break;
            case 1:
                if (current == 1) return 1;
                break;
            case 2:
                if (current == 2) return 1;
                break;
            case 3:
                if (current == 3) return 1;
                break;
            default:
                return 1;
        }
    }
    return 0;
}

// The same for the target of the fighter; the game expands it.
inline int AIBehaviorMove::IsTargetInRange(int range, BattleAIMemory& memory) {
    Mob* target = GetTarget(memory.m_owner);
    const int current = memory.m_unk6c;
    if (memory.Func7CF40() || target != nullptr) {
        switch (range) {
            case 0:
                if (current == 0) return 1;
                break;
            case 1:
                if (current == 1) return 1;
                break;
            case 2:
                if (current == 2) return 1;
                break;
            case 3:
                if (current == 3) return 1;
                break;
            default:
                return 1;
        }
    }
    return 0;
}

float AIBehaviorMove::Round(float value) {
    if (value >= 0.0f) {
        return static_cast<float>(static_cast<int>(value + 0.5f));
    }
    return static_cast<float>(static_cast<int>(value - 0.49999994f));
}

int AIBehaviorMove::ChooseSpeed(int speed, BattleAIMemory& memory) {
    if (speed != -1) {
        return speed;
    }
    const AiMoveRates* rates = dat_141568320->sub_1402f5220();
    const unsigned int percent = memory.m_owner->m_rand090.GetInt() % 100;
    if (percent < rates->m_percent0a4) {
        return 0;
    }
    if (percent < rates->m_percent0a4 + rates->m_percent1a8) {
        return 1;
    }
    return 2;
}

int AIBehaviorMove::DashAside(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    memory.m_time64 = Fix16::FromInt(static_cast<short>(memory.m_arg_int1));
    ChooseSide(memory, &m_reverse0c);
    Eva::EmVector way = memory.m_target_way;
    if (memory.m_arg_int0 < 2) {
        Normalize(&way);
        // To the side, on the ground.
        if (way.y < 0.99f && way.y > -0.99f) {
            way = Cross(way, Eva::EmMathConst::vUp);
            way.y = 0.0f;
        } else {
            way = Eva::EmMathConst::vX;
        }
        Normalize(&way);
    }
    if (m_reverse0c) {
        way = -way;
    }
    const AiMoveRates* rates = dat_141568320->sub_1402f5220();
    Eva::EmVector from = memory.m_owner->m_pos1a70;
    from.y += rates->m_eyes98;
    AiMoveHit hit;
    hit.Clear();
    Eva::EmVector to = Add(from, Scale(way, rates->m_reach9c));
    if (sub_1401441f0(&from, &to, 0xe, 0, nullptr, &hit) && hit.m_hit48.m_layer0c != 0xe) {
        return 0;
    }
    way.y = 0.0f;
    Normalize(&way);
    command->vf40(way.x, way.z);
    command->vf38(0x20);
    return 1;
}

int AIBehaviorMove::MoveToPoint(Fix16 seconds, BattleAIMemory& memory, int farthest, int blocked) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    if (!blocked) {
        for (int range = memory.m_arg_int1; range <= 3; ++range) {
            if (IsTargetInRange(range, memory)) {
                return 0;
            }
        }
    }
    if (!memory.m_has_point180) {
        memory.m_has_point180 = 1;
        AiMoveSystem* system = g_1415681c0;
        memory.m_point170 = Eva::EmMathConst::vW;
        if (MapWorld* map = system->m_map3960) {
            float best = 0.0f;
            if (!farthest) {
                best = 9999.0f;
            }
            for (int i = 0; i < static_cast<int>(map->m_objects.size()); ++i) {
                MapObject* object = map->GetObject(i);
                if (object != nullptr && strncmp(object->m_name.c_str(), "AI_MOVE_", 8) == 0) {
                    const Eva::EmVector& position = object->m_matrix.Row(3);
                    const float distance = Length(Subtract(memory.m_owner->m_pos1a70, position));
                    if (farthest) {
                        if (best >= distance) continue;
                    } else if (best <= distance) {
                        continue;
                    }
                    best = distance;
                    memory.m_point170 = position;
                }
            }
        }
    }
    Eva::EmVector goal = memory.m_point170;
    if (BattleAI* ai = reinterpret_cast<BattleAI*>(memory.m_owner->GetStatusHook())) {
        if (AiMovePath* path = reinterpret_cast<AiMovePath*>(ai->m_obj2b0)) {
            goal = path->sub_14007b5c0(goal, 1.0f, 1.0f, m_unk70);
            if (path->m_failed10) {
                return 0;
            }
        }
    }
    m_time74 += seconds;
    if (m_time74.ToFloat() / Common::GetNominalFrameRate() * 0.5f >= 12.0f) {
        m_time74 = Fix16::FromInt(0);
        m_unk70 = m_unk70 == 0;
    }
    Eva::EmVector way = Subtract(goal, memory.m_owner->m_pos1a70);
    command->vf40(way.x, way.z);
    unsigned int buttons = memory.m_point170.y - m_position90.y > 0.0f ? 0x800000 : 0x200000;
    if (!blocked) {
        const AiMoveRates* rates = dat_141568320->sub_1402f5220();
        Eva::EmVector from = memory.m_owner->m_pos1a70;
        from.y += rates->m_eyes98;
        NormalizeWay(&way);
        Eva::EmVector to = Add(from, Scale(way, rates->m_reach9c));
        if (sub_1401441a0(&from, &to, 0xe)) {
            return 0;
        }
    } else if (Length(Subtract(m_position90, m_previous80)) < 0.5f) {
        memory.m_elapsed += seconds;
        if (memory.m_elapsed.ToFloat() >= 180.0f) {
            return 0;
        }
    } else {
        memory.m_elapsed = Fix16::FromInt(0);
    }
    buttons |= GetDashButton(ChooseSpeed(memory.m_arg_int0, memory));
    command->vf38(buttons);
    return 1;
}

int AIBehaviorMove::Approach(Fix16 seconds, BattleAIMemory& memory, int other) {
    Mob* target = memory.m_owner;
    Command* command = target->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    if (!other) {
        target = GetTarget(target);
    } else {
        target = memory.m_target48;
    }
    if (memory.Func7CF80()) {
        return 0;
    }
    int near = target == nullptr;
    int range = memory.m_arg_int1;
    if (range >= 5) {
        memory.m_arg_int1 = 2;
    } else if (range < 0) {
        if (IsInRange(0, memory, other)) {
            near = 1;
        }
    } else {
        for (; range >= 0; --range) {
            if (IsInRange(range, memory, other)) {
                near = 1;
            }
        }
    }
    switch (m_step14) {
        case 0: {
            if (CanDashFrom(memory.m_owner->m_sub11d0.m_state3f0) && near) {
                Command* pad = memory.m_owner->GetCommand();
                if (pad != nullptr && pad->vf37(0x100, 0) && memory.m_arg_float0 >= 0.0f) {
                    const int kind = static_cast<int>(Round(memory.m_arg_float0));
                    unsigned int buttons = 0;
                    if (kind == 0) {
                        m_step14 += 2;
                        buttons = 1;
                    } else if (kind == 1) {
                        ++m_step14;
                        buttons = 2;
                        memory.m_elapsed = Fix16::FromInt(0);
                    }
                    pad->vf38(buttons | 0x20);
                }
                if (memory.m_arg_float0 < 0.0f) {
                    m_step14 += 2;
                }
            }
            Eva::EmVector goal = memory.m_position70;
            if (other && target != nullptr) {
                goal = target->m_pos1a70;
            }
            if (BattleAI* ai = reinterpret_cast<BattleAI*>(memory.m_owner->GetStatusHook())) {
                if (AiMovePath* path = reinterpret_cast<AiMovePath*>(ai->m_obj2b0)) {
                    goal = path->sub_14007b5c0(goal, 1.0f, 1.0f, m_unk70);
                    if (path->m_failed10) {
                        return 0;
                    }
                }
            }
            memory.m_elapsed += seconds;
            if (memory.m_elapsed.value > (2000 << 16)) {
                return 0;
            }
            m_time74 += seconds;
            if (sub_14004deb0(m_time74) * 0.5f >= 12.0f) {
                if (m_unk70) {
                    m_unk70 = 0;
                }
                m_time74 = Fix16::FromInt(0);
            }
            Mob* owner = memory.m_owner;
            unsigned int buttons = 0;
            Eva::EmVector way = Subtract(goal, owner->m_pos1a70);
            if (owner->m_mode40 != 1 && owner->m_mode40 != 2) {
                if (way.y > 1.0f) {
                    if (owner->GetPos1a70().y == m_height1c) {
                        m_index18 = m_index18 + 1;
                        if (m_index18 > 30) {
                            command->vf38(0);
                            m_index18 = 0;
                        }
                    } else {
                        m_index18 = 0;
                    }
                    buttons = 0x800000;
                    m_height1c = memory.m_owner->GetPos1a70().y;
                } else if (way.y < -1.0f) {
                    if (owner->GetPos1a70().y == m_height1c) {
                        m_index18 = m_index18 + 1;
                        if (m_index18 > 30) {
                            command->vf38(0);
                            m_index18 = 0;
                        }
                    } else {
                        m_index18 = 0;
                    }
                    buttons = 0x200000;
                    m_height1c = memory.m_owner->GetPos1a70().y;
                }
                Eva::EmVector direction = way;
                NormalizeWay(&direction);
                if (direction.y * direction.y > 0.5625f) {
                    command->vf38(buttons);
                    return 1;
                }
                memory.m_arg_int0 = ChooseSpeed(memory.m_arg_int0, memory);
                unsigned int dash;
                if (memory.m_arg_int0 == 2) {
                    if (m_dashed08) {
                        m_dashed08 = 0;
                        dash = 0;
                    } else {
                        m_dashed08 = 1;
                        dash = 0x20;
                    }
                } else {
                    dash = memory.m_arg_int0 == 3 ? 0 : 0x20;
                }
                buttons += dash;
            }
            command->vf40(way.x, way.z);
            command->vf38(buttons);
            const AiMoveRates* rates = dat_141568320->sub_1402f5220();
            Eva::EmVector from = memory.m_owner->m_pos1a70;
            from.y += rates->m_eyes98;
            Eva::EmVector to = Add(from, Scale(memory.m_target_way, rates->m_reach9c));
            if (sub_1401441a0(&from, &to, 0xe)) {
                if (++m_step10 >= 30) {
                    m_step14 = 3;
                    memory.m_elapsed = Fix16::FromInt(0);
                    memory.m_arg_int0 = 3;
                    return 1;
                }
            } else {
                m_step10 = 0;
            }
            break;
        }
        case 1: {
            if (memory.m_arg_float1 > 0.9f) {
                if (!memory.Func7CF40() && HasTarget(memory)) {
                    Mob* owner = memory.m_owner;
                    Mob* watched = owner->m_sub1fd0.m_target050->m_link1e20[2];
                    if (watched != nullptr && watched->m_index44 == owner->m_index44) {
                        m_mutual78 = 1;
                    }
                }
                ++m_frames7c;
                if (m_mutual78 && !(m_frames7c & 1)) {
                    command->vf38(0x800000);
                }
                memory.m_elapsed += seconds;
                if (memory.m_elapsed.ToFloat() >= 30.0f) {
                    ++m_step14;
                }
            } else {
                m_step14 = 2;
            }
            break;
        }
        case 2:
            return 0;
        case 3:
            m_step14 = 4;
            if (near) {
                return 0;
            }
            break;
        case 4:
            if (near) {
                return 0;
            }
            return MoveToPoint(seconds, memory, 0, 1);
    }
    return 1;
}

int AIBehaviorMove::ChangeHeight(Fix16 seconds, BattleAIMemory& memory, int down) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    switch (m_step10) {
        case 0:
            for (int i = 0; i < HEIGHT_COUNT; ++i) {
                m_heights20[i] = static_cast<float>(i);
            }
            m_index18 = 0;
            NoteHeight(memory);
            memory.m_elapsed = Fix16::FromInt(0);
            if (memory.m_arg_float0 < 0.0f) {
                memory.m_arg_float0 = 30.0f;
            }
            ++m_step10;
            // fall through
        case 1: {
            command->vf38(down == 0 ? 0x200000 : 0x800000);
            float sum = 0.0f;
            for (int i = 0; i < HEIGHT_COUNT; ++i) {
                sum += m_heights20[i];
            }
            if (sum / HEIGHT_COUNT < 0.02f) {
                return 0;
            }
            NoteHeight(memory);
            memory.m_elapsed += seconds;
            if (memory.m_elapsed.ToFloat() > memory.m_arg_float0) {
                memory.m_elapsed = Fix16::FromInt(0);
                ++m_step10;
            }
            return 1;
        }
    }
    return 0;
}

int AIBehaviorMove::DashAndOrder(Fix16 seconds, BattleAIMemory& memory) {
    static const int kOrders[10] = {104, 65, 66, 67, 68, 69, 70, 71, 72, 73};
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    switch (m_step10) {
        case 0:
            ChooseSide(memory, &m_reverse0c);
            if (!sub_1400867c0(memory.m_owner) && !memory.m_queue1d8.m_unk1c) {
                break;
            }
            ++m_step10;
            // fall through
        case 1: {
            const AiMoveRates* rates = dat_141568320->sub_1402f5220();
            Eva::EmVector from = memory.m_owner->m_pos1a70;
            from.y += rates->m_eyes98;
            Eva::EmVector way = memory.m_target_way;
            if (memory.m_arg_int0 < 2) {
                Normalize(&way);
                // To the side, on the ground.
                if (way.y < 0.99f && way.y > -0.99f) {
                    way = Cross(way, Eva::EmMathConst::vUp);
                    way.y = 0.0f;
                } else {
                    way = Eva::EmMathConst::vX;
                }
                Normalize(&way);
            }
            if (m_reverse0c) {
                way = -way;
            }
            Eva::EmVector to = Add(from, Scale(way, rates->m_reach9c));
            if (sub_1401441a0(&from, &to, 0xe)) {
                to = from - Scale(way, rates->m_reach9c);
                if (sub_1401441a0(&from, &to, 0xe)) {
                    return 0;
                }
                m_reverse0c = m_reverse0c == 0;
            }
            DashAside(seconds, memory);
            ++m_step10;
            break;
        }
        case 2:
            command->vf38(0x20);
            ++m_step10;
            break;
        case 3: {
            memory.m_elapsed += seconds;
            if (!(memory.m_elapsed.ToFloat() > memory.m_arg_float1)) {
                break;
            }
            if (memory.m_arg_float0 == -1.0f) {
                ++m_step10;
                return 2;
            }
            BattleAIOrder order;
            if (static_cast<unsigned int>(memory.m_arg_int1) > 9) {
                ++m_step10;
                return 2;
            }
            order.m_order = kOrders[memory.m_arg_int1];
            if (memory.m_arg_float0 == -2.0f) {
                order.m_unk04 = -1;
            } else if (memory.m_arg_float0 == 0.0f) {
                order.m_unk04 = 1;
                order.m_unk14 = 1;
            } else {
                order.m_unk04 = static_cast<int>(memory.m_arg_float0);
            }
            order.m_unk08 = 0;
            order.m_unk18 = memory.m_unk1d0;
            order.m_unk1a = memory.m_unk1d2;
            memory.Func7D6F0(&order);
            return 7;
        }
        default:
            memory.m_queue1d8.m_unk18 = 1;
            return 2;
    }
    return 1;
}

int AIBehaviorMove::DashAndAttack(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    ChooseSide(memory, &m_reverse0c);
    Eva::EmVector way = memory.m_target_way;
    if (memory.m_arg_int0 < 2) {
        Normalize(&way);
        // To the side, on the ground.
        if (way.y < 0.99f && way.y > -0.99f) {
            way = Cross(way, Eva::EmMathConst::vUp);
            way.y = 0.0f;
        } else {
            way = Eva::EmMathConst::vX;
        }
        Normalize(&way);
    }
    if (m_reverse0c) {
        way = -way;
    }
    switch (m_step10) {
        case 0:
            if (!sub_1400867c0(memory.m_owner) && !memory.m_queue1d8.m_unk1c) {
                break;
            }
            ++m_step10;
            // fall through
        case 1: {
            const AiMoveRates* rates = dat_141568320->sub_1402f5220();
            Eva::EmVector from = memory.m_owner->m_pos1a70;
            from.y += rates->m_eyes98;
            Eva::EmVector to = Add(from, Scale(way, rates->m_reach9c));
            if (sub_1401441a0(&from, &to, 0xe)) {
                return 0;
            }
            command->vf40(way.x, way.z);
            command->vf38(0x20);
            ++m_step10;
            break;
        }
        case 2: {
            command->vf40(way.x, way.z);
            float limit = memory.m_arg_float0;
            if (limit < 0.0f) {
                limit = 15.0f;
            }
            if (memory.m_time60.ToFloat() < limit) {
                break;
            }
            if (memory.m_owner->m_sub11d0.m_state3f0 == 8) {
                command->vf38(0x800000);
                ++m_step10;
            } else {
                m_step10 += 2;
            }
            break;
        }
        case 3:
            memory.m_elapsed += seconds;
            if (!(memory.m_elapsed.ToFloat() > memory.m_arg_float1)) {
                break;
            }
            switch (memory.m_arg_int1) {
                case 0:
                    command->vf38(1);
                    break;
                case 1:
                    command->vf38(2);
                    break;
            }
            ++m_step10;
            break;
        default:
            memory.m_queue1d8.m_unk18 = 1;
            return 2;
    }
    return 1;
}

int AIBehaviorMove::Circle(Fix16 seconds, BattleAIMemory& memory) {
    Command* command = memory.m_owner->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    memory.m_time64 = Fix16::FromInt(static_cast<short>(memory.m_arg_int0));
    memory.m_arg_int1 = 1;
    if (Approach(seconds, memory, 0)) {
        return 1;
    }
    Eva::EmVector way = memory.m_target_way;
    Mob* owner = memory.m_owner;
    if (static_cast<unsigned int>(owner->m_sub1fd0.m_target_mode164) > 1) {
        return 0;
    }
    Mob* target = owner->m_sub1fd0.m_target050;
    if (target == nullptr || !sub_140278bd0(&way, &target->GetDir1cd0())) {
        return 0;
    }
    Normalize(&way);
    // To the side, on the ground.
    if (way.y < 0.99f && way.y > -0.99f) {
        way = Cross(way, Eva::EmMathConst::vUp);
        way.y = 0.0f;
    } else {
        way = Eva::EmMathConst::vX;
    }
    Normalize(&way);
    command->vf40(way.x, way.z);
    return 1;
}

// Flies up or down to the height of the goal.
inline int AIBehaviorMove::MatchHeight(BattleAIMemory& memory) {
    Mob* mob = memory.m_owner;
    if (mob == nullptr) {
        return 0;
    }
    Command* command = mob->GetCommand();
    if (command == nullptr) {
        return 0;
    }
    float limit = static_cast<float>(memory.m_arg_int0);
    const Eva::EmVector goal = memory.m_position70;
    const float way = goal.y - mob->m_pos1a70.y;
    if (limit < 0.0f) {
        limit = 0.5f;
    }
    if (memory.Func7D140()) {
        if (Abs(way) < 0.4f) {
            return 0;
        }
    } else if (Abs(way) < limit) {
        return 0;
    }
    const int state = memory.m_owner->m_sub11d0.m_state3f0;
    if (way > 0.0f) {
        if (!(state == 4 || state == 5 || state == 6 || state == 7) || state == 6) {
            command->vf38(0);
        }
        command->vf38(0x800000);
        if (!memory.m_unk1c0) {
            return 0;
        }
    } else {
        if (state != 6) {
            command->vf38(0);
            if (!memory.m_unk1c4) {
                return 0;
            }
        }
        command->vf38(0x200000);
    }
    return 1;
}

int AIBehaviorMove::Update(Fix16 seconds, BattleAIMemory& memory) {
    if (memory.m_owner == nullptr || MobStateUtil::IsDamageState(memory.m_owner->m_sub11d0.m_state3f0)) {
        return 0;
    }
    if (memory.m_order != 0x1d && memory.m_order != 0x59) {
        memory.FinishOrder();
    }
    if (Mob* mob = memory.m_owner) {
        m_previous80 = m_position90;
        m_position90 = mob->m_pos1a70;
    }
    int result = 0;
    switch (memory.m_order) {
        case 0x3:
            result = Approach(seconds, memory, 0);
            break;
        case 0x15:
            if (!HasTarget(memory)) return 0;
            result = Circle(seconds, memory);
            break;
        case 0x1c:
            if (!HasTarget(memory)) return 0;
            result = MoveToPoint(seconds, memory, 1, 0);
            break;
        case 0x1d:
            if (!memory.Func7CF40() && !HasTarget(memory)) return 0;
            result = DashAndOrder(seconds, memory);
            break;
        case 0x1f:
            if (!memory.Func7CF40() && !HasTarget(memory)) return 0;
            result = DashAside(seconds, memory);
            break;
        case 0x31:
            if (!memory.Func7CF40() && !HasTarget(memory)) return 0;
            result = MatchHeight(memory);
            break;
        case 0x59:
            if (!memory.Func7CF40() && !HasTarget(memory)) return 0;
            result = DashAndAttack(seconds, memory);
            break;
        case 0x63:
            result = Approach(seconds, memory, 1);
            break;
        case 0x65:
            result = ChangeHeight(seconds, memory, 1);
            break;
        case 0x66:
            result = ChangeHeight(seconds, memory, 0);
            break;
    }
    if (memory.m_order == 0x1d || memory.m_order == 0x59) {
        memory.Func7D580();
        if (result == 2) {
            if (memory.m_time60.value != 0 && sub_1400867c0(memory.m_owner) && !memory.Func7D040()) {
                memory.Func7D640();
            }
        } else if (result == 0) {
            memory.Func7D640();
        }
    }
    return result;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
