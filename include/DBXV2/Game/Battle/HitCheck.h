#pragma once

namespace XG {
namespace Game {
namespace Battle {

class Mob;
struct MobHitRecord;

// Decides once a frame which of the contacts found by Hit count (GUESS: names).
class HitCheck {
public:
    // A hit that the attacker only shares with the fighter it is linked to.
    static int IsFromLinked(const Mob* mob, const MobHitRecord* record);  // 0x14010bb20
    static void Run();                                                    // 0x14010bb60
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
