// The calls of HeapAlloc sit in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/SecondaryBody.h"

#include <math.h>
#include <string.h>
#include <algorithm>

#include "Game/Battle/FpfMath.h"
#include "XG/HavokCommand.h"
#include "XG/HeapManager.h"

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmQuat;
using Eva::EmVector;

namespace Game {
namespace Battle {
void MatrixFromQuat(EmMatrix* out, const EmQuat* q);  // 0x140096e50
void InvertMatrix(EmMatrix* out, const EmMatrix* matrix);  // 0x140096320
}
}  // namespace Game

void SetMatrixFromPhysics(EmMatrix* matrix, const float (*transform)[4]);  // 0x14032f5f0

// What the physics library gives; the types stay opaque.
void sub_140ab7df0(void* object);  // adds a reference
struct MapPhysicsRef {
    ~MapPhysicsRef() {
        if (object) sub_140ab7e60(object);
    }
    void Set(void* new_object) {
        sub_140ab7df0(new_object);
        if (object) sub_140ab7e60(object);
        object = new_object;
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

    void* m_shape;
    unsigned char m_unknown08[8];
    int m_unknown10;               // GUESS: collision filter
    unsigned short m_material;     // +0x14
    unsigned char m_unknown16;     // GUESS: quality
    MapPhysicsName m_name;         // +0x18
    unsigned char m_unknown20[8];
    unsigned char m_motion_type;   // +0x28
    MapVector4 m_position;         // +0x30
    MapVector4 m_rotation;         // +0x40
    unsigned char m_unknown50[0x20];
    float m_mass;                  // +0x70
    MapPhysicsRef m_mass_properties;  // +0x78
    unsigned short m_motion_properties;  // +0x80
    unsigned char m_unknown88[8];
    MapPhysicsRef m_unknown90;  // +0x90
    unsigned char m_unknown98[8];
};
static_assert(sizeof(MapBodyInfo) == 0xa0, "MapBodyInfo");

// The counted objects of the library and their memory.
struct MapPhysicsAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
};
struct MapPhysicsThreadMemory {
    unsigned char m_unknown00[0x58];
    MapPhysicsAllocator* m_heap;  // +0x58
};
extern unsigned long g_1418873e4;  // TLS index
inline void* AllocPhysics(int size) {
    return static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4))->m_heap->BlockAlloc(size);
}
struct MapPhysicsBaseObject {
    virtual ~MapPhysicsBaseObject();  // 0x140ab7dd0
};
struct MapPhysicsObject : MapPhysicsBaseObject {
    virtual ~MapPhysicsObject() {}

    unsigned int m_size_and_references;  // +0x08

protected:
    MapPhysicsObject() : m_size_and_references(0x1ffff) {}
};
struct MapMaterial : MapPhysicsObject {
    MapMaterial();  // 0x140ca6ec0

    MapPhysicsName m_name;            // +0x10
    int m_unknown18;
    unsigned char m_unknown1c[6];
    unsigned short m_dynamic_friction;  // +0x22, the upper halves of floats
    unsigned short m_static_friction;   // +0x24
    unsigned short m_restitution;       // +0x26
    unsigned char m_unknown28[0x38];
};
static_assert(sizeof(MapMaterial) == 0x60, "MapMaterial");
struct MapMotionProperties {
    MapMotionProperties() : m_unknown00(0) { sub_140ca9a80(1, 9.81f, 1.0f); }
    void sub_140ca9a80(int arg1, float gravity, float arg3);

    int m_unknown00;
    unsigned char m_unknown04[4];
    float m_unknown08;  // GUESS: factor of gravity
    float m_unknown0c;  // GUESS: factor of time
    unsigned char m_unknown10[8];
    float m_unknown18;  // GUESS: damping
    float m_unknown1c;  // GUESS: damping of turns
    unsigned char m_unknown20[0x20];
};
static_assert(sizeof(MapMotionProperties) == 0x40, "MapMotionProperties");
struct MapMassProperties {
    float center[3];
    float volume;
    float axes[4];
    float inertia[3];
    float mass;
};
struct MapMassPropertiesObject : MapPhysicsObject {
    static void* operator new(size_t size) noexcept { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    MapMassPropertiesObject() {
        sub_140ab9340(&m_properties, 0xff, sizeof(m_properties));
    }
    static void sub_140ab9340(void* data, int value, int size);  // fills

    __declspec(align(16)) MapMassProperties m_properties;  // +0x10
};
static_assert(sizeof(MapMassPropertiesObject) == 0x40, "allocation size");

struct MapSphereShape {
    static void* operator new(size_t size) noexcept { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    MapSphereShape(const EmVector& center, float radius);  // 0x140c7de00

    unsigned char m_unknown00[8];
    unsigned short m_size;  // +0x08
    unsigned char m_unknown0a[0x46];
};
static_assert(sizeof(MapSphereShape) == 0x50, "allocation size");
struct MapCapsuleShape {
    static void* operator new(size_t, int size) noexcept { return AllocPhysics(size); }
    static void operator delete(void*, int) {}
    MapCapsuleShape(const EmVector& a, const EmVector& b, float radius);  // 0x140c8cca0

    unsigned char m_unknown00[8];
    unsigned short m_size;  // +0x08
};
int sub_140c899e0(int arg1, int arg2, int arg3, int arg4);  // the size of a shape
struct MapShapeConfig {
    MapShapeConfig();  // 0x140c9ff20

    unsigned char m_unknown00[0x20];  // GUESS: size
};
void* sub_140ca06d0(const EmVector& half_edges, float radius, const MapShapeConfig& config);
void* sub_140ca0b10(const EmVector& point, int arg2, float radius, const MapShapeConfig& config);
void sub_140ca9720(MapMassProperties* properties, const void* shape, const MapVector4* transform);

// All that a new body needs.
struct SecondaryBodyCreateData {
    MapBodyInfo info;
    MapMaterial material;                    // +0x0a0
    MapMotionProperties motion_properties;  // +0x100
};
static_assert(sizeof(SecondaryBodyCreateData) == 0x140, "allocation size");

struct MapMaterialId {
    MapMaterialId() {}

    unsigned short value;
};
struct MapMotionPropertiesId {
    MapMotionPropertiesId() {}

    unsigned short value;
};
// More of the world than MapNode.h has.
struct MapPhysicsTables : MapPhysicsWorld {
    MapMaterialId AddMaterial(const void* material);                    // 0x140303590
    MapMotionPropertiesId AddMotionProperties(const void* properties);  // 0x140303610
};
void sub_140c9d770(MapPhysicsWorld* physics, BodyHandle body, int motion_type, int arg4);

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
    return IsBodyValid(world, id) && world->m_bodies[id.value & 0xffffff].m_unknown78 + 1 != 0;
}
inline bool IsBody(const MapPhysicsWorld* world, BodyHandle id) { return id.IsValid() && IsBodyValid(world, id); }

// Whether the world knows the body and has it in the simulation.
inline bool IsBodyInSimulation(const MapPhysicsWorld* world, const BodyHandle& id) {
    return world->HasBody(id) && world->m_bodies[id.value & 0xffffff].m_unknown78 + 1 != 0;
}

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
inline __m128 MultiplyRow(__m128 row, const EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.m128_f32[0]), m.r[0]),
                                 _mm_mul_ps(_mm_set1_ps(row.m128_f32[1]), m.r[1])),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.m128_f32[2]), m.r[2]),
                                 _mm_mul_ps(_mm_set1_ps(row.m128_f32[3]), m.r[3])));
}
inline __m128 SetXyz(__m128 row, float x, float y, float z) {
    row.m128_f32[0] = x;
    row.m128_f32[1] = y;
    row.m128_f32[2] = z;
    return row;
}
inline float GetLength(const EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }
inline unsigned short ToHalf(float value) {
    return static_cast<unsigned short>(*reinterpret_cast<const int*>(&value) >> 16);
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
    out->v[3] = ToPhysics(&matrix.Row(3));
}
// One step of Newton after the estimate.
inline __m128 InverseRoot(__m128 value) {
    const __m128 root = _mm_rsqrt_ps(value);
    const __m128 half = _mm_mul_ps(g_141182680.v, root);
    const __m128 one = _mm_mul_ps(_mm_mul_ps(value, root), root);
    return _mm_mul_ps(half, _mm_sub_ps(g_141182670.v, one));
}
inline __m128 NormalizeRotation(__m128 q) {
    const __m128 squares = _mm_mul_ps(q, q);
    __m128 pairs = _mm_shuffle_ps(squares, squares, _MM_SHUFFLE(1, 0, 3, 2));
    pairs = _mm_add_ps(pairs, squares);
    __m128 square = _mm_shuffle_ps(pairs, pairs, _MM_SHUFFLE(2, 3, 0, 1));
    square = _mm_add_ps(square, pairs);
    return _mm_mul_ps(q, InverseRoot(square));
}

inline void Normalize(EmQuat* out, const EmQuat& q) {
    const float squared = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    if (squared == 0.0f) {
        *out = EmMathConst::qIdentity;
    } else {
        out->v = _mm_div_ps(q.v, _mm_set1_ps(sqrtf(squared)));
    }
}
inline EmQuat Divide(const EmQuat& q, float divisor) {
    EmQuat result;
    result.v = _mm_div_ps(q.v, _mm_set1_ps(divisor));
    return result;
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
    m_unknown260 = 0.0f;
    m_unknown264 = 0.0f;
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

void SecondaryBody::Create(const EmMatrix* matrix, const void* shape_param, const void* body_param, int deferred) {
    const SecondaryBodyShape* shape = static_cast<const SecondaryBodyShape*>(shape_param);
    const SecondaryBodyParam* param = static_cast<const SecondaryBodyParam*>(body_param);
    Release(deferred, 0);
    if (m_shape) {
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }

    const float sx = sinf(shape->rotation[0] * DEGREE);
    const float cx = cosf(shape->rotation[0] * DEGREE);
    const float sy = sinf(shape->rotation[1] * DEGREE);
    const float cy = cosf(shape->rotation[1] * DEGREE);
    const float sz = sinf(shape->rotation[2] * DEGREE);
    const float cz = cosf(shape->rotation[2] * DEGREE);
    const float turn_xx = cz * cy;
    const float turn_xy = sz * cy;
    const float turn_xz = -sy;
    const float turn_yx = sy * sx * cz - sz * cx;
    const float turn_yy = cz * cx + sy * sx * sz;
    const float turn_yz = cy * sx;
    const float turn_zx = sy * cx * cz + sz * sx;
    const float turn_zy = sz * sy * cx - cz * sx;
    const float turn_zz = cy * cx;
    EmMatrix local;
    local.r[0] = SetXyz(EmMathConst::mIdentity.r[0], turn_xx, turn_xy, turn_xz);
    local.r[1] = SetXyz(EmMathConst::mIdentity.r[1], turn_yx, turn_yy, turn_yz);
    local.r[2] = SetXyz(EmMathConst::mIdentity.r[2], turn_zx, turn_zy, turn_zz);
    local.Row(3) = EmVector(shape->offset[0], shape->offset[1], shape->offset[2], 1.0f);

    // The body itself has no scale: its shape takes it.
    float scale_x, scale_y, scale_z;
    {
        EmMatrix world = *Game::Battle::PostMultiplyMatrix(&local, matrix);
        scale_x = GetLength(world.Row(0));
        scale_y = GetLength(world.Row(1));
        scale_z = GetLength(world.Row(2));
        const float inverse_x = 1.0f / scale_x;
        const float inverse_y = 1.0f / scale_y;
        const float inverse_z = 1.0f / scale_z;
        const __m128 row_z = _mm_mul_ps(_mm_set1_ps(inverse_z), world.r[2]);
        const __m128 row_y = _mm_mul_ps(_mm_set1_ps(inverse_y), world.r[1]);
        const __m128 row_x = _mm_mul_ps(_mm_set1_ps(inverse_x), world.r[0]);
        m_local.r[0] = row_x;
        m_local.r[1] = row_y;
        m_local.r[2] = row_z;
        m_local.r[3] = world.r[3];
        Game::Battle::InvertMatrix(&world, matrix);
        EmMatrix product;
        product.r[0] = MultiplyRow(m_local.r[0], world);
        product.r[1] = MultiplyRow(m_local.r[1], world);
        product.r[2] = MultiplyRow(m_local.r[2], world);
        product.r[3] = MultiplyRow(m_local.r[3], world);
        m_local = product;
    }
    Game::Battle::InvertMatrix(&m_local_inverse, &m_local);

    switch (shape->kind) {
        case 1: {
            const float scale = std::min(scale_z, std::min(scale_y, scale_x));
            const EmVector half_edges(shape->size[0] * scale_x, shape->size[1] * scale_y, shape->size[2] * scale_z, 0.0f);
            m_shape = sub_140ca06d0(half_edges, scale * shape->radius, MapShapeConfig());
            break;
        }
        case 2: {
            const EmVector center(0.0f, 0.0f, 0.0f, 0.0f);
            const float radius = (scale_y + scale_x + scale_z) * shape->size[0] * (1.0f / 3.0f);
            MapSphereShape* sphere = new MapSphereShape(center, radius);
            sphere->m_size = sizeof(MapSphereShape);
            m_shape = sphere;
            break;
        }
        case 3: {
            const float middle = (shape->size[5] + shape->size[2]) * 0.5f;
            const EmVector point(0.0f, (shape->size[2] - middle) * scale_y + middle, 0.0f, 0.0f);
            m_shape = sub_140ca0b10(point, 16, shape->radius, MapShapeConfig());
            break;
        }
        case 4: {
            // The scale of the height goes to the ends, that of the width to the radius.
            float a = shape->size[2];
            float b = shape->size[5];
            const float middle = (b + a) * 0.5f;
            float radius = (scale_z + scale_x) * shape->size[0] * 0.5f;
            const float distance = fabsf(a - b);
            const float length = (shape->size[0] + shape->size[0] + distance) * scale_y - (radius + radius);
            if (length <= 0.0f) {
                a = middle;
                b = middle;
                radius = shape->size[0] * scale_y;
            } else {
                const float factor = distance > 0.0f ? length / distance : 0.0f;
                a = (a - middle) * factor + middle;
                b = (b - middle) * factor + middle;
            }
            const EmVector end_b(0.0f, b, 0.0f, 0.0f);
            const EmVector end_a(0.0f, a, 0.0f, 0.0f);
            const int size = sub_140c899e0(8, 6, 0x18, 0x80);
            MapCapsuleShape* capsule = new (size) MapCapsuleShape(end_a, end_b, radius);
            capsule->m_size = static_cast<unsigned short>(size);
            m_shape = capsule;
            break;
        }
    }

    MapMassPropertiesObject* mass_properties = new MapMassPropertiesObject;
    MapMassProperties& properties = mass_properties->m_properties;
    sub_140ca9720(&properties, m_shape, g_1414c6b90);
    float mass = param->mass;
    if (mass <= 0.0f) {
        m_unknown178 = -properties.volume;
    } else {
        m_unknown178 = scale_y * scale_x * scale_z;
    }
    mass *= m_unknown178;
    properties.center[0] += param->unknown3c[0];
    properties.center[1] += param->unknown3c[1];
    properties.center[2] += param->unknown3c[2];
    properties.inertia[0] *= param->unknown48;
    properties.inertia[1] *= param->unknown4c;
    properties.inertia[2] *= param->unknown50;

    const EmMatrix world = Multiply(m_local_inverse, *matrix);
    EmQuat rotation;
    Game::Battle::SetRotationFromBasis(reinterpret_cast<EmVector*>(&rotation), &world);
    const float squared = rotation.x * rotation.x + rotation.y * rotation.y + rotation.z * rotation.z +
                          rotation.w * rotation.w;
    if (squared == 0.0f) {
        rotation.v = EmMathConst::qIdentity.v;
    } else {
        rotation = Divide(rotation, sqrtf(squared));
    }

    SecondaryBodyCreateData* data = new SecondaryBodyCreateData;
    data->info.m_shape = m_shape;
    data->info.m_mass = mass;
    data->info.m_unknown10 = param->unknown08;
    data->info.m_motion_type = static_cast<unsigned char>(param->motion);
    data->info.m_unknown16 = static_cast<unsigned char>(param->unknown04);
    data->info.m_mass_properties.Set(mass_properties);
    data->info.m_position.v = _mm_setr_ps(world.m[3][0], world.m[3][1], world.m[3][2], 0.0f);
    data->info.m_rotation.v = _mm_setr_ps(rotation.x, rotation.y, rotation.z, rotation.w);
    sub_140ab7e60(mass_properties);
    data->material.m_unknown18 = 1;
    data->material.m_dynamic_friction = ToHalf(param->unknown10[0]);
    data->material.m_static_friction = ToHalf(param->unknown10[1]);
    data->material.m_restitution = ToHalf(param->unknown10[2]);
    data->motion_properties.m_unknown00 = 1;
    data->motion_properties.m_unknown18 = param->unknown10[3];
    data->motion_properties.m_unknown1c = param->unknown20;
    data->motion_properties.m_unknown08 = param->unknown2c[0];
    data->motion_properties.m_unknown0c = param->unknown2c[1];
    m_unknown260 = param->unknown2c[2];
    m_unknown264 = param->unknown2c[3];

    if (deferred) {
        sub_140ab7df0(m_shape);
        MapPhysicsWorld* physics = m_world;
        SendHavokCommand(HavokCallbackCommand(
            physics, 0,
            new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryBody>(
                this, &SecondaryBody::OnCreate, &SecondaryBody::FreeCreateData),
            data));
    } else {
        MapPhysicsTables* tables = static_cast<MapPhysicsTables*>(m_world);
        data->info.m_material = tables->AddMaterial(&data->material).value;
        data->info.m_motion_properties =
            static_cast<MapPhysicsTables*>(m_world)->AddMotionProperties(&data->motion_properties).value;
        m_id = m_world->AddBody(data->info, 0, 0);
        sub_140c9d770(m_world, m_id, param->motion, 0);
        delete data;
    }
    m_created = 1;
}

void SecondaryBody::OnCreate(MapPhysicsWorld*, int, void* user) {
    SecondaryBodyCreateData* data = static_cast<SecondaryBodyCreateData*>(user);
    data->info.m_material = static_cast<MapPhysicsTables*>(m_world)->AddMaterial(&data->material).value;
    data->info.m_motion_properties =
        static_cast<MapPhysicsTables*>(m_world)->AddMotionProperties(&data->motion_properties).value;
    m_id = m_world->AddBody(data->info, 0, 0);
}

void SecondaryBody::FreeCreateData(MapPhysicsWorld*, int, void* user) {
    SecondaryBodyCreateData* data = static_cast<SecondaryBodyCreateData*>(user);
    sub_140ab7e60(data->info.m_shape);
    delete data;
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
    if (data->destroy) {
        // `delete this` with the destructor in place, which the game calls in other files.
        SecondaryBody* body = this;
        if (body) {
            body->Release(0, 0);
            if (body->m_shape) {
                sub_140ab7e60(body->m_shape);
                body->m_shape = nullptr;
            }
            operator delete(body);
        }
    }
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

void SecondaryBody::OnRemove(MapPhysicsWorld* physics, int, void* user) {
    MapPhysicsWorld* world = physics;
    BodyHandle id = static_cast<IdData*>(user)->id;
    if (!id.IsValid()) id = m_id;
    if (IsBodyInSimulation(world, id)) sub_140c815a0(world, &id, 1, 0);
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
    const EmMatrix matrix = Multiply(m_local, *bone);
    {  // the transform takes the place of the copy in the product
        Transform transform;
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
