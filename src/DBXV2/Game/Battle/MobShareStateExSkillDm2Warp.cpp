#include "Game/Battle/MobShareStateExSkillDm2Warp.h"
#include <algorithm>
#include <list>
#include <vector>
#include "Eva/EmRandom.h"
#include "Game/Battle/Dm2StageMarkers.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

// The marker names are copied through the shared out-of-line assign.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);
}

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct WarpPlace {
    int m_index00;
    Dm2StageMarker* m_marker08;
    float m_distance10;
};

int IsNearer(const WarpPlace& a, const WarpPlace& b) {
    return a.m_distance10 < b.m_distance10;
}

// Random number below n for the shuffle.
struct RandomIndex {
    explicit RandomIndex(Eva::EmRandom& random) : m_random(random) {}
    unsigned int operator()(unsigned int n) { return static_cast<unsigned int>(m_random.GetFlt() * static_cast<float>(n)); }
    Eva::EmRandom& m_random;
};

}  // namespace

// 0x14012a6a0
void MobShareStateExSkillDm2Warp::OnEnter() {
    MobStateShareBase::OnEnter();

    Dm2StageMap* map = GetStageMap();
    std::list<WarpPlace> places;
    Eva::EmRandom random;
    places.clear();
    if (map != nullptr) {
        int index = 0;
        int count = map->GetMarkerCount();
        for (int i = 0; count > i; ++i) {
            Dm2StageMarker* marker = map->GetMarker(i);
            if (marker == nullptr) {
                continue;
            }
            std::string name = marker->GetName();
            if (name.find(g_dm2WarpMarker141487d60) != std::string::npos) {
                WarpPlace place;
                place.m_index00 = index;
                place.m_marker08 = marker;
                Eva::EmVector center;
                place.m_distance10 = Distance3(*MobGetCenterPos(m_mob08, &center), marker->m_positionD0);
                places.push_back(place);
                ++index;
            }
        }
    }

    // Any place but the nearest one.
    if (places.size() != 0) {
        places.sort(IsNearer);
        random.SetSeed(GetTimeSeed());
        int count = static_cast<int>(places.size());
        int pick = random.GetInt() % count;
        std::list<WarpPlace>::iterator it = places.begin();
        for (int rank = 0; it != places.end(); ++it, ++rank) {
            if (it->m_index00 == pick) {
                if (rank == 0) {
                    std::vector<int> others;
                    for (int i = 0; i < count; ++i) {
                        if (i != pick) {
                            others.push_back(i);
                        }
                    }
                    std::random_shuffle(others.begin(), others.end(), RandomIndex(random));
                    pick = others.at(0);
                } else {
                    Eva::EmVector pos = it->m_marker08->m_positionD0;
                    MobSetPosition(m_mob08, &pos, 0);
                    break;
                }
            }
        }
    }
    MobSetPitch(m_mob08, 0.0f, 0);
}

// 0x14012b160
int MobShareStateExSkillDm2Warp::OnUpdate(float dt) {
    (void)dt;
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
