#pragma once
#include <list>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

struct Dm2StageMarker;

// A marked place of the stage and its distance to the target.
struct MobDm2BrgItem {
    MobDm2BrgItem() : m_marker00(nullptr), m_distance08(0.0f) {}
    Dm2StageMarker* m_marker00;
    float m_distance08;
};

// DM2 is GUESSED to be Demigra's second form (the skills of a boss fight).
class MobShareStateExSkillDm2Brg : public MobStateShareBase {
public:
    explicit MobShareStateExSkillDm2Brg(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_EX_SKILL_DM2_BRG, -1), m_phase48(0), m_delay4c(0) {}
    ~MobShareStateExSkillDm2Brg() override {}
    void OnEnter() override;                  // [1] 0x14012a680
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x14012af60

private:
    // Lists the markers near the target that it can see; 0 when there are none.
    int CollectSpawnPoints();                 // 0x14012b1d0 (GUESS: name)

    std::list<MobDm2BrgItem> m_markers28;     // all "DM2_ULT" markers, nearest first
    std::list<MobDm2BrgItem> m_shotMarkers38; // the ones still to fire from
    int m_phase48;                            // 0 look for markers, 1 fire
    int m_delay4c;                            // 16.16 fixed-point frames to the next shot
};
static_assert(sizeof(MobShareStateExSkillDm2Brg) == 0x50, "MobShareStateExSkillDm2Brg size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
