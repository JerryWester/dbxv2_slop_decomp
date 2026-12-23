#pragma once
// Helpers the battle code shares: finding a fighter by its index, angles and
// directions, and questions about the current battle. GUESS: all names; the
// functions stand between TraningManager and AvatarDataManager in the game.
#include "Eva/EmMath.h"

struct MobVfxParam;

namespace XG {
class MapObject;
class MapWorld;
namespace Eva {
class EmCamera;
class EmRandom;
}
namespace Game {
namespace Battle {

class Mob;
class MobVfxOwner;
struct MobHitRecord;

struct BattleUtil {
    enum Side { kSideFront = 0, kSideBack = 1, kSideRight = 2, kSideLeft = 3 };

    // The angle as a lean of at most a quarter turn to each side.
    static float LeanAngle(float angle);                                              // 0x140278b00
    // `to` plus or minus a full turn, whichever is nearest to `from`.
    static float NearestAngle(float from, float to);                                  // 0x140278b90
    // On which side of `front` a direction is, seen from above.
    static int GetSide(const Eva::EmVector* dir, const Eva::EmVector* front);         // 0x140278bd0
    static int IsBehind(const Eva::EmVector* dir, const Eva::EmVector* front);        // 0x140278d80
    // The direction of a stick in the world, seen through the camera.
    static Eva::EmVector StickToWorld(const Eva::EmCamera* camera, float x, float y);  // 0x140278eb0
    // How the fighter takes a hit (the result of Mob::vf74, 5 when it guards by itself).
    static int GetHitSide(Mob* mob, const MobHitRecord* record, const Eva::EmVector* pos);  // 0x140279070
    static void QuatToAngles(const Eva::EmQuat* rotate, float* pitch, float* yaw);    // 0x140279130
    static void DirToAngles(const Eva::EmVector* dir, const float* offset, float* pitch, float* yaw);  // 0x1402792a0
    // Whether nothing solid is below the fighter in the event with kind 24.
    static int IsOverVoid(Mob* mob);                                                  // 0x1402793e0
    static int IsEvent24();                                                           // 0x140279600
    // Whether the fighter flies into a ceiling that is nearer than `distance`.
    static int HitsCeiling(Mob* mob, float distance);                                 // 0x140279620
    static int IsDM2(Mob* mob);                                                       // 0x140279860
    static int IsInBattle(Mob* mob);                                                  // 0x1402798f0
    static float GetAllstarBuff(int kind);                                            // 0x140279940
    static Mob* GetMob(int index);                                                    // 0x1402799e0
    // Where a named object of the stage is and where it looks. The stage of the battle without a map.
    static MapObject* GetStagePoint(const char* name, MapWorld* map, Eva::EmVector* pos, Eva::EmVector* dir);  // 0x140279a10
    static int IsKind1(int kind);                                                     // 0x140279ac0
    static int Func279AD0();                                                          // 0x140279ad0
    static int IsLocalRule7(Mob* mob);                                                // 0x140279b00
    static void SeedFromTime(Eva::EmRandom* random);                                  // 0x140279b50
    static void PlayEffect(MobVfxOwner* owner, int id);                               // 0x140279ba0
};

} } }  // namespace XG::Game::Battle
