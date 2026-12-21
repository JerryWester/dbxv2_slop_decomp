#include "Game/Battle/MobShareStateExSkillDm2Brg.h"
#include "Eva/EmCamera.h"
#include "Eva/EmModel.h"
#include "Game/Battle/Dm2StageMarkers.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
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

void MobMatrixLookAt(Eva::EmMatrix* out, const Eva::EmVector* eye, const Eva::EmVector* at,
                  const Eva::EmVector* up);  // 0x1400d9620 (GUESS: name)
}

// A sphere for the culling test (the layout of Eva::EMG_BOUNDING).
struct BoundingSphere {
    BoundingSphere(float radius) : bounding() {
        bounding.box.radius = radius;
        bounding.box.min[3] = radius * radius;
        bounding.box.max[3] = radius * 2.0f;
    }
    void SetCenter(const Eva::EmVector& pos) { center = pos; }

    union {
        Eva::EMG_BOUNDING bounding;
        Eva::EmVector center;
    };
};

int IsNearer(const MobDm2BrgItem& a, const MobDm2BrgItem& b) {
    return a.m_distance08 < b.m_distance08;
}
inline const Eva::EmVector& RootPos(Mob* mob) {
    return MobField<Eva::EmVector>(mob, 0x430);
}
inline float FixedToFloat(int fixed) {
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}
inline Mob* GetLockTarget(Mob* mob) {
    int mode = MobField<int>(mob, 0x2134);
    if (mode >= 2) {
        return nullptr;
    } else if (mode < 0) {
        return nullptr;
    }
    return MobField<Mob*>(mob, 0x2020);
}

const int SHOT_CATEGORY = 6;
const int SHOT_ID = 0x21c;

}  // namespace

// 0x14012a680
void MobShareStateExSkillDm2Brg::OnEnter() {
    MobStateShareBase::OnEnter();
    m_phase48 = 0;
    m_delay4c = 0;
}

// 0x14012af60
int MobShareStateExSkillDm2Brg::OnUpdate(float dt) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    switch (m_phase48) {
    case 0:
        if (CollectSpawnPoints() != 0) {
            m_phase48 = 1;
        }
        break;
    case 1:
        if (FixedToFloat(m_delay4c) >= 0.0f) {
            m_delay4c -= static_cast<int>(static_cast<std::int64_t>(dt * 3932160.0f));
            break;
        }
        if (m_shotMarkers38.size() > 0) {
            std::list<MobDm2BrgItem>::iterator it = m_shotMarkers38.begin();
            if (it != m_shotMarkers38.end()) {
                Eva::EmVector pos = it->m_marker00 != nullptr ? it->m_marker00->m_positionD0 : Eva::EmMathConst::vW;
                Eva::EmVector dir = Eva::EmMathConst::vZ;
                g_shotManager14157f960->SpawnShot(SHOT_CATEGORY, SHOT_ID, 0, &pos, &dir, m_mob08, nullptr, nullptr, 0, -1);
                it->m_marker00 = nullptr;
                it->m_distance08 = 0.0f;
                for (it = m_shotMarkers38.begin(); it != m_shotMarkers38.end();) {
                    if (it->m_marker00 == nullptr) {
                        it = m_shotMarkers38.erase(it);
                    } else {
                        ++it;
                    }
                }
            }
            m_delay4c = 60 << 16;
            if (m_shotMarkers38.size() > 0) {
                break;
            }
        }
        m_phase48 = 0;
        break;
    }
    return 0;
}

// 0x14012b1d0
int MobShareStateExSkillDm2Brg::CollectSpawnPoints() {
    Dm2BattleMgr* mgr = g_battleMgr1415681c0;
    Dm2StageMap* map = mgr != nullptr ? mgr->m_map3960 : nullptr;
    Mob* target = GetLockTarget(m_mob08);
    if (mgr != nullptr && target == nullptr) {
        for (int i = 0; i < 14; ++i) {
            Mob* mob = mgr->GetMob(i);
            if (mob != nullptr && mgr->AreHostile(m_mob08->GetIndex(), mob->GetIndex()) == 0) {
                if (mgr->CheckPair(m_mob08->GetIndex(), mgr->m_mobs3a58[i]->GetIndex()) != 0) {
                    target = mgr->m_mobs3a58[i];
                }
                break;
            }
        }
    }

    m_markers28.clear();
    if (map != nullptr && target != nullptr) {
        int count = map->GetMarkerCount();
        for (int i = 0; count > i; ++i) {
            Dm2StageMarker* marker = map->GetMarker(i);
            if (marker == nullptr) {
                continue;
            }
            std::string name = marker->GetName();
            if (name.find(g_dm2UltMarker141487d50) != std::string::npos) {
                MobDm2BrgItem item;
                item.m_marker00 = marker;
                Eva::EmVector center;
                item.m_distance08 = Distance3(*MobGetCenterPos(target, &center), marker->m_positionD0);
                m_markers28.push_back(item);
            }
        }
    }
    if (m_markers28.size() != 0) {
        m_markers28.sort(IsNearer);
    }

    m_shotMarkers38.clear();
    for (std::list<MobDm2BrgItem>::iterator it = m_markers28.begin(); it != m_markers28.end(); ++it) {
        if (target == nullptr || it->m_marker00 == nullptr) {
            continue;
        }
        BoundingSphere bounding(1.0f);
        bounding.SetCenter(it->m_marker00->m_positionD0);
        Eva::EmVector at = RootPos(target) + target->GetDir();
        const Eva::EmVector& eye = RootPos(target);
        Eva::EmMatrix view;
        MobMatrixLookAt(&view, &eye, &at, &Eva::EmMathConst::vUp);
        Eva::EmVector out;
        if (Eva::emCalcViewFrustumCulling(&out, &Eva::EmMathConst::mIdentity, &view,
                                          &MobField<Eva::EmFrustum>(target, 0x23c),
                                          &bounding.bounding) != 0 &&
            it->m_distance08 <= 20.0f) {
            MobDm2BrgItem item = *it;
            m_shotMarkers38.push_back(item);
        }
    }
    return m_shotMarkers38.size() > 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
