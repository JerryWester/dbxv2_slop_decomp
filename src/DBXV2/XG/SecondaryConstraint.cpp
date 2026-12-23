// The call of HeapAlloc in Create sits in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/SecondaryConstraint.h"
#include "XG/HavokCommand.h"
#include "XG/HeapManager.h"
#include "XG/SecondaryBody.h"

#include <math.h>

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

using Eva::EmMatrix;
using Eva::EmVector;

// What the physics library gives; the same as in MapConstraint.cpp.
struct MapPhysicsAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
};
struct MapPhysicsThreadMemory {
    unsigned char m_unknown00[0x58];
    MapPhysicsAllocator* m_heap;  // +0x58
};
extern unsigned long g_1418873e4;  // TLS index

void sub_140ab7df0(void* object);         // adds a reference
void sub_140ab94f0(const char** string);  // frees a string of the library
void sub_140c830e0(MapPhysicsWorld* physics, unsigned int* ids, int num, int arg4);  // removes joints

// Wraps joint data so that the joint breaks above a limit.
struct MapBreakableConstraintData {
    static void* operator new(size_t size) {
        MapPhysicsThreadMemory* memory = static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4));
        return memory->m_heap->BlockAlloc(static_cast<int>(size));
    }
    static void operator delete(void*, size_t) {}
    explicit MapBreakableConstraintData(void* data);  // 0x140cb1660
    void SetLimit(float limit);                       // 0x140cb16a0

    unsigned char m_unknown00[0x28];
};

// What a call of the library gives back.
struct MapPhysicsResult {
    MapPhysicsResult() {}

    int value;
};
// Joint data of the library, one class for each kind, as in MapConstraint.cpp.
struct MapConstraintData {
    static void* operator new(size_t size) {
        MapPhysicsThreadMemory* memory = static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4));
        return memory->m_heap->BlockAlloc(static_cast<int>(size));
    }
    static void operator delete(void*, size_t) {}

    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void SetMethod(int method);                     // [14]. GUESS: name
    virtual MapPhysicsResult SetStabilization(float value);  // [15]. GUESS: name

    unsigned char m_unknown08[0x18];
};
static_assert(sizeof(MapConstraintData) == 0x20, "MapConstraintData");
// hkpBallAndSocketConstraintData
struct MapBallAndSocketData : MapConstraintData {
    MapBallAndSocketData();                                                // 0x140c70b90
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b);

    unsigned char m_unknown20[0x50];
};
static_assert(sizeof(MapBallAndSocketData) == 0x70, "allocation size");
// Keeps the distance of two points between two values.
struct MapStiffSpringData : MapConstraintData {
    MapStiffSpringData();  // 0x140c70f00
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, float length) {
        m_pivot_a = pivot_a;
        m_pivot_b = pivot_b;
        m_min_length = length;
        m_max_length = length;
    }

    unsigned char m_unknown20[0x10];
    MapVector4 m_pivot_a;  // +0x30
    MapVector4 m_pivot_b;  // +0x40
    unsigned char m_unknown50[0x20];
    float m_min_length;  // +0x70
    float m_max_length;  // +0x74
    unsigned char m_unknown78[8];
};
static_assert(sizeof(MapStiffSpringData) == 0x80, "allocation size");
// hkpHingeConstraintData
struct MapHingeData : MapConstraintData {
    MapHingeData();  // 0x140c710e0
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, const MapVector4& axis_a,
                       const MapVector4& axis_b);

    unsigned char m_unknown20[0xc0];
};
static_assert(sizeof(MapHingeData) == 0xe0, "allocation size");
// hkpLimitedHingeConstraintData
struct MapLimitedHingeData : MapConstraintData {
    MapLimitedHingeData();  // 0x140c718c0
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, const MapVector4& axis_a,
                       const MapVector4& axis_b, const MapVector4& perp_a, const MapVector4& perp_b);
    void SetMin(float angle) { m_min = angle; }
    void SetMax(float angle) { m_max = angle; }
    void SetFriction(float friction) { m_friction = friction; }
    void SetUnknown100(float value) { m_unknown100 = value; }

    unsigned char m_unknown20[0xc8];
    float m_friction;  // +0xe8, GUESS
    unsigned char m_unknownec[0xc];
    float m_min;         // +0xf8, radians
    float m_max;         // +0xfc
    float m_unknown100;  // GUESS: how fast it goes back between the limits
    unsigned char m_unknown104[0x2c];
};
static_assert(sizeof(MapLimitedHingeData) == 0x130, "allocation size");
// hkpRagdollConstraintData
struct MapRagdollData : MapConstraintData {
    MapRagdollData();  // 0x140c721d0
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, const MapVector4& plane_a,
                       const MapVector4& plane_b, const MapVector4& twist_a, const MapVector4& twist_b);
    void sub_140c72850(bool arg);
    void sub_140c72930(float friction);
    void SetTwistMin(float angle) { m_twist_min = angle; }
    void SetTwistMax(float angle) { m_twist_max = angle; }
    void SetPlaneMin(float angle) { m_plane_min = angle; }
    void SetPlaneMax(float angle) { m_plane_max = angle; }
    void SetConeMax(float angle) { m_cone_max = angle; }
    void SetUnknown140(float value) {
        m_unknown140 = value;
        m_unknown160 = value;
        m_unknown180 = value;
    }

    unsigned char m_unknown20[0x118];
    float m_twist_min;   // +0x138, radians
    float m_twist_max;   // +0x13c
    float m_unknown140;  // the same as in the limited hinge, for each limit
    unsigned char m_unknown144[0x18];
    float m_cone_max;    // +0x15c
    float m_unknown160;
    unsigned char m_unknown164[0x14];
    float m_plane_min;   // +0x178
    float m_plane_max;   // +0x17c
    float m_unknown180;
    unsigned char m_unknown184[0x1c];
};
static_assert(sizeof(MapRagdollData) == 0x1a0, "allocation size");

// A reference to a counted object of the library.
struct MapPhysicsPtr {
    MapPhysicsPtr() : object(nullptr) {}
    ~MapPhysicsPtr() {
        if (object) sub_140ab7e60(object);
    }
    MapPhysicsPtr& operator=(void* new_object) {
        if (new_object) sub_140ab7df0(new_object);
        if (object) sub_140ab7e60(object);
        object = new_object;
        return *this;
    }

    void* object;
};
// A string of the library.
struct MapPhysicsString {
    MapPhysicsString() : text(nullptr) {}
    ~MapPhysicsString() { sub_140ab94f0(&text); }

    const char* text;
};

// What the world needs to add a joint.
struct MapConstraintInfo {
    MapConstraintInfo() : flags(0), id(SecondaryConstraint::INVALID_ID) {}

    MapPhysicsPtr data;     // +0x00
    MapBodyId body_a;       // +0x08
    MapBodyId body_b;       // +0x0c
    unsigned short flags;   // +0x10
    MapPhysicsString name;  // +0x18
    unsigned int id;        // +0x20
};
static_assert(sizeof(MapConstraintInfo) == 0x28, "MapConstraintInfo");

namespace {

enum { CONSTRAINT_DISABLED = 4 };  // GUESS: name

// What the queued creation of a joint needs.
struct CreateData {
    SecondaryBody* body_a;
    SecondaryBody* body_b;
    MapConstraintInfo info;  // +0x10
};
static_assert(sizeof(CreateData) == 0x38, "allocation size");

inline bool IsBody(const MapPhysicsWorld* world, MapBodyId id) {
    const unsigned int index = id.value & 0xffffff;
    return index != 0xffffff && index < world->m_body_num && (world->m_bodies[index].m_flags & 3) &&
           world->m_bodies[index].m_id == id.value;
}
inline bool IsBodyInSimulation(const MapPhysicsWorld* world, MapBodyId id) {
    return IsBody(world, id) && world->m_bodies[id.value & 0xffffff].m_unknown78 != -1;
}
// Whether the joint is disabled or has both of its bodies.
inline bool IsUsed(const MapPhysicsConstraint& constraint) {
    return (constraint.m_flags & CONSTRAINT_DISABLED) ||
           (constraint.m_bodies[0].IsValid() && constraint.m_bodies[1].IsValid());
}
inline bool IsConstraint(const MapConstraintTable* table, unsigned int id) {
    return id != SecondaryConstraint::INVALID_ID && id < table->m_num && IsUsed(table->m_constraints[id]);
}
inline void EnableJoint(MapPhysicsConstraint& constraint) { constraint.m_flags &= ~CONSTRAINT_DISABLED; }
inline void DisableJoint(MapPhysicsConstraint& constraint) { constraint.m_flags |= CONSTRAINT_DISABLED; }
inline void* ToUser(unsigned int id) { return reinterpret_cast<void*>(static_cast<size_t>(id)); }
inline unsigned int ToId(void* user) { return static_cast<unsigned int>(reinterpret_cast<size_t>(user)); }

const float DEGREE = 0.0174532924f;

inline MapVector4 ToPhysics(float x, float y, float z) {
    MapVector4 result;
    result.v = _mm_setr_ps(x, y, z, 0.0f);
    return result;
}
inline MapVector4 ToPhysics(const float* v, const EmVector& scale) {
    MapVector4 result;
    result.v = _mm_setr_ps(scale.x * v[0], scale.y * v[1], scale.z * v[2], 0.0f);
    return result;
}
inline EmVector ToVector(const float* v, const EmVector& scale) {
    return EmVector(scale.x * v[0], scale.y * v[1], scale.z * v[2], 0.0f);
}
inline EmVector Scale(EmVector v, float factor) {
    v.v = _mm_mul_ps(_mm_set1_ps(factor), v.v);
    return v;
}
inline EmVector TransformPoint(const EmVector& v, const EmMatrix& m) {
    const EmVector z = Scale(m.Row(2), v.z);
    const EmVector y = Scale(m.Row(1), v.y);
    EmVector sum = Scale(m.Row(0), v.x);
    sum.v = _mm_add_ps(sum.v, y.v);
    sum.v = _mm_add_ps(sum.v, z.v);
    EmVector result = m.Row(3);
    result.v = _mm_add_ps(result.v, sum.v);
    return result;
}

}  // namespace

SecondaryConstraint::SecondaryConstraint(MapPhysicsWorld* world, SecondaryBody* body_a, SecondaryBody* body_b,
                                         const SecondaryConstraintParam* param, int deferred)
    : m_world(world), m_id(INVALID_ID), m_created(0), m_enabled(0) {
    const int kind = param->kind;
    Release(deferred);
    if (kind >= 0 && kind < 14 && s_create[kind]) s_create[kind](this, body_a, body_b, param, deferred);
}

void SecondaryConstraint::Enable(int deferred) {
    if (m_enabled) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryConstraint::OnEnable, ToUser(m_id));
        m_enabled = 1;
    } else if (IsConstraint(m_world->m_constraints, m_id)) {
        EnableJoint(m_world->m_constraints->m_constraints[m_id]);
        m_enabled = 1;
    }
}

void SecondaryConstraint::OnEnable(MapPhysicsWorld* world, int, void* user) {
    unsigned int id = ToId(user);
    if (id == INVALID_ID) id = m_id;
    if (IsConstraint(world->m_constraints, id)) EnableJoint(world->m_constraints->m_constraints[id]);
}

void SecondaryConstraint::OnConstraintRemoved(unsigned int id) {
    if (m_id == id) {
        m_id = INVALID_ID;
        m_created = 0;
        m_enabled = 0;
        sub_140c830e0(m_world, &id, 1, 0);
    }
}

void SecondaryConstraint::OnBodyRemoved(unsigned int id) {
    if (m_id == id) {
        const MapPhysicsConstraint& constraint = m_world->m_constraints->m_constraints[id];
        if (!IsBodyInSimulation(m_world, constraint.m_bodies[0]) ||
            !IsBodyInSimulation(m_world, constraint.m_bodies[1])) {
            m_id = INVALID_ID;
            m_created = 0;
            m_enabled = 0;
            sub_140c830e0(m_world, &id, 1, 0);
        }
    }
}

void SecondaryConstraint::Create(SecondaryBody* body_a, SecondaryBody* body_b, void* data,
                                 const SecondaryConstraintParam* param, int deferred) {
    float limit = param->limit;
    CreateData* create = new CreateData;
    if (!(limit > 0.0f)) {
        create->info.data = data;
        create->info.flags = 0x45;
        sub_140ab7e60(data);
    } else {
        MapBreakableConstraintData* breakable = new MapBreakableConstraintData(data);
        sub_140ab7e60(data);
        breakable->SetLimit(limit);
        create->info.data = breakable;
        create->info.flags = 0x45;
        sub_140ab7e60(breakable);
    }
    create->info.body_a = body_a->m_id;
    create->info.body_b = body_b->m_id;
    if (deferred) {
        create->body_a = body_a;
        create->body_b = body_b;
        MapPhysicsWorld* world = m_world;
        HavokCallbackCommand command(world, 0,
                                     new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryConstraint>(
                                         this, &SecondaryConstraint::OnCreate, &SecondaryConstraint::FreeCommandData),
                                     create);
        HavokTaggedCommand* slot = static_cast<HavokTaggedCommand*>(world->AllocCommand(9));
        if (slot) {
            slot->tag = 0x80000008;
            slot->body = command;
        }
    } else {
        m_id = m_world->AddConstraint(create->info).value;
        m_world->SetConstraintOwner(m_id, this);
        delete create;
    }
    m_created = 1;
}

void SecondaryConstraint::OnCreate(MapPhysicsWorld* world, int, void* user) {
    CreateData* create = static_cast<CreateData*>(user);
    if (!create->info.body_a.IsValid()) create->info.body_a = create->body_a->m_id;
    if (!create->info.body_b.IsValid()) create->info.body_b = create->body_b->m_id;
    if (IsBody(world, create->info.body_a) && IsBody(world, create->info.body_b)) {
        m_id = world->AddConstraint(create->info).value;
        world->SetConstraintOwner(m_id, this);
    }
}

void SecondaryConstraint::FreeCommandData(MapPhysicsWorld*, int, void* user) {
    delete static_cast<CreateData*>(user);
}

void SecondaryConstraint::Destroy(int deferred) {
    if (deferred && m_created) {
        QueueHavokCallback(m_world, 0, this, &SecondaryConstraint::OnRelease, ToUser(m_id),
                           &SecondaryConstraint::DeleteSelf);
        m_id = INVALID_ID;
        m_created = 0;
        m_enabled = 0;
    } else {
        delete this;
    }
}

void SecondaryConstraint::OnEvent(const void*, const HavokConstraintEvent* event) {
    switch (event->m_type) {
        case HavokConstraintEvent::REMOVED_BODY:
            OnBodyRemoved(event->m_id);
            break;
        case HavokConstraintEvent::REMOVED:
            OnConstraintRemoved(event->m_id);
            break;
    }
}

void SecondaryConstraint::Release(int deferred) {
    if (!m_created) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryConstraint::OnRelease, ToUser(m_id));
    } else {
        if (m_id == INVALID_ID) return;
        if (IsConstraint(m_world->m_constraints, m_id)) {
            if (m_enabled) {
                if (IsConstraint(m_world->m_constraints, m_id)) DisableJoint(m_world->m_constraints->m_constraints[m_id]);
                m_enabled = 0;
            }
            sub_140c830e0(m_world, &m_id, 1, 0);
        }
    }
    m_id = INVALID_ID;
    m_created = 0;
    m_enabled = 0;
}

void SecondaryConstraint::OnRelease(MapPhysicsWorld* world, int, void* user) {
    unsigned int id = ToId(user);
    if (id == INVALID_ID) id = m_id;
    if (IsConstraint(world->m_constraints, id)) sub_140c830e0(world, &id, 1, 0);
}

void SecondaryConstraint::Disable(int deferred) {
    if (!m_enabled) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryConstraint::OnDisable, ToUser(m_id));
        m_enabled = 0;
    } else {
        if (IsConstraint(m_world->m_constraints, m_id)) DisableJoint(m_world->m_constraints->m_constraints[m_id]);
        m_enabled = 0;
    }
}

void SecondaryConstraint::OnDisable(MapPhysicsWorld* world, int, void* user) {
    unsigned int id = ToId(user);
    if (id == INVALID_ID) id = m_id;
    if (IsConstraint(world->m_constraints, id)) DisableJoint(world->m_constraints->m_constraints[id]);
}

void SecondaryConstraint::DeleteSelf(MapPhysicsWorld*, int, void*) {
    delete this;
}

// Kind 0: the two points stay together.
void SecondaryConstraint::CreateBall(SecondaryConstraint* self, SecondaryBody* body_a, SecondaryBody* body_b,
                                     const SecondaryConstraintParam* param, int deferred) {
    MapBallAndSocketData* data = new MapBallAndSocketData;
    data->SetMethod(1);
    EmVector scale_a;
    EmVector scale_b;
    body_a->GetScale(&scale_a.x);
    body_b->GetScale(&scale_b.x);
    data->SetInBodySpace(ToPhysics(param->pivot[0], scale_a), ToPhysics(param->pivot[1], scale_b));
    data->SetStabilization(param->stabilization);
    self->Create(body_a, body_b, data, param, deferred);
}

// Kind 1: the two points keep a distance; below 0 it is the one they have now.
void SecondaryConstraint::CreateDistance(SecondaryConstraint* self, SecondaryBody* body_a, SecondaryBody* body_b,
                                         const SecondaryConstraintParam* param, int deferred) {
    EmVector scale_a;
    EmVector scale_b;
    body_a->GetScale(&scale_a.x);
    body_b->GetScale(&scale_b.x);
    float distance = param->numbers[0];
    if (distance < 0.0f) {
        EmMatrix matrix_a;
        EmMatrix matrix_b;
        body_a->GetMatrix(&matrix_a);
        body_b->GetMatrix(&matrix_b);
        const EmVector pivot_a = ToVector(param->pivot[0], scale_a);
        const EmVector pivot_b = ToVector(param->pivot[1], scale_b);
        const EmVector point_a = TransformPoint(pivot_a, matrix_a);
        const EmVector point_b = TransformPoint(pivot_b, matrix_b);
        const EmVector way = point_a - point_b;
        distance = sqrtf(way.x * way.x + way.y * way.y + way.z * way.z);
    }
    MapStiffSpringData* data = new MapStiffSpringData;
    data->SetMethod(1);
    data->SetInBodySpace(
        ToPhysics(scale_a.x * param->pivot[0][0], scale_a.y * param->pivot[0][1], scale_a.z * param->pivot[0][2]),
        ToPhysics(scale_b.x * param->pivot[1][0], scale_b.y * param->pivot[1][1], scale_b.z * param->pivot[1][2]),
        distance);
    data->SetStabilization(param->stabilization);
    self->Create(body_a, body_b, data, param, deferred);
}

// Kind 2: turns about one axis.
void SecondaryConstraint::CreateHinge(SecondaryConstraint* self, SecondaryBody* body_a, SecondaryBody* body_b,
                                      const SecondaryConstraintParam* param, int deferred) {
    const MapVector4 axis_a = ToPhysics(param->axis[0][0], param->axis[0][1], param->axis[0][2]);
    const MapVector4 axis_b = ToPhysics(param->axis[1][0], param->axis[1][1], param->axis[1][2]);
    MapHingeData* data = new MapHingeData;
    data->SetMethod(1);
    EmVector scale_a;
    EmVector scale_b;
    body_a->GetScale(&scale_a.x);
    body_b->GetScale(&scale_b.x);
    data->SetInBodySpace(ToPhysics(param->pivot[0], scale_a), ToPhysics(param->pivot[1], scale_b), axis_a, axis_b);
    data->SetStabilization(param->stabilization);
    self->Create(body_a, body_b, data, param, deferred);
}

// Kind 3: turns about one axis between two angles.
void SecondaryConstraint::CreateLimitedHinge(SecondaryConstraint* self, SecondaryBody* body_a, SecondaryBody* body_b,
                                             const SecondaryConstraintParam* param, int deferred) {
    const MapVector4 axis_a = ToPhysics(param->axis[0][0], param->axis[0][1], param->axis[0][2]);
    const MapVector4 axis_b = ToPhysics(param->axis[1][0], param->axis[1][1], param->axis[1][2]);
    const MapVector4 perp_a = ToPhysics(param->second_axis[0][0], param->second_axis[0][1], param->second_axis[0][2]);
    const MapVector4 perp_b = ToPhysics(param->second_axis[1][0], param->second_axis[1][1], param->second_axis[1][2]);
    MapLimitedHingeData* data = new MapLimitedHingeData;
    data->SetMethod(1);
    EmVector scale_a;
    EmVector scale_b;
    body_a->GetScale(&scale_a.x);
    body_b->GetScale(&scale_b.x);
    data->SetInBodySpace(ToPhysics(param->pivot[0], scale_a), ToPhysics(param->pivot[1], scale_b), axis_a, axis_b, perp_a,
                        perp_b);
    data->SetMin(param->limits[1] * DEGREE);
    data->SetMax(param->limits[0] * DEGREE);
    data->SetFriction(param->limits[2]);
    data->SetUnknown100(param->limits[3]);
    data->SetStabilization(param->stabilization);
    self->Create(body_a, body_b, data, param, deferred);
}

// Kind 6: the joint of a limb, with limits for its twist and its swing.
void SecondaryConstraint::CreateRagdoll(SecondaryConstraint* self, SecondaryBody* body_a, SecondaryBody* body_b,
                                        const SecondaryConstraintParam* param, int deferred) {
    const MapVector4 axis_a = ToPhysics(param->axis[0][0], param->axis[0][1], param->axis[0][2]);
    const MapVector4 axis_b = ToPhysics(param->axis[1][0], param->axis[1][1], param->axis[1][2]);
    const MapVector4 perp_a = ToPhysics(param->second_axis[0][0], param->second_axis[0][1], param->second_axis[0][2]);
    const MapVector4 perp_b = ToPhysics(param->second_axis[1][0], param->second_axis[1][1], param->second_axis[1][2]);
    MapRagdollData* data = new MapRagdollData;
    data->SetMethod(1);
    EmVector scale_a;
    EmVector scale_b;
    body_a->GetScale(&scale_a.x);
    body_b->GetScale(&scale_b.x);
    data->SetInBodySpace(ToPhysics(param->pivot[0], scale_a), ToPhysics(param->pivot[1], scale_b), perp_a, perp_b, axis_a,
                        axis_b);
    data->SetTwistMin(param->limits[1] * DEGREE);
    data->SetTwistMax(param->limits[0] * DEGREE);
    data->SetPlaneMin(param->kind6.swing[1] * DEGREE);
    data->SetPlaneMax(param->kind6.swing[0] * DEGREE);
    data->SetConeMax(param->kind6.swing[2] * DEGREE);
    data->sub_140c72850(param->kind6.unknown70 != 0);
    data->sub_140c72930(param->limits[2]);
    data->SetUnknown140(param->limits[3]);
    data->SetStabilization(param->stabilization);
    self->Create(body_a, body_b, data, param, deferred);
}

}  // namespace XG
