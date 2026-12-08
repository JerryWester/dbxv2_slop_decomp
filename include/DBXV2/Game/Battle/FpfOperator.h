#pragma once

namespace XG {
namespace Eva {
class Skeleton;
struct EmVector;
}

namespace Game {
namespace Battle {

class Mob;
class MobFpfTarget;
struct FpfHeader;

class FPF_Operator {
public:
    virtual ~FPF_Operator() {}

    static int ApplyLoaded(const Mob* mob);

    int Apply(const Mob* mob, const FpfHeader* file, int useScale, float scale,
              const Eva::EmVector& rotation);

private:
    int ApplyToTarget(MobFpfTarget* target, int character, int costume, const FpfHeader* file,
                      int useScale, float scale, const Eva::EmVector& rotation);
};

void ApplyFpfEyeParameters(Eva::Skeleton* skeleton, const Eva::EmVector& parameters);

}  // namespace Battle
}  // namespace Game
}  // namespace XG
