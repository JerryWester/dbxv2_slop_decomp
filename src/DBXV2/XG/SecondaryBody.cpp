// The calls of HeapAlloc sit in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/SecondaryBody.h"

#include <math.h>

#include "Game/Battle/FpfMath.h"
#include "XG/HavokCommand.h"
#include "XG/HeapManager.h"

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmQuat;
using Eva::EmVector;

namespace Game {
namespace Battle {
void MatrixFromQuat(EmMatrix* out, const EmQuat* q);  // 0x140096e50
}
}  // namespace Game

void SetMatrixFromPhysics(EmMatrix* matrix, const float (*transform)[4]);  // 0x14032f5f0

// What the physics library gives; the types stay opaque.
struct MapPhysicsRef {
    ~MapPhysicsRef() {
        if (object) sub_140ab7e60(object);
    }

    void* object;
};
struct MapPhysicsName {
    ~MapPhysicsName();  // 0x140ab94f0

    const char* text;
};
// The description of a body.
struct MapBodyInfo {
    MapBodyInfo();  // 0x140c7df50

    unsigned char m_unknown00[0x14];
    unsigned short m_material;  // +0x14
    MapPhysicsName m_name;      // +0x18
    unsigned char m_unknown20[0x50];
    float m_mass;               // +0x70
    MapPhysicsRef m_unknown78;  // +0x78
    unsigned short m_motion_properties;  // +0x80
    unsigned char m_unknown88[8];
    MapPhysicsRef m_unknown90;  // +0x90
    unsigned char m_unknown98[8];
};
static_assert(sizeof(MapBodyInfo) == 0xa0, "MapBodyInfo");

void sub_140303920(MapPhysicsWorld* physics, BodyHandle body);
void sub_140307ef0(MapPhysicsWorld* physics, BodyHandle body);  // takes the body out of the simulation
void sub_140c80c50(MapPhysicsWorld* physics, const BodyHandle* body, int num, int arg4, int arg5);  // adds bodies
void sub_140c815a0(MapPhysicsWorld* physics, const BodyHandle* body, int num, int arg4);               // removes them
void sub_140c9ae10(const void* bodies, BodyHandle body, MapBodyInfo* info);
const MapVector4& sub_140c9c7b0(const MapPhysicsWorld* physics, BodyHandle body);
void sub_140c9c7e0(const MapPhysicsWorld* physics, BodyHandle body, MapVector4* velocity);
void sub_140c9c4f0(MapPhysicsWorld* physics, BodyHandle body, const MapVector4* transform, int arg4);
void sub_140c9c940(MapPhysicsWorld* physics, BodyHandle body, const MapVector4& velocity);
void sub_140c9ca70(MapPhysicsWorld* physics, BodyHandle body, const MapVector4& velocity);
void sub_140c9cf00(MapPhysicsWorld* physics, BodyHandle body, const MapVector4& impulse);
void sub_140c9d270(MapPhysicsWorld* physics, BodyHandle body, const MapVector4& position, const MapVector4& rotation,
                   float seconds);
void sub_140c9ec20(MapPhysicsWorld* physics, BodyHandle body);
struct MapMaterialTable {
    void Remove(unsigned short id);  // 0x140ca8710
};
struct MapMotionPropertiesTable {
    void Remove(unsigned short id);  // 0x140caa2b0
};
void sub_140acf8f0(MapVector4* rotation, const MapVector4* transform);
void sub_14035b410(MapVector4* transform);  // makes the rows unit vectors at right angles; from the library's headers

extern const MapVector4 g_1414c6b90[4];  // the unit transform
extern const MapVector4 g_141182670;     // four times 3
extern const MapVector4 g_141182680;     // four times 0.5

namespace {

// What the queued calls carry. An invalid handle stands for the one of the body
// at that time, which is not known yet when it is still being made.
struct IdData {
    BodyHandle id;
};
struct ReleaseData {
    BodyHandle id;
    int destroy;
};
union VectorData {
    VectorData() {}
    MapVector4 vector;
    struct {
        float x, y, z, w;
    };

    void Set(const EmVector* v) {
        x = v->x;
        y = v->y;
        z = v->z;
        w = v->w;
    }
};
struct ImpulseData {
    BodyHandle id;
    VectorData impulse;  // +0x10
};
struct VelocityData {
    BodyHandle id;
    VectorData linear;   // +0x10
    VectorData angular;  // +0x20
};
struct TransformData {
    TransformData() {}

    BodyHandle id;
    MapVector4 transform[4];  // +0x10
};
struct MoveData {
    BodyHandle id;
    MapVector4 position;  // +0x10
    MapVector4 rotation;  // +0x20
    float seconds;        // +0x30
};

union Transform {
    MapVector4 v[4];
    float m[4][4];
};

inline bool IsBodyValid(const MapPhysicsWorld* world, BodyHandle id) {
    const unsigned int index = id.value & 0xffffff;
    if (index >= world->m_body_num) return false;
    const MapPhysicsBody& body = world->m_bodies[index];
    return (body.m_flags & 3) && body.m_id == id.value;
}
inline bool IsBodyAdded(const MapPhysicsWorld* world, BodyHandle id) {
    return IsBodyValid(world, id) && world->m_bodies[id.value & 0xffffff].m_unknown78 != -1;
}
inline bool IsBody(const MapPhysicsWorld* world, BodyHandle id) { return id.IsValid() && IsBodyValid(world, id); }

// A body starts with its transform.
inline const float (*GetTransform(const MapPhysicsWorld* world, MapBodyId id))[4] {
    return reinterpret_cast<const float(*)[4]>(&world->m_bodies[id.value & 0xffffff]);
}

inline MapVector4 ToPhysics(const EmVector* v) {
    MapVector4 result;
    result.v = _mm_setr_ps(v->x, v->y, v->z, 0.0f);
    return result;
}
inline void FromPhysics(EmVector* out, const float* v) {
    _mm_storeu_ps(&out->x, _mm_setr_ps(v[0], v[1], v[2], v[3]));
}
inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix copy = a;
    return *Game::Battle::PostMultiplyMatrix(&copy, &b);
}
inline void SetRows(Transform* out, const EmMatrix& matrix) {
    out->m[0][0] = matrix.m[0][0];
    out->m[0][1] = matrix.m[0][1];
    out->m[0][2] = matrix.m[0][2];
    out->m[1][0] = matrix.m[1][0];
    out->m[1][1] = matrix.m[1][1];
    out->m[1][2] = matrix.m[1][2];
    out->m[2][0] = matrix.m[2][0];
    out->m[2][1] = matrix.m[2][1];
    out->m[2][2] = matrix.m[2][2];
    out->v[3].v = _mm_setr_ps(matrix.m[3][0], matrix.m[3][1], matrix.m[3][2], 0.0f);
}
inline __m128 NormalizeRotation(__m128 q) {
    __m128 sum = _mm_mul_ps(q, q);
    sum = _mm_add_ps(_mm_shuffle_ps(sum, sum, 0x4e), sum);
    sum = _mm_add_ps(_mm_shuffle_ps(sum, sum, 0xb1), sum);
    const __m128 root = _mm_rsqrt_ps(sum);
    const __m128 inverse = _mm_mul_ps(_mm_sub_ps(g_141182670.v, _mm_mul_ps(_mm_mul_ps(sum, root), root)),
                                      _mm_mul_ps(root, g_141182680.v));
    return _mm_mul_ps(q, inverse);
}

inline void Normalize(EmQuat* out, const EmQuat& q) {
    const float squared = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (squared == 0.0f) {
        *out = EmMathConst::qIdentity;
    } else {
        out->v = _mm_div_ps(q.v, _mm_set1_ps(sqrtf(squared)));
    }
}
inline EmQuat MakeTurn(const EmVector& axis, float angle) {
    const float s = sinf(angle * 0.5f);
    const float c = cosf(angle * 0.5f);
    EmQuat q;
    q.v = _mm_setr_ps(axis.x * s, axis.y * s, axis.z * s, c);
    return q;
}

const float PI = 3.14159274f;
const float DEGREE = 0.0174532924f;

}  // namespace

SecondaryBody::SecondaryBody(MapPhysicsWorld* world, int kind, const EmMatrix* matrix, const void* shape,
                             const void* param, int deferred) {
    m_kind = kind;
    m_local = EmMathConst::mIdentity;
    m_local_inverse = EmMathConst::mIdentity;
    m_unknown090 = EmMathConst::mIdentity;
    m_unknown0d0 = EmMathConst::mIdentity;
    m_shape = nullptr;
    m_world = world;
    m_added = 0;
    m_unknown184 = 0;
    m_id = MapBodyId();
    m_unknown178 = 1.0f;
    m_created = 0;
    m_center = EmMathConst::vZero;
    m_unknown1a0 = 0;
    m_axis = EmMathConst::vY;
    m_min = -180.0f;
    m_max = 180.0f;
    m_side = EmMathConst::vX;
    m_unknown260 = nullptr;
    Create(matrix, shape, param, deferred);
}

SecondaryBody::~SecondaryBody() {
    Release(0, 0);
    if (m_shape) {
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
}

void SecondaryBody::Add(int deferred) {
    if (!m_created || m_added) return;
    if (deferred) {
        IdData* data = new IdData();
        data->id = m_id;
        QueueHavokCallback(m_world, 0, this, &SecondaryBody::OnAdd, data, &SecondaryBody::FreeCommandData);
        m_added = 1;
    } else if (IsBody(m_world, m_id) && !IsBodyAdded(m_world, m_id)) {
        sub_140c80c50(m_world, &m_id, 1, 2, 0);
        m_added = 1;
    }
}

void SecondaryBody::OnAdd(MapPhysicsWorld* world, int, void* user) {
    BodyHandle id = static_cast<IdData*>(user)->id;
    if (!id.IsValid()) id = m_id;
    if (IsBody(world, id) && !IsBodyAdded(world, id)) sub_140c80c50(world, &id, 1, 2, 0);
}

void SecondaryBody::OnMoveTo(MapPhysicsWorld* world, int, void* user) {
    MoveData* data = static_cast<MoveData*>(user);
    BodyHandle id = data->id;
    if (!id.IsValid()) id = m_id;
    if (IsBody(world, id)) sub_140c9d270(world, id, data->position, data->rotation, data->seconds);
}

void SecondaryBody::ApplyImpulse(const EmVector* impulse, int deferred) {
    if (deferred) {
        if (m_id.IsValid() || m_created) {
            ImpulseData* data = new ImpulseData;
            data->id = m_id;
            data->impulse.Set(impulse);
            MapPhysicsWorld* world = m_world;
            SendHavokCommand(HavokCallbackCommand(
                world, 0,
                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryBody>(
                    this, &SecondaryBody::OnApplyImpulse, &SecondaryBody::FreeCommandData),
                data));
        }
    } else if (m_id.IsValid()) {
        sub_140c9cf00(m_world, m_id, ToPhysics(impulse));
    }
}

void SecondaryBody::OnApplyImpulse(MapPhysicsWorld* world, int, void* user) {
    ImpulseData* data = static_cast<ImpulseData*>(user);
    BodyHandle id = data->id;
    if (!id.IsValid()) id = m_id;
    if (IsBody(world, id)) sub_140c9cf00(world, id, data->impulse.vector);
}

void SecondaryBody::Stop(int deferred) {
    if (deferred) {
        if (m_id.IsValid() || m_created) {
            QueueHavokCallback(m_world, 0, this, &SecondaryBody::OnStop,
                               reinterpret_cast<void*>(static_cast<size_t>(m_id.value & 0xffffff)));
        }
    } else if (m_id.IsValid()) {
        MapVector4 zero = {_mm_setzero_ps()};
        sub_140c9c940(m_world, m_id, zero);
        zero.v = _mm_setzero_ps();
        sub_140c9ca70(m_world, m_id, zero);
    }
}

void SecondaryBody::OnStop(MapPhysicsWorld* world, int, void* user) {
    BodyHandle id;
    id.value = static_cast<unsigned int>(reinterpret_cast<size_t>(user)) & 0xffffff;
    if (id.value == 0xffffff) id = m_id;
    if (IsBody(world, id)) {
        MapVector4 zero = {_mm_setzero_ps()};
        sub_140c9c940(world, id, zero);
        zero.v = _mm_setzero_ps();
        sub_140c9ca70(world, id, zero);
    }
}

void SecondaryBody::GetVelocities(EmVector* linear, EmVector* angular) const {
    if (m_id.IsValid()) {
        FromPhysics(linear, sub_140c9c7b0(m_world, m_id).v.m128_f32);
        MapVector4 velocity;
        sub_140c9c7e0(m_world, m_id, &velocity);
        FromPhysics(angular, velocity.v.m128_f32);
    }
}

void SecondaryBody::GetLinearVelocity(EmVector* velocity) const {
    if (m_id.IsValid()) FromPhysics(velocity, sub_140c9c7b0(m_world, m_id).v.m128_f32);
}

void SecondaryBody::GetScale(float* scale) const {
    for (int i = 0; i < 3; ++i) {
        const float* row = m_local.m[i];
        scale[i] = sqrtf(row[1] * row[1] + row[0] * row[0] + row[2] * row[2]);
    }
}

float SecondaryBody::GetMass() const {
    if (m_world->GetMotionType(m_id) == 2) {
        MapBodyInfo info;
        sub_140c9ae10(reinterpret_cast<const char*>(m_world) + 0x10, m_id, &info);
        return info.m_mass;
    }
    return 0.0f;
}

int SecondaryBody::GetMotionType() const {
    if (m_id.IsValid()) {
        const int type = m_world->GetMotionType(m_id);
        if (type != 2) return type;
    }
    return 2;
}

void SecondaryBody::GetBoneMatrix(EmMatrix* matrix) const {
    if (m_id.IsValid()) {
        SetMatrixFromPhysics(matrix, GetTransform(m_world, m_id));
        EmMatrix local = m_local_inverse;
        EmMatrix result = *Game::Battle::PostMultiplyMatrix(&local, matrix);
        *matrix = result;
    }
}

EmMatrix SecondaryBody::GetMatrix() const {
    EmMatrix matrix;
    if (m_id.IsValid()) {
        SetMatrixFromPhysics(&matrix, GetTransform(m_world, m_id));
    } else {
        const EmMatrix& identity = EmMathConst::mIdentity;
        matrix.Row(0) = identity.Row(0);
        matrix.Row(1) = identity.Row(1);
        matrix.Row(2) = identity.Row(2);
        matrix.Row(3) = identity.Row(3);
    }
    return matrix;
}

void SecondaryBody::GetMatrix(EmMatrix* matrix) const {
    if (m_id.IsValid()) {
        SetMatrixFromPhysics(matrix, GetTransform(m_world, m_id));
    }
}

void SecondaryBody::GetPosition(EmVector* position) const {
    if (m_id.IsValid()) FromPhysics(position, m_world->m_bodies[m_id.value & 0xffffff].m_position);
}

int SecondaryBody::IsFree() const {
    return !m_id.IsValid() || m_world->GetMotionType(m_id) == 2;
}

void SecondaryBody::Release(int deferred, int destroy) {
    if (!m_created) return;
    if (deferred) {
        ReleaseData* data = new ReleaseData();
        data->id = m_id;
        data->destroy = destroy;
        QueueHavokCallback(m_world, 0, this, &SecondaryBody::OnRelease, data, &SecondaryBody::FreeReleaseData);
        m_id = MapBodyId();
    } else if (IsBody(m_world, m_id)) {
        if (m_added) {
            if (IsBodyAdded(m_world, m_id)) sub_140307ef0(m_world, m_id);
            m_added = 0;
        }
        MapBodyInfo info;
        sub_140c9ae10(reinterpret_cast<const char*>(m_world) + 0x10, m_id, &info);
        sub_140303920(m_world, m_id);
        m_world->m_materials->Remove(info.m_material);
        m_world->m_motion_properties->Remove(info.m_motion_properties);
        m_id = MapBodyId();
    }
    m_created = 0;
    m_added = 0;
}

void SecondaryBody::OnRelease(MapPhysicsWorld* world, int, void* user) {
    BodyHandle id = static_cast<ReleaseData*>(user)->id;
    if (!id.IsValid()) id = m_id;
    if (IsBody(world, id)) {
        if (IsBodyAdded(world, id)) sub_140c815a0(world, &id, 1, 0);
        MapBodyInfo info;
        sub_140c9ae10(reinterpret_cast<const char*>(world) + 0x10, id, &info);
        sub_140303920(world, id);
        world->m_materials->Remove(info.m_material);
        world->m_motion_properties->Remove(info.m_motion_properties);
    }
}

void SecondaryBody::FreeReleaseData(MapPhysicsWorld*, int, void* user) {
    ReleaseData* data = static_cast<ReleaseData*>(user);
    if (data->destroy) delete this;
    delete data;
}

void SecondaryBody::Remove(int deferred) {
    if (!m_created || !m_added) return;
    if (deferred) {
        IdData* data = new IdData();
        data->id = m_id;
        QueueHavokCallback(m_world, 0, this, &SecondaryBody::OnRemove, data, &SecondaryBody::FreeCommandData);
        m_added = 0;
    } else {
        if (m_id.IsValid() && IsBodyAdded(m_world, m_id)) sub_140307ef0(m_world, m_id);
        m_added = 0;
    }
}

void SecondaryBody::OnRemove(MapPhysicsWorld* world, int, void* user) {
    BodyHandle id = static_cast<IdData*>(user)->id;
    if (!id.IsValid()) id = m_id;
    if (id.IsValid() && IsBodyAdded(world, id)) sub_140c815a0(world, &id, 1, 0);
}

void SecondaryBody::SetVelocities(const EmVector* linear, const EmVector* angular, int deferred) {
    if (deferred) {
        if (m_id.IsValid() || m_created) {
            VelocityData* data = new VelocityData;
            data->id = m_id;
            data->linear.Set(linear);
            data->angular.Set(angular);
            MapPhysicsWorld* world = m_world;
            SendHavokCommand(HavokCallbackCommand(
                world, 0,
                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryBody>(
                    this, &SecondaryBody::OnSetVelocities, &SecondaryBody::FreeCommandData),
                data));
        }
    } else if (m_id.IsValid()) {
        sub_140c9c940(m_world, m_id, ToPhysics(linear));
        sub_140c9ca70(m_world, m_id, ToPhysics(angular));
    }
}

void SecondaryBody::OnSetVelocities(MapPhysicsWorld* world, int, void* user) {
    VelocityData* data = static_cast<VelocityData*>(user);
    BodyHandle id = data->id;
    if (!id.IsValid()) id = m_id;
    if (IsBody(world, id)) {
        sub_140c9c940(world, id, data->linear.vector);
        sub_140c9ca70(world, id, data->angular.vector);
    }
}

void SecondaryBody::SetCenter(const EmVector* center) {
    m_center = *center;
    EmVector moved;
    moved.v = _mm_add_ps(
        _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(center->y), m_center_matrix.r[1]),
                              _mm_mul_ps(_mm_set1_ps(center->x), m_center_matrix.r[0])),
                   _mm_mul_ps(_mm_set1_ps(center->z), m_center_matrix.r[2])),
        m_center_matrix.r[3]);
    m_moved_center = moved;
    m_moved_center.w = 0.0f;
}

// Two limits on the same side of zero are ignored.
void SecondaryBody::SetLimits(float a, float b) {
    if (a * b > 0.0f) return;
    float max = b > a ? b : a;
    float min = b < a ? b : a;
    if (max > PI) max = PI;
    if (min < -PI) min = -PI;
    m_max = max;
    m_min = min;
    m_cos_min = cosf(min);
    m_cos_max = cosf(max);
    EmQuat turn;
    Normalize(&turn, MakeTurn(m_axis, min));
    Game::Battle::MatrixFromQuat(&m_min_matrix, &turn);
    Normalize(&turn, MakeTurn(m_axis, max));
    Game::Battle::MatrixFromQuat(&m_max_matrix, &turn);
}

void SecondaryBody::SetLimitsDegrees(float a, float b) {
    SetLimits(a * DEGREE, b * DEGREE);
}

void SecondaryBody::SetAxis(const EmVector* axis) {
    m_axis = *axis;
    const float length = sqrtf(m_axis.x * m_axis.x + m_axis.y * m_axis.y + m_axis.z * m_axis.z);
    if (length != 0.0f) m_axis.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), m_axis.v);
    const EmVector& other = axis->y > 0.9f ? EmMathConst::vX : EmMathConst::vY;
    m_side.Set(axis->y * other.z - axis->z * other.y, axis->z * other.x - axis->x * other.z,
               axis->x * other.y - axis->y * other.x, axis->w);
    EmQuat turn;
    Normalize(&turn, MakeTurn(m_axis, m_min));
    Game::Battle::MatrixFromQuat(&m_min_matrix, &turn);
    Normalize(&turn, MakeTurn(m_axis, m_max));
    Game::Battle::MatrixFromQuat(&m_max_matrix, &turn);
}

void SecondaryBody::OnSetMatrix(MapPhysicsWorld* world, int, void* user) {
    TransformData* data = static_cast<TransformData*>(user);
    BodyHandle id = data->id;
    if (!id.IsValid()) id = m_id;
    if (IsBody(world, id)) {
        sub_140c9c4f0(world, id, data->transform, 0);
        sub_140c9ec20(world, id);
    }
}

void SecondaryBody::SetBoneMatrix(const EmMatrix* bone, int deferred) {
    const Transform unit = {{g_1414c6b90[0], g_1414c6b90[1], g_1414c6b90[2], g_1414c6b90[3]}};
    Transform transform = unit;
    const EmMatrix matrix = Multiply(m_local, *bone);
    SetRows(&transform, matrix);
    sub_14035b410(transform.v);
    if (deferred) {
        if (m_id.IsValid() || m_created) {
            TransformData* data = new TransformData;
            data->id = m_id;
            data->transform[0] = transform.v[0];
            data->transform[1] = transform.v[1];
            data->transform[2] = transform.v[2];
            data->transform[3] = transform.v[3];
            MapPhysicsWorld* world = m_world;
            SendHavokCommand(HavokCallbackCommand(
                world, 0,
                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryBody>(
                    this, &SecondaryBody::OnSetMatrix, &SecondaryBody::FreeCommandData),
                data));
        }
    } else if (m_id.IsValid()) {
        sub_140c9c4f0(m_world, m_id, transform.v, 0);
        sub_140c9ec20(m_world, m_id);
    }
}

void SecondaryBody::MoveToBoneMatrix(const EmMatrix* bone, float seconds, int deferred) {
    Transform transform;
    const EmMatrix matrix = Multiply(m_local, *bone);
    SetRows(&transform, matrix);
    sub_14035b410(transform.v);
    MapVector4 rotation;
    sub_140acf8f0(&rotation, transform.v);
    rotation.v = NormalizeRotation(rotation.v);
    if (deferred) {
        if (m_id.IsValid() || m_created) {
            MoveData* data = new MoveData;
            data->id = m_id;
            data->position = transform.v[3];
            data->rotation = rotation;
            data->seconds = seconds;
            MapPhysicsWorld* world = m_world;
            SendHavokCommand(HavokCallbackCommand(
                world, 0,
                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryBody>(
                    this, &SecondaryBody::OnMoveTo, &SecondaryBody::FreeCommandData),
                data));
        }
    } else if (m_id.IsValid()) {
        sub_140c9d270(m_world, m_id, transform.v[3], rotation, seconds);
        sub_140c9ec20(m_world, m_id);
    }
}

void SecondaryBody::SetMatrix(const EmMatrix* matrix, int deferred) {
    const Transform unit = {{g_1414c6b90[0], g_1414c6b90[1], g_1414c6b90[2], g_1414c6b90[3]}};
    Transform transform = unit;
    SetRows(&transform, *matrix);
    sub_14035b410(transform.v);
    if (deferred) {
        if (m_id.IsValid() || m_created) {
            TransformData* data = new TransformData;
            data->id = m_id;
            data->transform[0] = transform.v[0];
            data->transform[1] = transform.v[1];
            data->transform[2] = transform.v[2];
            data->transform[3] = transform.v[3];
            MapPhysicsWorld* world = m_world;
            SendHavokCommand(HavokCallbackCommand(
                world, 0,
                new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryBody>(
                    this, &SecondaryBody::OnSetMatrix, &SecondaryBody::FreeCommandData),
                data));
        }
    } else if (m_id.IsValid()) {
        sub_140c9c4f0(m_world, m_id, transform.v, 0);
        sub_140c9ec20(m_world, m_id);
    }
}

void SecondaryBody::FreeCommandData(MapPhysicsWorld*, int, void* user) {
    HeapFree(user);
}

}  // namespace XG
