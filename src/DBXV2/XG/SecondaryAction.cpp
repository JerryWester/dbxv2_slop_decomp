// The call of HeapAlloc in the constructor sits in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/SecondaryAction.h"
#include "XG/HavokCommand.h"
#include "XG/HeapManager.h"
#include "XG/SecondaryBody.h"

#include <math.h>

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

using Eva::EmMatrix;
using Eva::EmVector;

// What the physics library gives, as far as it is used here. Sizes and offsets
// only; the types stay opaque.
struct MapPhysicsAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
};
struct MapPhysicsThreadMemory {
    unsigned char m_unknown00[0x58];
    MapPhysicsAllocator* m_heap;  // +0x58
};
extern unsigned long g_1418873e4;  // TLS index

// hknpSpringAction, by the RTTI of the library.
struct MapSpringAction : SecondaryHavokAction {
    static void* operator new(size_t size) {
        MapPhysicsThreadMemory* memory = static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4));
        return memory->m_heap->BlockAlloc(static_cast<int>(size));
    }
    static void operator delete(void*, size_t) {}

    MapSpringAction(BodyHandle body_a, BodyHandle body_b);                                      // 0x140cb02f0
    void sub_140cb03f0(const MapVector4& pivot_a, const MapVector4& pivot_b, float length);

    unsigned char m_unknown00[0x10];
    void* m_user_data;  // +0x10
    unsigned char m_unknown18[0x3c];
    float m_strength;       // +0x54
    float m_damping;        // +0x58
    bool m_on_compression;  // +0x5c
    bool m_on_extension;    // +0x5d
};
static_assert(sizeof(MapSpringAction) == 0x60, "allocation size");

inline EmVector ToVector(const float* v, const EmVector& scale) {
    return EmVector(scale.x * v[0], scale.y * v[1], scale.z * v[2], 0.0f);
}
inline MapVector4 ToPhysics(const EmVector& v) {
    MapVector4 result;
    result.v = _mm_setr_ps(v.x, v.y, v.z, 0.0f);
    return result;
}
// A body starts with its transform.
inline const float (*GetTransform(const MapPhysicsWorld* world, BodyHandle id))[4] {
    return reinterpret_cast<const float(*)[4]>(&world->m_bodies[id.value & 0xffffff]);
}
inline void GetMatrix(EmMatrix* matrix, const float (*transform)[4]) {
    matrix->m[0][0] = transform[0][0];
    matrix->m[0][1] = transform[0][1];
    matrix->m[0][2] = transform[0][2];
    matrix->m[0][3] = 0.0f;
    matrix->m[1][0] = transform[1][0];
    matrix->m[1][1] = transform[1][1];
    matrix->m[1][2] = transform[1][2];
    matrix->m[1][3] = 0.0f;
    matrix->m[2][0] = transform[2][0];
    matrix->m[2][1] = transform[2][1];
    matrix->m[2][2] = transform[2][2];
    matrix->m[2][3] = 0.0f;
    matrix->m[3][0] = transform[3][0];
    matrix->m[3][1] = transform[3][1];
    matrix->m[3][2] = transform[3][2];
    matrix->m[3][3] = 1.0f;
}
inline EmVector TransformPoint(EmVector v, const EmMatrix& m) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                          m.r[3]);
    return result;
}
inline float GetLength(const EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }

SecondaryAction::SecondaryAction(MapPhysicsWorld* world, SecondaryBody* body_a, SecondaryBody* body_b, const SecondaryActionParam* param,
                                 int deferred)
    : m_action(nullptr), m_world(world), m_created(0), m_added(0) {
    const int kind = param->kind;
    if (deferred) {
        CreateData* data = new CreateData;
        data->action = m_action;
        data->body_a = body_a;
        data->body_b = body_b;
        data->param = *param;
        MapPhysicsWorld* target = m_world;
        HavokCallbackCommand command(target, 0,
                                     new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<SecondaryAction>(
                                         this, &SecondaryAction::OnCreate, &SecondaryAction::FreeCommandData),
                                     data);
        HavokTaggedCommand* slot = static_cast<HavokTaggedCommand*>(target->AllocCommand(9));
        if (slot) {
            slot->tag = 0x80000008;
            slot->body = command;
        }
        m_created = 1;
        m_added = 0;
        m_action = nullptr;
    } else {
        if (kind >= 0 && kind < 1 && s_create[kind]) {
            s_create[kind](this, body_a, body_b, param, 0);
            m_created = 1;
        } else {
            m_created = 1;
        }
    }
}

void SecondaryAction::OnRemoved(void* action) {
    if (m_action == action) m_world = nullptr;
}

void SecondaryAction::Add(int deferred) {
    if (!m_created || m_added) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryAction::OnAdd, m_action);
        m_added = 1;
    } else if (m_action) {
        m_world->m_actions->Add(m_action);
        m_added = 1;
    }
}

void SecondaryAction::OnAdd(MapPhysicsWorld* world, int, void* user) {
    SecondaryHavokAction* action = static_cast<SecondaryHavokAction*>(user);
    if (!action) action = m_action;
    if (action) world->m_actions->Add(action);
}

void SecondaryAction::OnCreate(MapPhysicsWorld* world, int, void* user) {
    CreateData* data = static_cast<CreateData*>(user);
    SecondaryHavokAction* action = data->action;
    const int kind = data->param.kind;
    if (!action) {
        action = m_action;
        m_action = nullptr;
    }
    if (action) {
        world->m_actions->Remove(action);
        action->RemoveReference();
    }
    if (kind >= 0 && kind < 1 && s_create[kind]) {
        s_create[kind](this, data->body_a, data->body_b, &data->param, 0);
    }
}

void SecondaryAction::FreeCommandData(MapPhysicsWorld*, int, void* data) {
    delete static_cast<CreateData*>(data);
}

void SecondaryAction::Destroy(int deferred) {
    if (deferred && m_created) {
        QueueHavokCallback(m_world, 0, this, &SecondaryAction::OnDestroy, m_action, &SecondaryAction::DeleteSelf);
        m_action = nullptr;
        m_created = 0;
        m_added = 0;
    } else {
        delete this;
    }
}

void SecondaryAction::OnDestroy(MapPhysicsWorld* world, int, void* user) {
    SecondaryHavokAction* action = static_cast<SecondaryHavokAction*>(user);
    if (!action) action = m_action;
    if (action) {
        world->m_actions->Remove(action);
        action->RemoveReference();
    }
}

void SecondaryAction::Remove(int deferred) {
    if (!m_added) return;
    if (deferred) {
        QueueHavokCallback(m_world, 0, this, &SecondaryAction::OnRemove, m_action);
        m_added = 0;
    } else if (m_action) {
        m_world->m_actions->Remove(m_action);
        m_added = 0;
    }
}

void SecondaryAction::OnRemove(MapPhysicsWorld* world, int, void* user) {
    SecondaryHavokAction* action = static_cast<SecondaryHavokAction*>(user);
    if (!action) action = m_action;
    if (action) world->m_actions->Remove(action);
}

void SecondaryAction::DeleteSelf(MapPhysicsWorld*, int, void*) {
    delete this;
}

// Kind 0: a spring between a point of each body. For the present distance the
// game hands the points over in the space of the world.
void SecondaryAction::CreateSpring(SecondaryAction* self, SecondaryBody* body_a, SecondaryBody* body_b,
                                   const SecondaryActionParam* param, int) {
    MapSpringAction* action = new MapSpringAction(body_a->GetHandle(), body_b->GetHandle());
    EmVector scale_a;
    EmVector scale_b;
    body_a->GetScale(&scale_a.x);
    body_b->GetScale(&scale_b.x);
    EmVector pivot_a = ToVector(param->pivot[0], scale_a);
    EmVector pivot_b = ToVector(param->pivot[1], scale_b);
    float length = param->length;
    if (length < 0.0f) {
        EmMatrix matrix_a;
        EmMatrix matrix_b;
        GetMatrix(&matrix_a, GetTransform(self->m_world, body_a->GetHandle()));
        GetMatrix(&matrix_b, GetTransform(self->m_world, body_b->GetHandle()));
        pivot_a = TransformPoint(pivot_a, matrix_a);
        pivot_b = TransformPoint(pivot_b, matrix_b);
        length = GetLength(pivot_a - pivot_b);
    } else {
        length *= (scale_a.x + scale_b.x + scale_a.y + scale_b.y + scale_a.z + scale_b.z) / 6.0f;
    }
    action->sub_140cb03f0(ToPhysics(pivot_a), ToPhysics(pivot_b), length);
    const float mass = (body_a->GetMassFactor() + body_b->GetMassFactor()) * 0.5f;
    action->m_strength = mass * param->strength;
    action->m_damping = mass * param->damping;
    action->m_on_compression = param->on_compression != 0;
    action->m_on_extension = param->on_extension != 0;
    action->m_user_data = self;
    self->m_action = action;
}

}  // namespace XG
