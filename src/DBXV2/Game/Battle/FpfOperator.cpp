#include "Game/Battle/FpfOperator.h"
#include "Game/Battle/FpfFile.h"

#include "Eva/EmMaterialContainer.h"
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct MobFpfFields {
    unsigned char unknown00[0xb4];
    int character;
    int costume;
    unsigned char unknownBC[0x4d0 - 0xbc];
    const BattleCharacterFiles* files;
    MobFpfTarget* target;
    unsigned char unknown4E0[0x6570 - 0x4e0];
    float scale;
    Eva::EmVector rotation;
};

static_assert(offsetof(MobFpfFields, target) == 0x4d8, "Mob FPF target offset");
static_assert(offsetof(MobFpfFields, rotation) == 0x6580, "Mob FPF rotation offset");

const char* eyeMaterials[] = {
    "eye_l", "eye_r",
    "eye_l_sub", "eye_r_sub",
    "eye_L_SS", "eye_R_SS",
    "eye_L_SS3", "eye_R_SS3",
};

}  // namespace

int FPF_Operator::ApplyLoaded(const Mob* mob) {
    const auto& fields = *reinterpret_cast<const MobFpfFields*>(mob);
    if (!fields.files)
        return 0;
    const auto* file = GetLoadedFpf(fields.files);
    if (!file || !fields.target)
        return 0;

    using GetVariant = int (*)(MobFpfTarget*);
    const auto* table = *reinterpret_cast<const GetVariant* const*>(fields.target);
    if (!MatchesFpf(file, fields.character, fields.costume, table[0xe8 / sizeof(void*)](fields.target), 0))
        return 0;

    FPF_Operator operation;
    const float scale = fields.scale;
    Eva::EmVector rotation = fields.rotation;
    return operation.Apply(mob, file, 1, scale, rotation);
}

int FPF_Operator::Apply(const Mob* mob, const FpfHeader* file, int useScale, float scale,
                       const Eva::EmVector& rotation) {
    if (!mob)
        return 0;

    const auto& fields = *reinterpret_cast<const MobFpfFields*>(mob);
    return ApplyToTarget(fields.target, fields.character, fields.costume, file, useScale, scale, rotation);
}

void ApplyFpfEyeParameters(Eva::Skeleton* skeleton, const Eva::EmVector& parameters) {
    if (!skeleton)
        return;
    auto* model = skeleton->GetModel(2);
    if (!model)
        return;
    auto* container = model->GetMaterial();
    if (!container)
        return;

    std::size_t eye = 0;
    for (auto column = eyeMaterials; column < eyeMaterials + 2; ++column, ++eye) {
        const float* first = eye == 0 ? &parameters.x : &parameters.z;
        const float* second = eye == 0 ? &parameters.y : &parameters.w;
        for (std::size_t style = 0; style < 4; ++style) {
            const int index = container->GetIndex(column[style * 2]);
            if (index >= 0) {
                auto* material = container->GetMaterial(index);
                if (material) {
                    material->SetParameter(static_cast<Eva::EmShaderParamId>(0x13), first, 1);
                    material->SetParameter(static_cast<Eva::EmShaderParamId>(0x14), second, 1);
                }
            }
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
