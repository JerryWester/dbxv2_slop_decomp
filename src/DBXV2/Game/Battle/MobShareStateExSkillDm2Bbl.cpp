#include "Game/Battle/MobShareStateExSkillDm2Bbl.h"
#include "Game/Battle/Dm2StageMarkers.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/Shot/Actor.h"
#include "Game/Battle/Shot/Manager.h"

// The marker names are copied through the shared out-of-line assign.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);
}

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
extern Shot::Manager* g_shotManager14157f960;  // 0x14157f960

void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
}

// The physics character (Mob+0x4e0) and the body (Mob+0x4d8).
struct Dm2Physics {
    void Call(int offset) {
        typedef void (__fastcall *Fn)(Dm2Physics*);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[offset / 8])(this);
    }
};
struct Dm2Body {
    void GetBonePos(Eva::EmVector* out, int bone) {
        typedef void (__fastcall *Fn)(Dm2Body*, Eva::EmVector*, int);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x210 / 8])(this, out, bone);
    }
};
struct Dm2Camera {
    void Focus(int mode, int target, float duration);  // sub_14010f670
};

inline unsigned int& MobFlags74(Mob* mob) {
    return MobField<unsigned int>(mob, 0x74);
}
inline unsigned int& MobFlags78(Mob* mob) {
    return MobField<unsigned int>(mob, 0x78);
}
inline Dm2Physics*& MobPhysics(Mob* mob) {
    return MobField<Dm2Physics*>(mob, 0x4e0);
}
inline Mob* LockTargetOrNull(Mob* mob) {
    return MobField<unsigned int>(mob, 0x2134) <= 1 ? MobField<Mob*>(mob, 0x2020) : nullptr;
}
inline void Normalize3(Eva::EmVector& v) {
    float length = std::sqrt(LengthSq3(v));
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
}

inline int MinOf(int a, int b) {
    return a < b ? a : b;
}

const int SHOT_CATEGORY = 5;
const int SHOT_ID = 0x21d;
const int BUBBLE_MAX = 8;

}  // namespace

// 0x14012a0e0
void MobShareStateExSkillDm2Bbl::OnEnter() {
    MobStateShareBase::OnEnter();

    Dm2BattleMgr* mgr = g_battleMgr1415681c0;
    Dm2StageMap* map = mgr != nullptr ? mgr->m_map3960 : nullptr;
    std::vector<Dm2StageMarker*> markers;
    MobFlags74(m_mob08) |= 1;
    MobFlags78(m_mob08) |= 0x100;
    MobFlags78(m_mob08) |= 0x200;
    if (MobPhysics(m_mob08) != nullptr) {
        MobFlags78(m_mob08) |= 1;
        MobPhysics(m_mob08)->Call(0x48);
        MobPhysics(m_mob08)->Call(0x28);
    }
    if (mgr != nullptr) {
        mgr->ResetArea();
    }
    if (map != nullptr) {
        int count = map->GetMarkerCount();
        for (int i = 0; count > i; ++i) {
            Dm2StageMarker* marker = map->GetMarker(i);
            if (marker == nullptr) {
                continue;
            }
            std::string name = marker->GetName();
            if (name.find(g_dm2BblMarker141487d58) != std::string::npos) {
                markers.push_back(marker);
            }
        }
    }

    int count = MinOf(static_cast<int>(markers.size()), BUBBLE_MAX);
    m_bubbles38.clear();
    for (int i = 0; i < count; ++i) {
        Shot::Manager* shots = g_shotManager14157f960;
        Eva::EmVector pos = markers.at(i) != nullptr ? markers.at(i)->m_positionD0 : Eva::EmMathConst::vW;
        Eva::EmVector dir = Eva::EmMathConst::vZ;
        Mob* target = LockTargetOrNull(m_mob08);
        if (target != nullptr) {
            Eva::EmVector center;
            dir = *MobGetCenterPos(target, &center) - pos;
            Normalize3(dir);
        }
        MobDm2BblItem item;
        item.m_index00 = i;
        item.m_shot08 = shots->SpawnShot(SHOT_CATEGORY, SHOT_ID, 1, &pos, &dir, m_mob08, nullptr, nullptr, 0, -1);
        item.m_occupied10 = 0;
        m_bubbles38.push_back(item);
    }

    // The fighter goes into a random one.
    if (m_bubbles38.size() > 0) {
        m_random28.SetSeed(GetTimeSeed());
        int pick = m_random28.GetInt() % static_cast<unsigned int>(m_bubbles38.size());
        int index = 0;
        for (std::list<MobDm2BblItem>::iterator it = m_bubbles38.begin(); it != m_bubbles38.end(); ++it, ++index) {
            if (index == pick) {
                it->m_occupied10 = 1;
            }
        }
    }
    MobSetPitch(m_mob08, 0.0f, 0);
}

// 0x14012a040
void MobShareStateExSkillDm2Bbl::OnExit() {
    for (std::list<MobDm2BblItem>::iterator it = m_bubbles38.begin(); it != m_bubbles38.end(); ++it) {
        if (it->m_shot08 != nullptr) {
            it->m_shot08->vf01(m_mob08, 0);
        }
    }
    if (g_battleMgr1415681c0 != nullptr) {
        g_battleMgr1415681c0->ResetArea();
    }
    MobFlags74(m_mob08) &= ~1u;
    MobFlags78(m_mob08) &= ~0x100u;
    MobFlags78(m_mob08) &= ~0x200u;
    if (MobPhysics(m_mob08) != nullptr) {
        MobFlags78(m_mob08) &= ~1u;
        MobPhysics(m_mob08)->Call(0x40);
    }
}

// 0x14012ac70
int MobShareStateExSkillDm2Bbl::OnUpdate(float dt) {
    (void)dt;
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }

    int broken = 0;    // the target hit the right one
    int inside = 0;
    int vanished = 0;
    int index = 0;
    for (std::list<MobDm2BblItem>::iterator it = m_bubbles38.begin(); it != m_bubbles38.end(); ++it, ++index) {
        Shot::Actor* shot = it->m_shot08;
        if (shot != nullptr) {
            if (shot->vf21() != 0 && shot->vf22() != 0 && it->m_occupied10 != 0) {
                broken = 1;
            }
            if (shot->vf14() != 0) {
                if (it->m_occupied10 != 0) {
                    // Keeps the fighter's body in the middle.
                    Eva::EmVector pos = *shot->vf11();
                    Eva::EmVector bone;
                    const Eva::EmVector cur = MobField<Eva::EmVector>(m_mob08, 0x1a70);
                    MobField<Dm2Body*>(m_mob08, 0x4d8)->GetBonePos(&bone, 4);
                    pos = pos + (cur - bone);
                    MobSetPosition(m_mob08, &pos, 0);
                    Mob* target = LockTargetOrNull(m_mob08);
                    if (target != nullptr) {
                        Eva::EmVector from;
                        Eva::EmVector to;
                        Eva::EmVector dir = *MobGetCenterPos(target, &to) - *MobGetCenterPos(m_mob08, &from);
                        MobSetFaceDir(m_mob08, &dir, 1);
                    }
                    inside = 1;
                }
            } else {
                vanished = it->m_occupied10 != 0 ? 1 : vanished;
            }
        }
        Dm2BattleMgr* mgr = g_battleMgr1415681c0;
        if (mgr != nullptr) {
            if (shot != nullptr && shot->vf14() != 0) {
                mgr->SetAreaShot(index, shot);
            } else {
                mgr->SetAreaShot(index, nullptr);
            }
        }
    }
    if (inside != 0 && broken == 0 && vanished == 0) {
        return 0;
    }

    Eva::EmVector offset = Eva::EmMathConst::vW - MobField<Eva::EmVector>(m_mob08, 0x1a70);
    if (LengthSq3(offset) >= 56.0f * 56.0f) {
        MobSetPosition(m_mob08, &Eva::EmMathConst::vW, 0);
    }
    Dm2BattleMgr* mgr = g_battleMgr1415681c0;
    if (mgr != nullptr) {
        Mob* local = mgr->GetMob(mgr->m_view7c.GetLocal());
        if (local != nullptr) {
            MobField<Dm2Camera>(local, 0x1fd0).Focus(5, m_mob08->GetIndex(), 30.0f);
        }
    }
    if (broken != 0) {
        return MOB_STATE_STUN;
    }
    return CheckMovementOrIdle(0, 0);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
