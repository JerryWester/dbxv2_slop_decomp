#include <cmath>
#include <cstring>

#include "Eva/EmCamera.h"
#include "Game/Vfx/Manager.h"
#include "Game/Vfx/VfxUtil.h"
#include "XG/Heap.h"

// The game keeps the allocation as a function of its own.
namespace std {
extern template char* allocator<char>::allocate(size_t);  // 0x14003de60
}  // namespace std

namespace XG {
namespace Game {
namespace Vfx {

int FindOwnerBone(IVfxOwner* owner, const char* name, int* bone, int* a, int* b) {
    if (!owner || !name) return 0;
    *bone = owner->vf00(const_cast<char*>(name));
    if (*bone < 0 && std::strcmp(name, "b_C_Hand") == 0) {
        *a = owner->vf00(const_cast<char*>("b_L_Hand"));
        *b = owner->vf00(const_cast<char*>("b_R_Hand"));
        if (*a < 0 || *b < 0) {
            *a = owner->vf00(const_cast<char*>("b_L_Arm2"));
            *b = owner->vf00(const_cast<char*>("b_R_Arm2"));
        }
        return 1;
    }
    std::string other(name);
    if (*bone < 0 && !other.empty()) {
        // The root bone of some models is a "b_" bone.
        if (other.rfind("g_", 0) == 0) {
            other.replace(0, 2, "b_");
            *bone = owner->vf00(const_cast<char*>(other.c_str()));
        }
    }
    return 0;
}

int PlaceBeforeCamera(Eva::EmVector* position) {
    Manager* manager = Manager::GetInstancePtr();
    if (!manager) return 0;
    const Eva::EmCamera* camera = manager->GetCamera();
    if (!camera) return 0;
    Eva::EmVector ahead = camera->GetInterest() - camera->GetPosition();
    const float length = std::sqrt(ahead.x * ahead.x + ahead.y * ahead.y + ahead.z * ahead.z);
    if (length != 0.0f) ahead.v = _mm_mul_ps(ahead.v, _mm_set1_ps(1.0f / length));
    *position = camera->GetPosition() + ahead;
    return 1;
}

int GetOwnerBonePosition(Eva::EmVector* position, IVfxOwner* owner, int bone, int a, int b, int between) {
    if (!owner) return 0;
    Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
    Eva::EmVector place;
    if (bone < 0) {
        if (between) {
            Eva::EmMatrix first = Eva::EmMathConst::mIdentity;
            Eva::EmMatrix second = Eva::EmMathConst::mIdentity;
            owner->vf02(&first, a);
            owner->vf02(&second, b);
            place = (first.Row(3) + second.Row(3)) / Eva::EmVector(2.0f, 2.0f, 2.0f, 2.0f);
        } else {
            owner->GetMatrix(matrix);
            place = matrix.Row(3);
        }
    } else {
        owner->vf02(&matrix, bone);
        place = matrix.Row(3);
    }
    *position = place;
    return 1;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
