#include "XG/Heap.h"
#include "XG/IkCharacter.h"
#include "XG/IkBone.h"
#include "XG/IkMath.h"
#include "Eva/Skeleton.h"
#include <cstring>

// The original record cleanup calls the shared SDK vector<int>::_Tidy body.
// Its stock v141 emission and imports are verified against that call target.
extern template void std::vector<int>::_Tidy();

namespace XG {

IkCharacter::IkCharacter() {
    m_skeleton = nullptr;
    m_max_offset = 1.0f;
    std::memset(m_bones, 0, sizeof(m_bones));
}

IkCharacter::~IkCharacter() {
    ClearBones();
    ClearAuxiliary();
}

int IkCharacter::AddBone(int slot, int kind, int root, int middle, int end, int auxiliary) {
    if (m_skeleton) {
        int count = static_cast<int>(m_skeleton->GetNodeNum());
        if (root < 0 || root >= count || middle < 0 || middle >= count || auxiliary >= count) {
            return -1;
        }
    }

    IkBone* bone;
    switch (kind) {
    case 0: {
        IkBoneLeg* leg = XG_NEW IkBoneLeg();
        leg->m_auxiliary_node = auxiliary;
        bone = leg;
        break;
    }
    case 1:
        bone = XG_NEW IkBoneArm();
        break;
    default:
        return -1;
    }
    bone->m_end_node = end;
    bone->m_middle_node = middle;
    bone->m_root_node = root;

    if (slot == -1) {
        for (slot = 0; slot < 16; ++slot) {
            if (!m_bones[slot]) {
                m_bones[slot] = bone;
                break;
            }
        }
    } else if (slot < 16) {
        if (m_bones[slot]) {
            delete m_bones[slot];
        }
        m_bones[slot] = bone;
    }
    if (slot >= 16) {
        delete bone;
        return -1;
    }
    return slot;
}

int IkCharacter::AddBone(int slot, int kind, const char* root, const char* middle,
                          const char* end, const char* auxiliary) {
    int root_index = m_skeleton->FindNodeIndex(root);
    int middle_index = m_skeleton->FindNodeIndex(middle);
    int end_index = m_skeleton->FindNodeIndex(end);
    int auxiliary_index = -1;
    if (root_index < 0 || middle_index < 0 || end_index < 0) {
        return -1;
    }
    if (kind == 0 && auxiliary) {
        auxiliary_index = m_skeleton->FindNodeIndex(auxiliary);
        if (auxiliary_index < 0) {
            return -1;
        }
    }
    return AddBone(slot, kind, root_index, middle_index, end_index, auxiliary_index);
}

float IkCharacter::vf01(void* context, const Eva::EmMatrix& matrix,
                        unsigned int mode, unsigned int mask, float elapsed) {
    mask |= mask >> 16;
    float offset = vf04(context, matrix, mode, mask);
    Eva::EmMatrix adjusted = matrix;
    adjusted.m[3][1] += offset;
    vf02(context, adjusted, mode, mask, -1.0f);
    vf03(adjusted, elapsed);
    return offset;
}

void IkCharacter::vf02(void* context, const Eva::EmMatrix& matrix,
                       unsigned int mode, unsigned int mask, float elapsed) {
    mask |= mask >> 16;
    unsigned int hit;
    for (int i = 0; i < 16; ++i, mask >>= 1) {
        IkBone* bone = m_bones[i];
        if (bone) {
            Eva::EmVector target;
            bone->vf02(context, mode, mask & 1, mask & 0x10000,
                        m_skeleton, matrix, target, &hit, elapsed);
            if ((mask & 0x10001) || bone->m_target_mode != 0) {
                bone->ApplyTarget(m_skeleton, matrix, target);
            }
        }
    }
}

void IkCharacter::vf03(const Eva::EmMatrix& matrix, float elapsed) {
    __int64 count = static_cast<int>(m_auxiliary.size());
    if (count > 0) {
        __int64 i = 0;
        do {
            Auxiliary* record = m_auxiliary[i];
            if (elapsed >= 0.0f) {
                record->weight = elapsed;
            }
            record->ApplyTarget(m_skeleton, matrix, record->target, record->weight);
            ++i;
        } while (i < count);
    }
}

void IkCharacter::ClearBones() {
    for (int i = 0; i < 16; ++i) {
        if (m_bones[i]) {
            delete m_bones[i];
        }
    }
    std::memset(m_bones, 0, sizeof(m_bones));
}

void IkCharacter::ClearAuxiliary() {
    std::vector<Auxiliary*>::iterator end = m_auxiliary.end();
    for (std::vector<Auxiliary*>::iterator it = m_auxiliary.begin(); it != end; ++it) {
        delete *it;
    }
    m_auxiliary = std::vector<Auxiliary*>();
}

float IkCharacter::vf04(void* context, const Eva::EmMatrix& matrix,
                        unsigned int mode, unsigned int mask) {
    mask |= mask >> 16;
    unsigned int hit;
    float offset = 0.0f;
    for (int i = 0; i < 16; ++i, mask >>= 1) {
        IkBone* bone = m_bones[i];
        if ((mask & 0x10000) && bone && bone->m_kind == 0) {
            Eva::EmVector local = m_skeleton->GetNodeGlobalMatrix(bone->m_end_node).Row(3);
            __m128 x = _mm_mul_ps(_mm_set1_ps(local.x), matrix.r[0]);
            __m128 y = _mm_mul_ps(_mm_set1_ps(local.y), matrix.r[1]);
            __m128 z = _mm_mul_ps(_mm_set1_ps(local.z), matrix.r[2]);
            __m128 world = _mm_add_ps(_mm_add_ps(x, y), z);
            world = _mm_add_ps(world, matrix.r[3]);
            float height = bone->vf01(context, mode, 1, 1, m_skeleton, matrix, &hit, -1.0f);
            float delta = height - _mm_cvtss_f32(_mm_shuffle_ps(world, world, 0x55));
            offset = delta < offset ? delta : offset;
        }
    }
    if (!(offset >= 0.0f)) {
        float minimum = -m_max_offset;
        return minimum > offset ? minimum : offset;
    }
    return offset;
}

IkBone* IkCharacter::GetBone(int slot) {
    if (slot >= 0 && slot < 16) return m_bones[slot];
    return nullptr;
}

void IkCharacter::InitializeHeights(const Eva::EmMatrix& matrix, float weight) {
    for (int i = 0; i < 16; ++i) {
        if (m_bones[i]) m_bones[i]->InitializeHeight(m_skeleton, matrix, weight);
    }
}

void IkCharacter::SetTargetMode(int slot, int mode) {
    if (slot >= 0 && slot < 16) {
        IkBone* bone = m_bones[slot];
        if (bone) bone->m_target_mode = mode;
    }
}

static inline Eva::EmVector RotateVector(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

static inline float Dot3(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline float Clamp(float value, float limit) {
    if (value < -limit) return -limit;
    return value < limit ? value : limit;
}

int IkCharacter::Auxiliary::ApplyTarget(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix,
                                        const Eva::EmVector& target, float weight) {
    if (node < 0 || !(weight > 0.0f)) return 0;
    const int count = static_cast<int>(nodes.size());
    if (count == 0) return 0;

    const Eva::EmMatrix world = PostMultiplied(skeleton->GetNodeGlobalMatrix(node), matrix);
    Eva::EmVector forward;
    Eva::EmVector direction;
    if (side_limit < 0.0f) {
        forward = RotateVector(axis, world);
        direction = target - world.Row(3);
    } else {
        // The direction in the space of the node: its parts along the two other
        // axes are limited by the sines of the angles, the rest goes along the axis.
        const Eva::EmMatrix inverse = Inverse(world);
        forward = RotateVector(axis, world);
        Eva::EmVector local = RotateVector(target, inverse);
        local.v = _mm_add_ps(local.v, inverse.r[3]);
        Normalize(local);
        const float to_side = Clamp(Dot3(local, side), sinf(side_limit));
        const float to_up = Clamp(Dot3(local, up), sinf(up_limit));
        Eva::EmVector limited = Scale(side, to_side) + Scale(up, to_up);
        const float rest = 1.0f - LengthSquared(limited);
        limited = limited + Scale(axis, sqrtf(rest > 0.0f ? rest : 0.0f));
        direction = RotateVector(limited, world);
    }
    Normalize(forward);
    Normalize(direction);
    Eva::EmVector half = forward + direction;
    Normalize(half);
    Eva::EmQuat turn = HalfWayRotation(forward, half);
    if (count > 1 || weight != 1.0f) {
        const Eva::EmQuat& identity = Eva::EmMathConst::qIdentity;
        turn.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(weight / count), _mm_sub_ps(turn.v, identity.v)), identity.v);
        Normalize(turn);
    }
    Eva::EmMatrix rotation;
    Game::Battle::MatrixFromQuat(&rotation, &turn);
    const Eva::EmMatrix inverse = Inverse(matrix);

    int index = nodes[0];
    Eva::EmMatrix global = skeleton->GetNodeGlobalMatrix(index);
    for (int i = 0; i < count; ++i) {
        const int next = i < count - 1 ? nodes[i + 1] : -1;
        // Turned around its own place.
        Eva::EmMatrix turned = PostMultiplied(global, matrix);
        const Eva::EmVector place = turned.Row(3);
        turned.Row(3) = Eva::EmMathConst::vW;
        turned = Multiply(turned, rotation);
        turned.Row(3) = place;
        SetNodeMatrix(skeleton, index, Multiply(turned, inverse), next, &global);
        index = next;
    }
    return 1;
}

void IkCharacter::Auxiliary::SetNodeMatrix(Eva::Skeleton* skeleton, int node, const Eva::EmMatrix& matrix, int skip,
                                           Eva::EmMatrix* skipped) {
    const Eva::EmMatrix copy = matrix;
    skeleton->GetNodeGlobalMatrices()[node] = copy;
    const Eva::Node* nodes = skeleton->GetNodes();
    // The children of a node have higher numbers; the end of the list has not.
    for (int child = nodes[node].child; child > node; child = nodes[child].sibling) {
        const __int64 index = child;
        if (child != skip) {
            const Eva::Transform& transform = skeleton->GetNodeLocalTransforms()[index];
            Eva::EmMatrix local;
            Game::Battle::MatrixFromQuat(&local, reinterpret_cast<const Eva::EmQuat*>(&transform.rotate));
            ScaleAxes(local, transform.scale.x, transform.scale.y, transform.scale.z);
            local.Row(3) = transform.translate;
            local = PostMultiplied(local, matrix);
            SetNodeMatrix(skeleton, child, local, skip, nullptr);
        } else if (skipped != nullptr && child >= 0) {
            const Eva::Transform& transform = skeleton->GetNodeLocalTransforms()[index];
            Game::Battle::MatrixFromQuat(skipped, reinterpret_cast<const Eva::EmQuat*>(&transform.rotate));
            ScaleAxes(*skipped, transform.scale.x, transform.scale.y, transform.scale.z);
            skipped->Row(3) = transform.translate;
            *skipped = PostMultiplied(*skipped, matrix);
        }
    }
}

}  // namespace XG
