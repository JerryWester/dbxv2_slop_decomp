// The calls of HeapAlloc sit in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "Game/Common/CharaAttachPhysics.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "Eva/Skeleton.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/ScdFile.h"
#include "XG/HeapManager.h"
#include "XG/SecondaryAction.h"
#include "XG/SecondaryBody.h"
#include "XG/SecondaryConstraint.h"

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmQuat;
using Eva::EmVector;

namespace Game {
namespace Battle {
void InvertMatrix(EmMatrix* out, const EmMatrix* matrix);  // 0x140096320
void MatrixFromQuat(EmMatrix* matrix, const EmQuat* quat);  // 0x140096e50
void QuatFromTwoVectors(EmQuat* quat, const EmVector* from, const EmVector* to);  // 0x140096fa0
void GetEulerAngles(const EmQuat* rotation, float* x, float* y, float* z);  // 0x1400afb10
}

namespace Common {

namespace {

typedef std::list<SecondaryBody*> BodyList;

inline SecondaryBody* FindBody(BodyList& bodies, int node) {
    for (BodyList::iterator it = bodies.begin(); it != bodies.end(); ++it) {
        if ((*it)->m_kind == node) return *it;
        if ((*it)->m_kind > node) break;
    }
    return nullptr;
}

inline float ReadFloat(const void* data, int swap) {
    if (swap) {
        const unsigned int bits = _byteswap_ulong(*static_cast<const unsigned int*>(data));
        return *reinterpret_cast<const float*>(&bits);
    }
    return *static_cast<const float*>(data);
}
inline unsigned int ReadSize(unsigned int size, int swap) { return swap ? _byteswap_ulong(size) : size; }

inline void Scale(EmMatrix* matrix, float scale) {
    const __m128 factor = _mm_set1_ps(scale);
    matrix->r[0] = _mm_mul_ps(matrix->r[0], factor);
    matrix->r[1] = _mm_mul_ps(matrix->r[1], factor);
    matrix->r[2] = _mm_mul_ps(matrix->r[2], factor);
}
inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix copy = a;
    return *Battle::PostMultiplyMatrix(&copy, &b);
}
inline __m128 MultiplyRow(__m128 row, const EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.m128_f32[0]), m.r[0]),
                                 _mm_mul_ps(_mm_set1_ps(row.m128_f32[1]), m.r[1])),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.m128_f32[2]), m.r[2]),
                                 _mm_mul_ps(_mm_set1_ps(row.m128_f32[3]), m.r[3])));
}
// The same product written out: the body of the exact mulMatrix of render_pass
// CommonSceneShadow on a copy of the left matrix. The game has both forms.
__forceinline EmMatrix MultiplyRows(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix result = a;
    const __m128 r0 = b.r[0];
    const __m128 r1 = b.r[1];
    const __m128 r2 = b.r[2];
    const __m128 r3 = b.r[3];
    for (int i = 0; i < 4; ++i) {
        const __m128 x = _mm_set1_ps(result.m[i][0]);
        const __m128 y = _mm_set1_ps(result.m[i][1]);
        const __m128 z = _mm_set1_ps(result.m[i][2]);
        const __m128 w = _mm_set1_ps(result.m[i][3]);
        result.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(w, r3), _mm_mul_ps(z, r2)),
                                 _mm_add_ps(_mm_mul_ps(y, r1), _mm_mul_ps(x, r0)));
    }
    return result;
}

inline EmVector Multiply(const EmVector& v, float factor) {
    EmVector result;
    result.v = _mm_mul_ps(v.v, _mm_set1_ps(factor));
    return result;
}
inline EmVector Divide(const EmVector& v, float factor) {
    EmVector result;
    result.v = _mm_div_ps(v.v, _mm_set1_ps(factor));
    return result;
}
inline void Scale(EmMatrix* matrix, float x, float y, float z) {
    matrix->r[0] = _mm_mul_ps(matrix->r[0], _mm_set1_ps(x));
    matrix->r[1] = _mm_mul_ps(matrix->r[1], _mm_set1_ps(y));
    matrix->r[2] = _mm_mul_ps(matrix->r[2], _mm_set1_ps(z));
}
inline void SetTransform(EmMatrix* matrix, const Eva::Transform& transform) {
    Battle::MatrixFromQuat(matrix, reinterpret_cast<const EmQuat*>(&transform.rotate));
    Scale(matrix, transform.scale.x, transform.scale.y, transform.scale.z);
    matrix->Row(3) = transform.translate;
}
inline float GetLength(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float Dot(const EmVector& a, const EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline void Normalize(EmVector& v) {
    const float length = GetLength(v);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}
inline EmVector Cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
inline __m128 Lerp(__m128 a, __m128 b, float rate) {
    return _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(rate)), a);
}
inline EmQuat Invert(const EmQuat& q) {
    const float square = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (square == 0.0f) return EmMathConst::qIdentity;
    EmQuat result;
    result.v = _mm_div_ps(_mm_setr_ps(-q.x, -q.y, -q.z, q.w), _mm_set1_ps(square));
    return result;
}
inline EmQuat Multiply(const EmQuat& a, const EmQuat& b) {
    EmQuat result;
    result.v = _mm_setr_ps(a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z,
                           a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z);
    return result;
}
inline EmQuat Normalize(const EmQuat& q) {
    const float square = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (square == 0.0f) return EmMathConst::qIdentity;
    EmQuat result;
    result.v = _mm_div_ps(q.v, _mm_set1_ps(sqrtf(square)));
    return result;
}
// Turns a direction.
inline EmVector TransformDirection(const EmVector& v, const EmMatrix& m) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                          _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return result;
}
// The inverse of a matrix without scale, in the form of InverseRigid of Eva/EmMatrixMath.h.
__forceinline EmMatrix InvertRigid(const EmMatrix& m) {
    EmMatrix result;
    const float m00 = m.m[0][0], m01 = m.m[1][0], m02 = m.m[2][0], m03 = m.m[0][3];
    const float m10 = m.m[0][1], m11 = m.m[1][1], m12 = m.m[2][1], m13 = m.m[1][3];
    const float m20 = m.m[0][2], m21 = m.m[1][2], m22 = m.m[2][2], m23 = m.m[2][3];
    const float m30 = m.m[3][0], m31 = m.m[3][1], m32 = m.m[3][2], m33 = m.m[3][3];
    result.m[0][0] = m00;
    result.m[0][1] = m01;
    result.m[0][2] = m02;
    result.m[0][3] = m03;
    result.m[1][0] = m10;
    result.m[1][1] = m11;
    result.m[1][2] = m12;
    result.m[1][3] = m13;
    result.m[2][0] = m20;
    result.m[2][1] = m21;
    result.m[2][2] = m22;
    result.m[2][3] = m23;
    result.m[3][0] = m30;
    result.m[3][1] = m31;
    result.m[3][2] = m32;
    result.m[3][3] = m33;
    const EmVector t = result.Row(3);
    const float x = -(t.x * result.m[0][0] + t.y * result.m[1][0] + t.z * result.m[2][0]);
    const float y = -(t.x * result.m[0][1] + t.y * result.m[1][1] + t.z * result.m[2][1]);
    const float z = -(t.x * result.m[0][2] + t.y * result.m[1][2] + t.z * result.m[2][2]);
    result.m[3][0] = x;
    result.m[3][1] = y;
    result.m[3][2] = z;
    return result;
}
// Places a turned body so that its center comes to `place`.
inline void PlaceCenter(EmMatrix* matrix, const EmVector& center, const EmVector& place) {
    matrix->Row(3) = place - TransformDirection(center, *matrix);
    matrix->m[3][3] = 1.0f;
}
inline bool IsZero(const EmVector& v) {
    const EmVector& zero = EmMathConst::vZero;
    return v.x == zero.x && v.y == zero.y && v.z == zero.z && 0.0f == zero.w;
}

}  // namespace

// Between two matrices; the axes of the result are at right angles again.
void BlendMatrix(EmMatrix* out, const EmMatrix* a, const EmMatrix* b, float rate) {
    out->r[0] = Lerp(a->r[0], b->r[0], rate);
    out->r[1] = Lerp(a->r[1], b->r[1], rate);
    Normalize(out->Row(0));
    out->r[2] = Cross(out->Row(0), out->Row(1)).v;
    out->r[1] = Cross(out->Row(2), out->Row(0)).v;
    Normalize(out->Row(1));
    Normalize(out->Row(2));
    out->r[3] = Lerp(a->r[3], b->r[3], rate);
}

CharaAttachPhysics::CharaAttachPhysics(CharaWorld778* world, Eva::Skeleton* skeleton, int body_num, int constraint_num,
                                       int action_num)
    : CharaPartModel{world, skeleton},
      m_matrix(EmMathConst::mIdentity),
      m_scale(1.0f),
      m_inverse_scale(1.0f),
      m_last_position(EmMathConst::vZero),
      m_last_rotation(EmMathConst::qIdentity),
      m_last_velocity(EmMathConst::vZero),
      m_last_turn(EmMathConst::qIdentity),
      m_last_matrix(EmMathConst::mIdentity),
      m_max_drag_speed(10.0f),
      m_inertia(0.0f),
      m_carry(0),
      m_rate_changed(1),
      m_rate110(0.0f),
      m_rate114(0.0f),
      m_bodies(body_num),
      m_constraints(constraint_num),
      m_actions(action_num) {}

CharaAttachPhysics::~CharaAttachPhysics() {
    ClearActions(0);
    ClearConstraints(0);
    ClearBodies(0);
}

SecondaryBody* CharaAttachPhysics::AddBody(int node, const void* shape, const void* param, int deferred) {
    if (node >= static_cast<int>(m_skeleton->GetNodeNum())) return nullptr;
    SecondaryBody* body = nullptr;
    BodyList::iterator it = m_bodies.begin();
    for (; it != m_bodies.end(); ++it) {
        if ((*it)->m_kind > node) break;
        if ((*it)->m_kind == node) {
            body = *it;
            break;
        }
    }
    const EmMatrix global = m_skeleton->GetNodeGlobalMatrices()[node];
    EmMatrix world = Multiply(global, m_matrix);
    Scale(&world, m_inverse_scale);
    if (!body) {
        body = new (nullptr, -1, nullptr)
            SecondaryBody(static_cast<MapPhysicsWorld*>(m_unk0), node, &world, shape, param, deferred);
        EmMatrix relative = global;
        const int parent = m_skeleton->GetNodes()[node].parent;
        if (parent != -1) {
            EmMatrix inverse;
            Battle::InvertMatrix(&inverse, &m_skeleton->GetNodeGlobalMatrices()[parent]);
            relative = MultiplyRows(global, inverse);
        }
        body->m_center_matrix = relative;
        body->SetCenter(&body->m_center);
        body->m_unknown090 = relative;
        m_bodies.insert(it, body);
    } else {
        body->Create(&world, shape, param, deferred);
    }
    return body;
}

SecondaryConstraint* CharaAttachPhysics::AddConstraint(int node_a, int node_b, const SecondaryConstraintParam* param,
                                                       int deferred) {
    SecondaryBody* body_a = FindBody(m_bodies, node_a);
    if (!body_a) return nullptr;
    SecondaryBody* body_b = FindBody(m_bodies, node_b);
    if (!body_b) return nullptr;
    SecondaryConstraint* constraint = new (nullptr, -1, nullptr)
        SecondaryConstraint(static_cast<MapPhysicsWorld*>(m_unk0), body_a, body_b, param, deferred);
    m_constraints.push_back(constraint);
    return constraint;
}

void CharaAttachPhysics::Start(int deferred) {
    for (SecondaryBody* body : m_bodies) body->Add(deferred);
    for (SecondaryConstraint* constraint : m_constraints) constraint->Enable(deferred);
    for (SecondaryAction* action : m_actions) action->Add(deferred);
}

CharaPartBody* CharaAttachPhysics::GetBody(int index) {
    if (index >= GetBodyNum()) return nullptr;
    BodyList::iterator it = m_bodies.begin();
    std::advance(it, index);
    return reinterpret_cast<CharaPartBody*>(*it);
}

void CharaAttachPhysics::GetWorldMatrix(EmMatrix* out, const EmMatrix* node) const {
    *out = Multiply(*node, m_matrix);
    out->r[0] = _mm_mul_ps(out->r[0], _mm_set1_ps(m_inverse_scale));
    out->r[1] = _mm_mul_ps(out->r[1], _mm_set1_ps(m_inverse_scale));
    out->r[2] = _mm_mul_ps(out->r[2], _mm_set1_ps(m_inverse_scale));
}

int CharaAttachPhysics::Setup(const void* data, float scale, int deferred) {
    const ScdHeader* header = static_cast<const ScdHeader*>(data);
    if (strncmp(header->magic, "#SCD", 4) != 0) return 0;
    const int swap = header->swap & 1;
    const int version = header->version;
    m_max_drag_speed = 10.0f;
    m_scale = scale;
    m_inverse_scale = 1.0f / scale;
    const ScdChunk* chunk = reinterpret_cast<const ScdChunk*>(header + 1);
    for (;;) {
        switch (chunk->tag) {
            case '0DNE':
                return 1;
            case '0GFC':
                m_max_drag_speed = ReadFloat(&static_cast<const ScdConfig*>(chunk)->max_drag_speed, swap);
                m_inertia = 0.0f;
                break;
            case '1GFC':
                m_max_drag_speed = ReadFloat(&static_cast<const ScdConfig*>(chunk)->max_drag_speed, swap);
                m_inertia = ReadFloat(&static_cast<const ScdConfig*>(chunk)->inertia, swap);
                break;
            case '0YDB':
                if (version != 1) {
                    ReadBody0(chunk, swap, deferred);
                } else {
                    ReadBody1_0(chunk, swap, deferred);
                }
                break;
            case '1YDB':
                if (version != 1) {
                    ReadBody1(chunk, swap, deferred);
                } else {
                    ReadBody1_1(chunk, swap, deferred);
                }
                break;
            case '2YDB':
                if (version == 1) ReadBody1_2(chunk, swap, deferred);
                break;
            case '3YDB':
                if (version == 1) ReadBody1_3(chunk, swap, deferred);
                break;
            case '4YDB':
                if (version == 1) ReadBody1_4(chunk, swap, deferred);
                break;
            case '5YDB':
                if (version == 1) ReadBody1_5(chunk, swap, deferred);
                break;
            case '0RSC':
                ReadJoint0(chunk, swap, deferred);
                break;
            case '1RSC':
                ReadJoint1(chunk, swap, deferred);
                break;
            case '2RSC':
                ReadJoint2(chunk, swap, deferred);
                break;
            case '0TCA':
                ReadForce0(chunk, swap, deferred);
                break;
        }
        chunk = reinterpret_cast<const ScdChunk*>(reinterpret_cast<const char*>(chunk) + ReadSize(chunk->size, swap));
    }
}

void CharaAttachPhysics::ClearActions(int deferred) {
    for (SecondaryAction* action : m_actions) action->Destroy(deferred);
    m_actions.clear();
}

void CharaAttachPhysics::ClearBodies(int deferred) {
    ClearActions(deferred);
    ClearConstraints(deferred);
    if (deferred) {
        for (SecondaryBody* body : m_bodies) body->Release(deferred, 1);
    } else {
        for (SecondaryBody* body : m_bodies) delete body;
    }
    m_bodies.clear();
}

void CharaAttachPhysics::ClearConstraints(int deferred) {
    for (SecondaryConstraint* constraint : m_constraints) constraint->Destroy(deferred);
    m_constraints.clear();
}

void CharaAttachPhysics::Stop(int deferred) {
    for (SecondaryAction* action : m_actions) action->Remove(deferred);
    for (SecondaryConstraint* constraint : m_constraints) constraint->Disable(deferred);
    for (SecondaryBody* body : m_bodies) body->Remove(deferred);
}

inline int CharaAttachPhysics::FindBodyIndex(int node, int first) {
    int index = first;
    if (first < static_cast<int>(m_bodies.size())) {
        BodyList::iterator it = m_bodies.begin();
        std::advance(it, first);
        for (; it != m_bodies.end(); ++it, ++index) {
            if ((*it)->m_kind == node) return index;
            if ((*it)->m_kind > node) break;
        }
    }
    return -1;
}

void CharaAttachPhysics::SetNodeMatrix(Eva::Skeleton* skeleton, int node, const EmMatrix* matrix, int first) {
    const EmMatrix copy = *matrix;
    skeleton->GetNodeGlobalMatrices()[node] = copy;
    const Eva::Node* nodes = skeleton->GetNodes();
    for (int child = nodes[node].child; child != -1;) {
        const Eva::Node& link = nodes[child];
        if (FindBodyIndex(child, first) == -1) {
            EmMatrix global;
            SetTransform(&global, skeleton->GetNodeLocalTransforms()[child]);
            global = Multiply(global, *matrix);
            SetNodeMatrix(skeleton, child, &global, first);
        }
        child = link.sibling;
    }
}

void CharaAttachPhysics::Carry(int deferred) {
    for (SecondaryBody* body : m_bodies) {
        EmMatrix last = m_last_matrix;
        const float inverse_scale = m_inverse_scale;
        Scale(&last, inverse_scale);
        Battle::InvertMatrix(&last, &last);
        const EmMatrix body_matrix = body->m_unknown0d0;
        EmMatrix carried = Multiply(MultiplyRows(body_matrix, last), m_matrix);
        Scale(&carried, inverse_scale);

        EmMatrix matrix = EmMathConst::mIdentity;
        if (m_rate_changed) {
            matrix = Multiply(body->m_local, body->m_center_matrix);
            const int parent = m_skeleton->GetNodes()[body->m_kind].parent;
            if (parent != -1) matrix = Multiply(matrix, m_skeleton->GetNodeGlobalMatrices()[parent]);
            matrix = Multiply(matrix, m_matrix);
            Scale(&matrix, m_inverse_scale);
            float rate = 0.0f;
            if (m_rate110 > 0.0f) rate = m_rate114 / m_rate110;
            BlendMatrix(&matrix, &matrix, &carried, rate);
        } else if (m_carry) {
            matrix = carried;
        }
        body->SetMatrix(&matrix, deferred);
        body->Stop(deferred);
    }
    if (m_carry || m_rate_changed) {
        m_last_position = m_matrix.Row(3);
        Battle::SetRotationFromBasis(reinterpret_cast<EmVector*>(&m_last_rotation), &m_matrix);
        m_last_velocity = EmMathConst::vZero;
        m_last_turn = EmMathConst::qIdentity;
        if (m_rate_changed) {
            if (m_rate110 > 0.0f && m_rate114 > 0.0f) m_rate114 -= 1.0f;
            if (m_rate114 <= 0.0f) {
                m_rate_changed = 0;
                m_rate110 = 0.0f;
                m_rate114 = 0.0f;
            }
        }
    }
}

void CharaAttachPhysics::Update(float rate, int deferred) {
    if (m_carry || m_rate_changed) {
        Carry(deferred);
        return;
    }
    const EmVector velocity = Multiply(m_matrix.Row(3) - m_last_position, rate);
    const EmVector push = Multiply(velocity - m_last_velocity, m_inertia);
    EmQuat rotation;
    Battle::SetRotationFromBasis(reinterpret_cast<EmVector*>(&rotation), &m_matrix);
    EmQuat turn = Multiply(rotation, Invert(m_last_rotation));
    turn.v = _mm_div_ps(_mm_mul_ps(turn.v, _mm_set1_ps(rate)), _mm_set1_ps(60.0f));
    const EmQuat turn_change = Multiply(turn, Invert(m_last_turn));
    EmVector spin;
    Battle::GetEulerAngles(&turn_change, &spin.x, &spin.y, &spin.z);
    spin = Multiply(spin, m_inertia * 60.0f);
    int pushed = 0;
    if (!IsZero(push) || !IsZero(spin)) pushed = 1;

    // Below 3 units per second the speed of each body counts, above it that of the model.
    enum { DRAG_BODY = -1, DRAG_NONE = 0, DRAG_MODEL = 1 };
    EmVector drag = EmMathConst::vZero;
    int drag_kind = DRAG_NONE;
    const float square = Dot(velocity, velocity);
    if (square >= 9.0f) {
        drag = -velocity;
        if (square > m_max_drag_speed * m_max_drag_speed) {
            if (m_max_drag_speed > 0.0f) {
                drag = Divide(Multiply(velocity, -m_max_drag_speed), sqrtf(square));
                drag_kind = DRAG_MODEL;
            }
        } else {
            drag_kind = DRAG_MODEL;
        }
    } else {
        drag_kind = DRAG_BODY;
    }

    for (SecondaryBody* body : m_bodies) {
        if (!body->m_id.IsValid()) continue;
        if (body->GetMotionType() == 1) {
            EmMatrix matrix;
            GetWorldMatrix(&matrix, &m_skeleton->GetNodeGlobalMatrices()[body->m_kind]);
            body->MoveToBoneMatrix(&matrix, 1.0f / rate, deferred);
        } else {
            EmVector unused_velocity;
            EmVector unused_position;
            body->GetLinearVelocity(&unused_velocity);
            body->GetPosition(&unused_position);
            if (pushed) {
                EmVector linear;
                EmVector angular;
                body->GetVelocities(&linear, &angular);
                linear = linear + push;
                angular = angular + spin;
                body->SetVelocities(&linear, &angular, deferred);
            }
            switch (drag_kind) {
                case DRAG_MODEL:
                    if (body->m_unknown260 > 0.0f) {
                        EmVector impulse = Multiply(drag, body->m_unknown260);
                        impulse = Divide(Multiply(Multiply(impulse, body->GetMass()), 30.0f), rate);
                        body->ApplyImpulse(&impulse, deferred);
                    }
                    break;
                case DRAG_BODY:
                    if (body->m_unknown264 > 0.0f) {
                        EmVector impulse;
                        body->GetLinearVelocity(&impulse);
                        if (Dot(impulse, impulse) >= 9.0f) {
                            impulse = Multiply(impulse, -body->m_unknown264);
                            impulse = Divide(Multiply(Multiply(impulse, body->GetMass()), 30.0f), rate);
                            body->ApplyImpulse(&impulse, deferred);
                        }
                    }
                    break;
            }
        }
        body->m_unknown0d0 = body->GetMatrix();
    }
    m_last_position = m_matrix.Row(3);
    m_last_rotation = rotation;
    m_last_velocity = velocity;
    m_last_turn = turn;
    m_last_matrix = m_matrix;
}

int CharaAttachPhysics::UpdateNodes(int follow) {
    return UpdateNodes(m_skeleton, follow);
}

int CharaAttachPhysics::UpdateNodes(Eva::Skeleton* skeleton, int follow) {
    int result = 0;
    int next = 1;  // the bodies after this one
    EmMatrix* nodes = skeleton->GetNodeGlobalMatrices();
    const EmMatrix to_model = InvertRigid(m_matrix);
    for (BodyList::iterator it = m_bodies.begin(); it != m_bodies.end(); ++it, ++next) {
        SecondaryBody* body = *it;
        if (!body->m_id.IsValid() || !body->IsFree()) continue;
        const int node = body->m_kind;
        const int parent = skeleton->GetNodes()[node].parent;
        EmMatrix local = EmMathConst::mZero;
        EmMatrix global;
        if (m_carry) {
            global = Multiply(body->m_unknown090, nodes[parent]);
            SetNodeMatrix(skeleton, body->m_kind, &global, next);
            result = 1;
            continue;
        }
        body->GetBoneMatrix(&global);
        global = MultiplyRows(global, to_model);
        if (follow) {
            if (SecondaryBody* parent_body = FindBody(m_bodies, parent)) {
                EmMatrix parent_bone;
                parent_body->GetBoneMatrix(&parent_bone);
                parent_bone = MultiplyRows(parent_bone, to_model);
                Battle::InvertMatrix(&local, &parent_bone);
                local = MultiplyRows(global, local);
                global = MultiplyRows(local, nodes[parent]);
            }
        }
        if (body->m_unknown1a0 == 0) {
            if (body->m_unknown184) {
                const EmMatrix parent_matrix = nodes[parent];
                Battle::InvertMatrix(&local, &parent_matrix);
                local = MultiplyRows(global, local);
                PlaceCenter(&local, body->m_center, body->m_moved_center);
                global = MultiplyRows(local, parent_matrix);
            }
        } else {
            const EmMatrix parent_matrix = nodes[parent];
            local = MultiplyRows(body->m_center_matrix, parent_matrix);
            EmMatrix turn;  // of the body from its place at rest
            Battle::InvertMatrix(&turn, &local);
            turn = MultiplyRows(global, turn);
            EmVector axis = body->m_axis;
            EmVector turned = TransformDirection(axis, turn);
            if (body->m_unknown1a0 == 1) {
                const float x = GetLength(turn.Row(0));
                const float y = GetLength(turn.Row(1));
                const float z = GetLength(turn.Row(2));
                Normalize(turned);
                EmQuat swing;
                Battle::QuatFromTwoVectors(&swing, &axis, &turned);
                swing = Normalize(swing);
                Battle::MatrixFromQuat(&turn, &swing);
                Scale(&turn, x, y, z);
            } else {
                // Takes the axis back to its place, which leaves the turn about it.
                Normalize(turned);
                EmQuat back;
                Battle::QuatFromTwoVectors(&back, &turned, &axis);
                back = Normalize(back);
                EmMatrix back_matrix;
                Battle::MatrixFromQuat(&back_matrix, &back);
                turn = MultiplyRows(turn, back_matrix);

                const EmVector side = body->m_side;
                turned = TransformDirection(side, turn);
                const float x = GetLength(turn.Row(0));
                const float y = GetLength(turn.Row(1));
                const float z = GetLength(turn.Row(2));
                Normalize(turned);
                const float cosine = Dot(turned, side);
                if (Dot(Cross(side, turned), body->m_axis) >= 0.0f) {
                    if (cosine < body->m_cos_max) {
                        turn = body->m_max_matrix;
                        Scale(&turn, x, y, z);
                    }
                } else if (cosine < body->m_cos_min) {
                    turn = body->m_min_matrix;
                    Scale(&turn, x, y, z);
                }
            }
            local = Multiply(turn, body->m_center_matrix);
            Battle::InvertMatrix(&turn, &parent_matrix);
            if (body->m_unknown184) {
                const EmMatrix free_matrix = MultiplyRows(global, turn);
                local.Row(3) = body->m_moved_center - TransformDirection(body->m_center, free_matrix);
                local.m[3][3] = 1.0f;
            } else {
                local.r[3] = MultiplyRow(global.r[3], turn);
            }
            global = MultiplyRows(local, parent_matrix);
        }
        SetNodeMatrix(skeleton, body->m_kind, &global, next);
        body->m_unknown090 = local;
        result = 1;
    }
    return result;
}

void CharaAttachPhysics::MoveToNodes(int deferred) {
    m_skeleton->GetNodeGlobalMatrices();
    for (SecondaryBody* body : m_bodies) {
        if (!body->m_id.IsValid()) continue;
        m_skeleton->GetNodes();
        const int node = body->m_kind;
        EmMatrix matrix = m_skeleton->GetNodeGlobalMatrices()[node];
        matrix = Multiply(matrix, m_matrix);
        Scale(&matrix, m_inverse_scale);
        body->SetBoneMatrix(&matrix, deferred);
        body->m_unknown090 = body->GetMatrix();
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
