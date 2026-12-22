// XG::MapAction: a spring between two bodies of the loaded maps.
#include "XG/MapAction.h"

#include <math.h>
#include <string.h>

#include "XG/Heap.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"

extern "C" __declspec(dllimport) void* __stdcall TlsGetValue(unsigned long index);

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmVector;

struct MapPhysicsAllocator {
    virtual void vf00();
    virtual void* BlockAlloc(int size);
};
struct MapPhysicsThreadMemory {
    unsigned char m_unknown00[0x58];
    MapPhysicsAllocator* m_heap;  // +0x58
};
extern unsigned long g_1418873e4;  // TLS index

inline void* MapSpring::operator new(size_t size) {
    MapPhysicsThreadMemory* memory = static_cast<MapPhysicsThreadMemory*>(TlsGetValue(g_1418873e4));
    return memory->m_heap->BlockAlloc(static_cast<int>(size));
}

// The actions of the physics world.
struct MapActionId {
    MapActionId() {}

    unsigned int value;
};
struct MapActionTable {
    MapActionId Add(MapSpring* spring);  // 0x140cab080
};

MapNode* sub_1403373b0(MapObject* object, const char* name);  // finds a node

MapAction::MapAction(MapNode* node, const MapProperties* properties)
    : m_node(node), m_properties(properties), m_spring(nullptr) {
    Create();
}

void MapAction::OnRemoved(void* spring) {
    if (m_spring == spring) {
        m_spring = nullptr;
        Create();
    }
}

// The game loads the rows unaligned; a local copy of the matrix gives that.
static inline EmVector ToParent(const EmVector& point, const EmMatrix& matrix) {
    EmMatrix copy = matrix;
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(copy.r[0], _mm_set1_ps(point.x)), _mm_mul_ps(copy.r[1], _mm_set1_ps(point.y))), _mm_mul_ps(copy.r[2], _mm_set1_ps(point.z))), copy.r[3]);
    return result;
}

static inline EmVector ToWorld(const EmVector& point, const EmMatrix& matrix) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.x), matrix.r[0]),
                                                _mm_mul_ps(_mm_set1_ps(point.y), matrix.r[1])),
                                     _mm_mul_ps(_mm_set1_ps(point.z), matrix.r[2])),
                          matrix.r[3]);
    return result;
}

MapSpring* MapAction::Create() {
    if (m_properties->GetKind() != KIND_SPRING) return nullptr;
    Detach();

    MapNode* node_a = m_node;
    EmVector position_a = GetMapVector(m_properties, "PositionA", EmMathConst::vZero);
    while (!node_a->m_physics) {
        position_a = ToParent(position_a, node_a->m_to_parent);
        node_a = node_a->m_parent;
        if (!node_a || !node_a->m_breakable) {
            m_spring = nullptr;
            return nullptr;
        }
    }
    MapBodyId body_a;
    if (node_a->m_body.IsValid()) body_a = node_a->m_body;
    if (!body_a.IsValid() || node_a->m_breakable) body_a = node_a->m_break_body;
    if (!body_a.IsValid() || !node_a->IsShown()) {
        m_spring = nullptr;
        return nullptr;
    }

    const char* object_name = GetMapString(m_properties, "Object", nullptr);
    MapObject* object = m_node->m_object;
    if (strcmp(object_name, "@self") != 0) object = object->m_world->FindObject(object_name);
    if (!object) {
        m_spring = nullptr;
        return nullptr;
    }
    const char* node_name = GetMapString(m_properties, "Node", nullptr);
    MapNode* node_b = strcmp(node_name, "@parent") == 0 ? node_a->m_parent : sub_1403373b0(object, node_name);
    if (!node_b) {
        m_spring = nullptr;
        return nullptr;
    }

    EmVector position_b = GetMapVector(m_properties, "PositionB", EmMathConst::vZero);
    while (!node_b->m_physics) {
        position_b = ToParent(position_b, node_b->m_to_parent);
        node_b = node_b->m_parent;
        if (!node_b || !node_b->m_breakable) {
            m_spring = nullptr;
            return nullptr;
        }
    }
    MapBodyId body_b;
    if (node_b->m_body.IsValid()) body_b = node_b->m_body;
    if (!body_b.IsValid() || node_b->m_breakable) body_b = node_b->m_break_body;
    if (!body_b.IsValid() || !node_b->IsShown()) {
        m_spring = nullptr;
        return nullptr;
    }

    MapSpring* result = nullptr;
    if (m_properties->GetKind() == KIND_SPRING) {
        MapSpring* spring = new MapSpring(body_a, body_b);
        float length = GetMapFloat(m_properties, "Length", -1.0f);
        if (length < 0.0f) {
            // As far as the ends are apart now.
            EmVector distance = ToWorld(position_a, node_a->m_matrix) - ToWorld(position_b, node_b->m_matrix);
            length = sqrtf(distance.x * distance.x + distance.y * distance.y + distance.z * distance.z);
        }
        position_b = EmVector(position_b.x, position_b.y, position_b.z, 0.0f);
        position_a = EmVector(position_a.x, position_a.y, position_a.z, 0.0f);
        spring->SetEnds(position_a, position_b, length);
        spring->m_strength = GetMapFloat(m_properties, "Strength", 0.0f);
        spring->m_damping = GetMapFloat(m_properties, "Damping", 0.0f);
        spring->m_on_compression = GetMapInt(m_properties, "On Compression", 1) != 0;
        spring->m_on_extension = GetMapInt(m_properties, "On Extension", 1) != 0;
        result = spring;
        spring->m_owner = this;
        node_a->m_object->m_world->m_physics->m_actions->Add(spring);
        sub_140ab7e60(spring);
    }
    m_spring = result;
    return result;
}

}  // namespace XG
