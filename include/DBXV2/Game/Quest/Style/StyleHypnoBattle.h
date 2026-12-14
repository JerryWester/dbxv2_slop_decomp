#pragma once

#include "Game/Quest/QuestStyleInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Style {

// The hypnosis battle quest style (vtable 0x141114058, type 3). One quest
// cast (team 6) is the hypnotist; while the players are on the hypno stage
// it makes the other players' allies turn on them at random intervals, and
// the battle asks it which players are hypnotized.
class StyleHypnoBattle : public QuestStyleInterface {
public:
    explicit StyleHypnoBattle(int stage);  // 0x14081bd30

    int vf01() override { return 1; }  // ICF 0x14001fa10
    void vf03(StyleCast* attacker, StyleCast* target) override;
    void vf05() override;  // registers the hypnotist and the casts
    void Update(float dt) override;
    void OnHit(StyleCast* cast, int damage, float power, int flags) override;
    int vf15() override;   // 0 while an ally can still fight, else 2
    void vf16() override;  // forgets the stage and the hypnotist
    int GetType() override { return 3; }  // ICF 0x140088f10

    virtual void vf19(int player);
    virtual int IsHypnotized(int player);     // [20]
    virtual int IsPlayerDown(int player);     // [21]
    virtual float GetPower(int player);       // [22]
    virtual int GetCastIndex(int player);     // [23]
    virtual int GetStage() { return m_stage10; }  // [24], ICF 0x1400433d0

    void UpdateHypno(float dt);  // 0x14081c010
    void ResetTimer();           // 0x14081c750

private:
    int m_stage10;
    int m_hypno14;   // the hypnotist's cast index
    float m_timer18;  // seconds to the next provocation
};

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
