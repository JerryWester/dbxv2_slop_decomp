#include "Game/Battle/FpfOperator.h"
#include "Game/Battle/FpfFile.h"
#include "Game/Battle/FpfMath.h"

#include "Eva/EmMaterialContainer.h"
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"
#include <cmath>
#include <cstddef>
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

struct FpfAttachment {
    unsigned char unknown00[8];
    Eva::Skeleton* skeleton;
    unsigned char unknown10[0x20];
    Eva::EmMatrix world;
};

static_assert(offsetof(FpfAttachment, world) == 0x30, "FPF attachment world matrix offset");

void SetAttachmentMatrix(FpfAttachment* attachment, const Eva::EmMatrix* matrix) {
    attachment->world = *matrix;
}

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

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmVector;
using Eva::Skeleton;
using Eva::Transform;

// The pose section follows the fields read by the FPF file validator.
struct FpfPoseFile {
    FpfHeader header;
    unsigned char unknown2C[4];
    EmVector translation;
    EmVector rootVector40;
    EmVector rootVector50;
    float baseScale;
    unsigned char unknown64[4];
    float scaleMultiplier;
    unsigned char unknown6C[4];
    std::uint32_t anchorNode;
    unsigned char unknown74[12];
    std::uint32_t scaledNode;
    unsigned char unknown84[0xd4 - 0x84];
    int attachmentParentNodes[kFpfSectionCount];
    unsigned char unknown15C[4];
    FpfOffsets offsets;
};

struct FpfPart {
    unsigned char unknown00[0x10];
    Skeleton* skeleton;
    unsigned char unknown18[0x10];
    const Skeleton* parentSkeleton;
    int parentNode;
    unsigned char unknown34[0xc];
    EmMatrix world;
};

enum FpfTargetSlot : std::size_t {
    getVariant = 0xe8,
    prepareRoot = 0x1d8,
    setRootMatrix = 0x1e0,
    getPartWorld = 0x250,
    setRootPosition = 0x258,
    setRootVector40 = 0x268,
    setRootVector50 = 0x278,
    setCharacterScale = 0x320,
    getRootMatrix = 0x460,
    getPart = 0x4e0,
    getPartCount = 0x4e8,
    getAttachment = 0x4f0,
    getAttachmentCount = 0x4f8,
    getMainSkeleton = 0x530,
};

static_assert(offsetof(FpfPoseFile, translation) == 0x30, "FPF root position offset");
static_assert(offsetof(FpfPoseFile, offsets) == 0x160, "FPF pose offset table");
static_assert(offsetof(FpfPoseFile, attachmentParentNodes) == 0xd4, "FPF attachment parent nodes");
static_assert(offsetof(FpfPart, world) == 0x40, "FPF part world matrix offset");

template <typename Function>
Function targetMethod(MobFpfTarget* target, FpfTargetSlot slot) {
    const auto* table = *reinterpret_cast<const Function* const*>(target);
    return table[slot / sizeof(void*)];
}

enum FpfMatrixIndex {
    bindMatrix,
    localMatrix,
    globalMatrix,
    modelMatrix,
    skinMatrix,
};

__forceinline EmMatrix readNodeMatrix(const FpfTransform* node, FpfMatrixIndex index) {
    if (!node)
        return EmMathConst::mIdentity;
    EmMatrix matrix;
    std::memcpy(&matrix, node->data + index * sizeof(matrix), sizeof(matrix));
    return matrix;
}

__forceinline EmMatrix rootRotation(const EmVector& rotation, const EmMatrix& current) {
    if (!VectorsDiffer(&rotation, &EmMathConst::vZero))
        return current;

    const float sx = std::sin(rotation.x);
    const float cx = std::cos(rotation.x);
    const float sy = std::sin(rotation.y);
    const float cy = std::cos(rotation.y);
    const float sz = std::sin(rotation.z);
    const float cz = std::cos(rotation.z);

    EmMatrix matrix = EmMathConst::mIdentity;
    matrix.m[0][0] = (sy * sx) * sz + cz * cy;
    matrix.m[0][1] = sz * cx;
    matrix.m[0][2] = (sz * sx) * cy - cz * sy;
    matrix.m[1][0] = (cz * sx) * sy - sz * cy;
    matrix.m[1][1] = cz * cx;
    matrix.m[1][2] = (cy * sx) * cz + sz * sy;
    matrix.m[2][0] = sy * cx;
    matrix.m[2][1] = -sx;
    matrix.m[2][2] = cy * cx;
    return matrix;
}

__forceinline EmVector rotatePosition(const EmVector& position, const EmMatrix& matrix) {
    const __m128 x = _mm_mul_ps(_mm_set1_ps(position.x), matrix.r[0]);
    const __m128 y = _mm_mul_ps(_mm_set1_ps(position.y), matrix.r[1]);
    const __m128 z = _mm_mul_ps(_mm_set1_ps(position.z), matrix.r[2]);
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(x, y), z);
    return result;
}

__forceinline EmVector readGlobalPosition(const FpfTransformList* list, std::uint32_t index) {
    const EmMatrix matrix = readNodeMatrix(GetFpfTransform(list, index), globalMatrix);
    Transform transform;
    SetTransformFromMatrix(&transform, &matrix);
    return transform.translate;
}

__forceinline void setNodeTransform(Transform& transform, const EmMatrix& matrix) {
    EmMatrix basis;
    const float z = NormalizeFpfAxis<true>(basis.Row(2), matrix.m[2]);
    const float y = NormalizeFpfAxis<true>(basis.Row(1), matrix.m[1]);
    const float x = NormalizeFpfAxis<true>(basis.Row(0), matrix.m[0]);
    transform.scale.Set(x, y, z, 1.0f);
    SetRotationFromBasis(&transform.rotate, &basis);
    transform.translate = matrix.Row(3);
}

template <bool inlineTransform>
__forceinline void applyPartNodes(Skeleton* skeleton, const FpfTransformList* list) {
    skeleton->SetBaseNodeIndex(list->baseNode);
    for (std::uint32_t i = 0; i < list->count; ++i) {
        const auto* record = GetFpfTransform(list, i);
        const auto bind = readNodeMatrix(record, bindMatrix);
        const auto local = readNodeMatrix(record, localMatrix);
        const auto global = readNodeMatrix(record, globalMatrix);
        if (inlineTransform) {
            setNodeTransform(skeleton->GetNodeBindTransform(i), bind);
            setNodeTransform(skeleton->GetNodeLocalTransform(i), local);
            setNodeTransform(skeleton->GetNodeGlobalTransform(i), global);
        } else {
            SetTransformFromMatrix(&skeleton->GetNodeBindTransform(i), &bind);
            SetTransformFromMatrix(&skeleton->GetNodeLocalTransform(i), &local);
            SetTransformFromMatrix(&skeleton->GetNodeGlobalTransform(i), &global);
        }
        skeleton->GetNodeGlobalMatrix(i) = readNodeMatrix(record, modelMatrix);
        skeleton->GetNodeSkinMatrix(i) = readNodeMatrix(record, skinMatrix);
    }
}

__forceinline void applyBaseNodes(Skeleton* skeleton, const FpfTransformList* list, bool rescale, float scale,
                    std::uint32_t scaledNode, bool recompute) {
    if (!rescale) {
        applyPartNodes<false>(skeleton, list);
    } else {
        skeleton->SetBaseNodeIndex(list->baseNode);
        for (std::uint32_t i = 0; i < list->count; ++i) {
            const auto* record = GetFpfTransform(list, i);
            const auto bind = readNodeMatrix(record, bindMatrix);
            const auto local = readNodeMatrix(record, localMatrix);
            SetTransformFromMatrix(&skeleton->GetNodeBindTransform(i), &bind);
            SetTransformFromMatrix(&skeleton->GetNodeLocalTransform(i), &local);
            if (i == scaledNode) {
                auto& localScale = skeleton->GetNodeLocalTransform(i).scale;
                localScale.v = _mm_mul_ps(_mm_set1_ps(scale), localScale.v);
            }
        }
    }

    if (rescale || recompute) {
        skeleton->CalcNodeGlobalTransforms();
        skeleton->SolveNodeGlobalTransforms();
        skeleton->CalcNodeGlobalMatrices();
        skeleton->CalcNodeSkinMatrices(0);
    }
}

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

int FPF_Operator::ApplyToTarget(MobFpfTarget* target, int character, int costume, const FpfHeader* header,
                               int useScale, float scale, const Eva::EmVector& rotation) {
    if (!target || !header)
        return 0;

    const auto& file = *reinterpret_cast<const FpfPoseFile*>(header);
    float effectiveScale = 1.0f;
    if (useScale) {
        const float requestedScale = scale * file.scaleMultiplier;
        effectiveScale = requestedScale > 0.1f ? requestedScale : 0.1f;
    }

    using ReadVariant = int (*)(MobFpfTarget*);
    if (!MatchesFpf(header, character, costume, targetMethod<ReadVariant>(target, getVariant)(target), 0))
        return 0;

    using ReadRoot = const EmMatrix& (*)(MobFpfTarget*);
    using WriteMatrix = void (*)(MobFpfTarget*, const EmMatrix&);
    using WriteVector = void (*)(MobFpfTarget*, const EmVector&);
    using WriteScale = void (*)(MobFpfTarget*, float);
    using ReadSkeleton = Skeleton* (*)(MobFpfTarget*);
    using ReadPartCount = int (*)(MobFpfTarget*, int);
    using ReadPart = FpfPart* (*)(MobFpfTarget*, int, int);
    using ReadAttachment = FpfAttachment* (*)(MobFpfTarget*, int, int);
    using ReadPartWorld = void (*)(MobFpfTarget*, EmMatrix&);
    const auto* bytes = reinterpret_cast<const unsigned char*>(header);

    if (const auto* base = reinterpret_cast<const FpfTransformList*>(GetFpfBasePose(&file.offsets, bytes))) {
        EmMatrix root = targetMethod<ReadRoot>(target, getRootMatrix)(target);
        const EmVector anchor = readGlobalPosition(base, file.anchorNode);
        const EmVector scaleCenter = readGlobalPosition(base, file.scaledNode);
        targetMethod<WriteVector>(target, prepareRoot)(target, root.Row(3));
        root = rootRotation(rotation, root);
        targetMethod<WriteMatrix>(target, setRootMatrix)(target, root);

        EmVector position;
        position.v = _mm_sub_ps(file.translation.v, _mm_mul_ps(_mm_set1_ps(1.0f - effectiveScale),
                                                               _mm_sub_ps(scaleCenter.v, anchor.v)));
        const EmVector rootPosition = rotatePosition(position, root);
        targetMethod<WriteVector>(target, setRootPosition)(target, rootPosition);
        targetMethod<WriteVector>(target, setRootVector40)(target, file.rootVector40);
        targetMethod<WriteVector>(target, setRootVector50)(target, file.rootVector50);
        targetMethod<WriteScale>(target, setCharacterScale)(target, effectiveScale * file.baseScale);

        auto* skeleton = targetMethod<ReadSkeleton>(target, getMainSkeleton)(target);
        applyBaseNodes(skeleton, base, useScale && effectiveScale != 1.0f, effectiveScale,
                       file.scaledNode, character == 30 && costume == 10);
        const float* eye = header->eyeParameters;
        ApplyFpfEyeParameters(skeleton, EmVector(eye[0], eye[1], eye[2], eye[3]));
    }

    // Attachments consume the part matrices written by the first pass.
    for (int group = 0; group < 10; ++group) {
        const int count = targetMethod<ReadPartCount>(target, getPartCount)(target, group);
        for (int index = 0; index < count; ++index) {
            const auto* list = GetFpfPrimary(&file.offsets, bytes, count * group + index);
            if (!list)
                continue;
            auto* part = targetMethod<ReadPart>(target, getPart)(target, group, index);
            if (!part)
                continue;

            EmMatrix world;
            targetMethod<ReadPartWorld>(target, getPartWorld)(target, world);
            if (part->parentSkeleton && part->parentNode >= 0) {
                EmMatrix parent = part->parentSkeleton->GetNodeGlobalMatrix(part->parentNode);
                world = *PostMultiplyMatrix(&parent, &world);
            }
            part->world = world;
            applyPartNodes<true>(part->skeleton, list);
        }
    }

    for (int group = 0; group < 10; ++group) {
        const int count = targetMethod<ReadPartCount>(target, getAttachmentCount)(target, group);
        for (int index = 0; index < count; ++index) {
            const int section = count * group + index;
            const auto* list = GetFpfSecondary(&file.offsets, bytes, section);
            if (!list)
                continue;
            auto* attachment = targetMethod<ReadAttachment>(target, getAttachment)(target, group, index);
            if (!attachment)
                continue;

            if (auto* part = targetMethod<ReadPart>(target, getPart)(target, group, index)) {
                EmMatrix world = part->world;
                const int node = file.attachmentParentNodes[section];
                if (node >= 0) {
                    auto* skeleton = targetMethod<ReadSkeleton>(target, getMainSkeleton)(target);
                    EmMatrix parent = skeleton->GetNodeGlobalMatrix(node);
                    world = *PostMultiplyMatrix(&parent, &part->world);
                }
                SetAttachmentMatrix(attachment, &world);
            }
            applyPartNodes<true>(attachment->skeleton, list);
        }
    }
    return 1;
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
