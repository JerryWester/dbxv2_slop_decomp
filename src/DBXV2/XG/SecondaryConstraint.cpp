// The call of HeapAlloc in Create sits in a terminate region (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/SecondaryConstraint.h"
#include "XG/HeapManager.h"

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

// A body of the secondary motion, as far as it is used here.
struct SecondaryBody {
    unsigned char m_unknown000[0x168];
    MapBodyId m_id;  // +0x168
};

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

}  // namespace XG
