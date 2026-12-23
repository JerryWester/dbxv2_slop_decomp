// XG::MapConstraint: a joint between two bodies of the loaded maps.
#include "XG/MapConstraint.h"

#include <string.h>

#include <vector>

#include "XG/Heap.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "XG/Monitor.h"

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

using Eva::EmMathConst;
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

void sub_140ab7df0(void* object);        // adds a reference
void sub_140ab94f0(const char** string);  // frees a string of the library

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
    MapConstraintInfo() : flags(0), id(MapConstraint::INVALID_ID) {}

    MapPhysicsPtr data;     // +0x00
    MapBodyId body_a;       // +0x08
    MapBodyId body_b;       // +0x0c
    unsigned short flags;   // +0x10
    MapPhysicsString name;  // +0x18
    unsigned int id;        // +0x20
};
static_assert(sizeof(MapConstraintInfo) == 0x28, "MapConstraintInfo");

MapNode* sub_1403373b0(MapObject* object, const char* name);  // finds a node

// Joints to delete at the next update.
extern std::vector<MapConstraint*> g_1415877f8;
extern Monitor g_141587810;

MapConstraint::MapConstraint(MapPhysicsWorld* physics, MapNode* node, const MapProperties* properties)
    : m_physics(physics), m_node(node), m_properties(properties), m_id(INVALID_ID) {
    QueueDelete();
}

void MapConstraint::OnRemoved(unsigned int id) {
    if (m_id == id) {
        m_id = INVALID_ID;
        QueueDelete();
    }
}

void MapConstraint::OnBroken(unsigned int id) {
    if (m_id == id) {
        m_id = INVALID_ID;
        QueueDelete();
    }
}

void MapConstraint::OnDestroyed(unsigned int id) {
    if (m_id == id) m_id = INVALID_ID;
}

void MapConstraint::Create(MapBodyId body_a, MapBodyId body_b, void* data, int deferred) {
    float limit = GetMapFloat(m_properties, "Max Impulse", 0.0f);
    if (!(limit > 0.0f)) {
        MapConstraintInfo info;
        info.body_a = body_a;
        info.body_b = body_b;
        info.data = data;
        info.flags = 0x41;
        if (deferred) {
            m_physics->QueueConstraint(info, this, &m_id);
        } else {
            MapConstraintId id = m_physics->AddConstraint(info);
            m_id = id.value;
            m_physics->SetConstraintOwner(id.value, this);
        }
        sub_140ab7e60(data);
    } else {
        MapBreakableConstraintData* breakable = new MapBreakableConstraintData(data);
        sub_140ab7e60(data);
        breakable->SetLimit(limit);
        MapConstraintInfo info;
        info.body_a = body_a;
        info.body_b = body_b;
        info.data = breakable;
        info.flags = 0x41;
        if (deferred) {
            m_physics->QueueConstraint(info, this, &m_id);
        } else {
            MapConstraintId id = m_physics->AddConstraint(info);
            m_id = id.value;
            m_physics->SetConstraintOwner(id.value, this);
        }
        sub_140ab7e60(breakable);
    }
}

static inline EmVector TransformPoint(const EmVector& point, const EmMatrix& matrix) {
    EmVector result;
    result.v = _mm_mul_ps(_mm_set1_ps(point.x), matrix.r[0]);
    result.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.y), matrix.r[1]), result.v);
    result.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.z), matrix.r[2]), result.v);
    result.v = _mm_add_ps(matrix.r[3], result.v);
    return result;
}

int MapConstraint::GetBodies(MapNode** node_a, MapNode** node_b, MapBodyId* body_a, MapBodyId* body_b,
                             EmVector* position_a, EmVector* position_b) const {
    MapWorld* world = m_node->m_object->m_world;
    *node_a = m_node;
    *position_a = GetMapVector(m_properties, "PositionA", EmMathConst::vZero);
    while (!(*node_a)->m_physics) {
        *position_a = TransformPoint(*position_a, (*node_a)->m_to_parent);
        *node_a = (*node_a)->m_parent;
        if (!*node_a || !(*node_a)->m_breakable) return 0;
    }
    if (!(*node_a)->IsShown()) return 0;
    *body_a = (*node_a)->m_body;
    if (!body_a->IsValid() || (*node_a)->m_breakable) *body_a = (*node_a)->m_break_body;
    if (!body_a->IsValid()) return 0;

    const char* object_name = GetMapString(m_properties, "Object", "");
    MapObject* object = (*node_a)->m_object;
    if (strcmp(object_name, "@self") != 0) object = world->FindObject(object_name);
    if (!object || object->m_unknown048 != 1) return 0;
    const char* node_name = GetMapString(m_properties, "Node", "");
    *node_b = strcmp(node_name, "@parent") == 0 ? (*node_a)->m_parent : sub_1403373b0(object, node_name);
    if (!*node_b) return 0;

    *position_b = GetMapVector(m_properties, "PositionB", EmMathConst::vZero);
    while (!(*node_b)->m_physics) {
        *position_b = TransformPoint(*position_b, (*node_b)->m_to_parent);
        *node_b = (*node_b)->m_parent;
        if (!*node_b || !(*node_b)->m_breakable) return 0;
    }
    if (!(*node_b)->IsShown()) return 0;
    *body_b = (*node_b)->m_body;
    if (!body_b->IsValid() || (*node_b)->m_breakable) *body_b = (*node_b)->m_break_body;
    return body_b->IsValid();
}

void MapConstraint::QueueDelete() {
    MonitorLock lock(g_141587810);
    g_1415877f8.push_back(this);
}

}  // namespace XG
