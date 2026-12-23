// The calls of HeapAlloc sit in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "Eva/Skeleton.h"
#include "Game/Common/CharaAttachPhysics.h"
#include "Game/Common/ScdFile.h"
#include "XG/HeapManager.h"
#include "XG/SecondaryAction.h"
#include "XG/SecondaryBody.h"
#include "XG/SecondaryConstraint.h"

namespace XG {

using Eva::EmMathConst;
using Eva::EmVector;

// 0x1403093f0, the kind of motion of SecondaryBodyParam for the one in a file of
// version 1: 4 gives 1, 5 gives 0, all others 2. Not in this file: the readers
// load again what a visible function would let them keep.
int GetMotionOfFile(int motion);

namespace Game {
namespace Common {
namespace {

// Turns big-endian words around.
inline void SwapWords(unsigned int* words, int num) {
    for (; num > 0; --num, ++words) {
        const unsigned int word = *words;
        *words = (word << 24) | ((word & 0xff00) << 8) | ((word >> 8) & 0xff00) | (word >> 24);
    }
}

inline const char* GetName(const ScdChunk* chunk, unsigned int offset) {
    return reinterpret_cast<const char*>(chunk) + offset;
}

inline bool operator!=(const EmVector& a, const EmVector& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

inline EmVector Cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
inline EmVector ToVector(const float* v) { return EmVector(v[0], v[1], v[2], 0.0f); }

inline void Store(float* out, const EmVector& v) {
    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
}

inline SecondaryBody* FindBody(std::list<SecondaryBody*>& bodies, int node) {
    for (std::list<SecondaryBody*>::iterator it = bodies.begin(); it != bodies.end(); ++it) {
        if ((*it)->m_kind == node) return *it;
        if ((*it)->m_kind > node) break;
    }
    return nullptr;
}

}  // namespace

inline SecondaryAction* CharaAttachPhysics::AddAction(int node_a, int node_b, const SecondaryActionParam* param,
                                                      int deferred) {
    SecondaryBody* body_a = FindBody(m_bodies, node_a);
    if (!body_a) return nullptr;
    SecondaryBody* body_b = FindBody(m_bodies, node_b);
    if (!body_b) return nullptr;
    SecondaryAction* action = new (nullptr, -1, nullptr)
        SecondaryAction(static_cast<MapPhysicsWorld*>(m_unk0), body_a, body_b, param, deferred);
    m_actions.push_back(action);
    return action;
}

// "ACT0"
int CharaAttachPhysics::ReadForce0(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdForce data = *static_cast<const ScdForce*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    int nodes[2];
    for (int i = 0; i < 2; ++i) {
        if (static_cast<const ScdForce*>(chunk)->name[i] == 0) {
            nodes[i] = -1;
            continue;
        }
        const char* name = GetName(chunk, data.name[i]);
        int node = 0;
        for (; node < node_num; ++node) {
            if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
        }
        if (node == node_num) return 0;
        nodes[i] = node;
    }

    SecondaryActionParam param;
    param.kind = data.kind;
    if (param.kind != 0) return 0;
    if (nodes[0] == -1 || nodes[1] == -1) return 0;
    for (int i = 0; i < 7; ++i) param.unknown04[i] = data.unknown14[i] * m_scale;
    param.unknown20 = data.unknown30;
    param.unknown24 = data.unknown34;
    param.unknown28 = data.flags & 1;
    param.unknown2c = data.flags & 2;
    return AddAction(nodes[0], nodes[1], &param, deferred) != nullptr;
}

// "BDY0", version 1
int CharaAttachPhysics::ReadBody1_0(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody1_0 data = *static_cast<const ScdBody1_0*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = 0.05f;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = GetMotionOfFile(data.motion);
    param.unknown04 = param.motion ? 3 : 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    param.unknown10[0] = data.friction;
    param.unknown10[1] = data.friction;
    param.unknown10[2] = data.restitution;
    param.unknown10[3] = data.damping;
    param.unknown20 = data.turn_damping;
    param.unknown2c[0] = data.gravity_factor;
    param.unknown2c[1] = 1.0f;
    param.unknown2c[2] = 0.0f;
    param.unknown2c[3] = 0.0f;
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = axis != EmMathConst::vZero;
        body->SetLimitsDegrees(-180.0f, 180.0f);
    }
    return body != nullptr;
}

// "BDY1", version 1
int CharaAttachPhysics::ReadBody1_1(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody1_1 data = *static_cast<const ScdBody1_1*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = 0.05f;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = GetMotionOfFile(data.motion);
    param.unknown04 = param.motion ? 3 : 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    param.unknown10[0] = data.friction;
    param.unknown10[1] = data.friction;
    param.unknown10[2] = data.restitution;
    param.unknown10[3] = data.damping;
    param.unknown20 = data.turn_damping;
    param.unknown2c[0] = data.gravity_factor;
    param.unknown2c[1] = 1.0f;
    param.unknown2c[2] = data.unknown74;
    param.unknown2c[3] = 0.0f;
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = axis != EmMathConst::vZero;
        body->SetLimitsDegrees(-180.0f, 180.0f);
    }
    return body != nullptr;
}

// "BDY2", version 1
int CharaAttachPhysics::ReadBody1_2(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody1_2 data = *static_cast<const ScdBody1_2*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = 0.05f;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = GetMotionOfFile(data.motion);
    param.unknown04 = param.motion ? 3 : 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    param.unknown10[0] = data.friction;
    param.unknown10[1] = data.friction;
    param.unknown10[2] = data.restitution;
    param.unknown10[3] = data.damping;
    param.unknown20 = data.turn_damping;
    param.unknown2c[0] = data.gravity_factor;
    param.unknown2c[1] = 1.0f;
    param.unknown2c[2] = data.unknown78;
    param.unknown2c[3] = 0.0f;
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        body->m_unknown184 = data.flags & SCD_BODY_UNKNOWN4;
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = data.flags & SCD_BODY_UNKNOWN3;
        body->SetLimitsDegrees(-180.0f, 180.0f);
    }
    return body != nullptr;
}

// "BDY3", version 1
int CharaAttachPhysics::ReadBody1_3(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody1_3 data = *static_cast<const ScdBody1_3*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = 0.05f;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = GetMotionOfFile(data.motion);
    param.unknown04 = param.motion ? 3 : 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    param.unknown10[0] = data.friction;
    param.unknown10[1] = data.friction;
    param.unknown10[2] = data.restitution;
    param.unknown10[3] = data.damping;
    param.unknown20 = data.turn_damping;
    param.unknown2c[0] = data.gravity_factor;
    param.unknown2c[1] = 1.0f;
    param.unknown2c[2] = data.unknown80;
    param.unknown2c[3] = 0.0f;
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        body->m_unknown184 = data.flags & SCD_BODY_UNKNOWN4;
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = data.flags & SCD_BODY_UNKNOWN3;
        body->SetLimitsDegrees(data.min_angle, data.max_angle);
    }
    return body != nullptr;
}

// "BDY4", version 1
int CharaAttachPhysics::ReadBody1_4(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody1_4 data = *static_cast<const ScdBody1_4*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = data.shape.radius;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = GetMotionOfFile(data.motion);
    param.unknown04 = param.motion ? 3 : 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    param.unknown10[0] = data.friction;
    param.unknown10[1] = data.friction;
    param.unknown10[2] = data.restitution;
    param.unknown10[3] = data.damping;
    param.unknown20 = data.turn_damping;
    param.unknown2c[0] = data.gravity_factor;
    param.unknown2c[1] = 1.0f;
    param.unknown2c[2] = data.unknown84;
    param.unknown2c[3] = data.unknown88;
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        body->m_unknown184 = data.flags & SCD_BODY_UNKNOWN4;
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = data.flags & SCD_BODY_UNKNOWN3;
        body->SetLimitsDegrees(data.min_angle, data.max_angle);
    }
    return body != nullptr;
}

// "BDY5", version 1
int CharaAttachPhysics::ReadBody1_5(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody1_5 data = *static_cast<const ScdBody1_5*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = data.shape.radius;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = GetMotionOfFile(data.motion);
    param.unknown04 = param.motion ? 3 : 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    param.unknown10[0] = data.friction;
    param.unknown10[1] = data.friction;
    param.unknown10[2] = data.restitution;
    param.unknown10[3] = data.damping;
    param.unknown20 = data.turn_damping;
    param.unknown2c[0] = data.gravity_factor;
    param.unknown2c[1] = 1.0f;
    param.unknown2c[2] = data.unknown90;
    param.unknown2c[3] = data.unknown94;
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        body->m_unknown184 = data.flags & SCD_BODY_UNKNOWN4;
        const EmVector center(data.center[0], data.center[1], data.center[2], 0.0f);
        body->SetCenter(&center);
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = data.flags & SCD_BODY_UNKNOWN3;
        body->SetLimitsDegrees(data.min_angle, data.max_angle);
    }
    return body != nullptr;
}

// "SCR0"
int CharaAttachPhysics::ReadJoint0(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdJoint0 data = *static_cast<const ScdJoint0*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    int nodes[2];
    for (int i = 0; i < 2; ++i) {
        const char* name = GetName(chunk, data.name[i]);
        int node = 0;
        for (; node < node_num; ++node) {
            if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
        }
        if (node == node_num) return 0;
        nodes[i] = node;
    }

    SecondaryConstraintParam param;
    param.kind = data.kind;
    for (int i = 0; i < 6; ++i) param.pivot[0][i] = data.pivot[0][i] * m_scale;
    param.unknown1c = data.unknown2c;
    param.limit = data.limit;
    switch (data.kind) {
        case 0:
            break;
        case 1:
            param.numbers[0] = data.numbers[0];
            break;
        case 2:
            for (int i = 0; i < 6; ++i) param.numbers[i] = data.numbers[i];
            break;
        case 3:
            for (int i = 0; i < 6; ++i) param.axis[0][i] = data.axis[0][i];
            for (int i = 0; i < 2; ++i) {
                // The second axis without its part along the first.
                const EmVector axis = ToVector(data.axis[i]);
                const EmVector second = ToVector(data.second_axis[i]);
                Store(param.second_axis[i], Cross(Cross(axis, second), axis));
            }
            param.unknown54[0] = data.unknown64;
            param.unknown54[1] = data.unknown68;
            param.unknown54[2] = 0.0f;
            param.unknown54[3] = 0.15f;
            param.kind3.unknown64 = 0;
            break;
        case 6:
            for (int i = 0; i < 6; ++i) param.axis[0][i] = data.axis[0][i];
            for (int i = 0; i < 2; ++i) {
                // The second axis without its part along the first.
                const EmVector axis = ToVector(data.axis[i]);
                const EmVector second = ToVector(data.second_axis[i]);
                Store(param.second_axis[i], Cross(Cross(axis, second), axis));
            }
            param.unknown54[0] = data.unknown64;
            param.unknown54[1] = data.unknown68;
            param.unknown54[2] = 0.0f;
            param.unknown54[3] = 0.15f;
            param.kind6.unknown64[0] = data.unknown6c;
            param.kind6.unknown64[1] = data.unknown70;
            param.kind6.unknown64[2] = data.unknown74;
            param.kind6.unknown70 = 0;
            param.kind6.unknown74 = 0;
            break;
        default:
            return 0;
    }
    return AddConstraint(nodes[0], nodes[1], &param, deferred) != nullptr;
}

// "SCR1"
int CharaAttachPhysics::ReadJoint1(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdJoint1 data = *static_cast<const ScdJoint1*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    int nodes[2];
    for (int i = 0; i < 2; ++i) {
        const char* name = GetName(chunk, data.name[i]);
        int node = 0;
        for (; node < node_num; ++node) {
            if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
        }
        if (node == node_num) return 0;
        nodes[i] = node;
    }

    SecondaryConstraintParam param;
    param.kind = data.kind;
    for (int i = 0; i < 6; ++i) param.pivot[0][i] = data.pivot[0][i] * m_scale;
    param.unknown1c = data.unknown2c;
    param.limit = data.limit;
    switch (data.kind) {
        case 0:
            break;
        case 1:
            param.numbers[0] = data.numbers[0];
            break;
        case 2:
            for (int i = 0; i < 6; ++i) param.numbers[i] = data.numbers[i];
            break;
        case 3:
            for (int i = 0; i < 6; ++i) param.axis[0][i] = data.axis[0][i];
            for (int i = 0; i < 2; ++i) {
                // The second axis without its part along the first.
                const EmVector axis = ToVector(data.axis[i]);
                const EmVector second = ToVector(data.second_axis[i]);
                Store(param.second_axis[i], Cross(Cross(axis, second), axis));
            }
            for (int i = 0; i < 4; ++i) param.unknown54[i] = data.unknown64[i];
            param.kind3.unknown64 = 0;
            break;
        case 6:
            for (int i = 0; i < 6; ++i) param.axis[0][i] = data.axis[0][i];
            for (int i = 0; i < 2; ++i) {
                // The second axis without its part along the first.
                const EmVector axis = ToVector(data.axis[i]);
                const EmVector second = ToVector(data.second_axis[i]);
                Store(param.second_axis[i], Cross(Cross(axis, second), axis));
            }
            param.unknown54[0] = data.unknown64[0];
            param.unknown54[1] = data.unknown64[1];
            param.unknown54[2] = data.unknown64[2];
            param.unknown54[3] = data.unknown64[3];
            param.kind6.unknown64[0] = data.unknown74;
            param.kind6.unknown64[1] = data.unknown78;
            param.kind6.unknown64[2] = data.unknown7c;
            param.kind6.unknown70 = data.unknown80;
            param.kind6.unknown74 = 0;
            break;
        default:
            return 0;
    }
    return AddConstraint(nodes[0], nodes[1], &param, deferred) != nullptr;
}

// "SCR2"
int CharaAttachPhysics::ReadJoint2(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdJoint2 data = *static_cast<const ScdJoint2*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    int nodes[2];
    for (int i = 0; i < 2; ++i) {
        const char* name = GetName(chunk, data.name[i]);
        int node = 0;
        for (; node < node_num; ++node) {
            if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
        }
        if (node == node_num) return 0;
        nodes[i] = node;
    }

    SecondaryConstraintParam param;
    param.kind = data.kind;
    for (int i = 0; i < 6; ++i) param.pivot[0][i] = data.pivot[0][i] * m_scale;
    param.unknown1c = data.unknown2c;
    param.limit = data.limit;
    switch (data.kind) {
        case 0:
            break;
        case 1:
            param.numbers[0] = data.numbers[0];
            break;
        case 2:
            for (int i = 0; i < 6; ++i) param.numbers[i] = data.numbers[i];
            break;
        case 3:
            for (int i = 0; i < 6; ++i) param.axis[0][i] = data.axis[0][i];
            for (int i = 0; i < 2; ++i) {
                // The second axis without its part along the first.
                const EmVector axis = ToVector(data.axis[i]);
                const EmVector second = ToVector(data.second_axis[i]);
                Store(param.second_axis[i], Cross(Cross(axis, second), axis));
            }
            for (int i = 0; i < 4; ++i) param.unknown54[i] = data.unknown64[i];
            param.kind3.unknown64 = data.unknown84;
            for (int i = 0; i < 4; ++i) param.kind3.unknown68[i] = data.unknown88[i];
            break;
        case 6:
            for (int i = 0; i < 6; ++i) param.axis[0][i] = data.axis[0][i];
            for (int i = 0; i < 2; ++i) {
                // The second axis without its part along the first.
                const EmVector axis = ToVector(data.axis[i]);
                const EmVector second = ToVector(data.second_axis[i]);
                Store(param.second_axis[i], Cross(Cross(axis, second), axis));
            }
            param.unknown54[0] = data.unknown64[0];
            param.unknown54[1] = data.unknown64[1];
            param.unknown54[2] = data.unknown64[2];
            param.unknown54[3] = data.unknown64[3];
            param.kind6.unknown64[0] = data.unknown74;
            param.kind6.unknown64[1] = data.unknown78;
            param.kind6.unknown64[2] = data.unknown7c;
            param.kind6.unknown70 = data.unknown80;
            param.kind6.unknown74 = data.unknown84;
            for (int i = 0; i < 4; ++i) param.kind6.unknown78[i] = data.unknown88[i];
            param.kind6.unknown88 = data.unknown98;
            param.kind6.unknown8c = data.unknown9c;
            break;
        default:
            return 0;
    }
    return AddConstraint(nodes[0], nodes[1], &param, deferred) != nullptr;
}

// "BDY0", other versions
int CharaAttachPhysics::ReadBody0(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody data = *static_cast<const ScdBody*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = data.shape.radius;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = data.motion;
    param.unknown04 = 0;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    for (int i = 0; i < 4; ++i) param.unknown10[i] = data.unknown7c[i];
    param.unknown20 = data.turn_damping;
    for (int i = 0; i < 4; ++i) param.unknown2c[i] = data.unknown90[i];
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        body->m_unknown184 = data.flags & SCD_BODY_UNKNOWN4;
        const EmVector center(data.center[0], data.center[1], data.center[2], 0.0f);
        body->SetCenter(&center);
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = data.flags & SCD_BODY_UNKNOWN3;
        body->SetLimitsDegrees(data.min_angle, data.max_angle);
    }
    return body != nullptr;
}

// "BDY1", other versions
int CharaAttachPhysics::ReadBody1(const ScdChunk* chunk, int swap, int deferred) {
    const int node_num = m_skeleton->GetNodeNum();
    ScdBody data = *static_cast<const ScdBody*>(chunk);
    if (swap) {
        SwapWords(&data.size, sizeof(data) / 4 - 1);
    }
    const char* name = GetName(chunk, data.name);
    int node = 0;
    for (; node < node_num; ++node) {
        if (strcmp(m_skeleton->GetNodeName(node), name) == 0) break;
    }
    if (node == node_num) return 0;

    SecondaryBodyShape shape;
    shape.kind = data.shape.kind;
    shape.radius = data.shape.radius;
    switch (data.shape.kind) {
        case 1:
            for (int i = 0; i < 3; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        case 2:
            shape.size[0] = m_scale * data.shape.size[0];
            break;
        case 3:
        case 4:
            for (int i = 0; i < 7; ++i) shape.size[i] = m_scale * data.shape.size[i];
            break;
        default:
            return 0;
    }
    for (int i = 0; i < 3; ++i) shape.offset[i] = data.shape.offset[i] * m_scale;
    for (int i = 0; i < 3; ++i) shape.rotation[i] = data.shape.rotation[i];

    SecondaryBodyParam param;
    param.motion = data.motion;
    param.unknown04 = data.quality;
    param.unknown08 = data.filter;
    param.mass = data.mass * m_scale * m_scale * m_scale;
    for (int i = 0; i < 4; ++i) param.unknown10[i] = data.unknown7c[i];
    param.unknown20 = data.turn_damping;
    for (int i = 0; i < 4; ++i) param.unknown2c[i] = data.unknown90[i];
    for (int i = 0; i < 3; ++i) param.unknown3c[i] = m_scale * data.center_offset[i];
    param.unknown48 = data.inertia_factor_x;
    param.unknown4c = data.inertia_factor_y;
    param.unknown50 = data.inertia_factor_z;

    SecondaryBody* body = AddBody(node, &shape, &param, deferred);
    if (body) {
        body->m_unknown184 = data.flags & SCD_BODY_UNKNOWN4;
        const EmVector center(data.center[0], data.center[1], data.center[2], 0.0f);
        body->SetCenter(&center);
        const EmVector axis(data.axis[0], data.axis[1], data.axis[2], 0.0f);
        body->SetAxis(&axis);
        body->m_unknown1a0 = data.flags & SCD_BODY_UNKNOWN3;
        body->SetLimitsDegrees(data.min_angle, data.max_angle);
    }
    return body != nullptr;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
