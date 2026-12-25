// XG::MapConstraint: a joint between two bodies of the loaded maps.
#include "XG/MapConstraint.h"

#include <math.h>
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

// Joint data of the library, one class for each kind. Opaque but for two virtual functions and the
// fields that are written here.
struct MapPhysicsResult {
    ~MapPhysicsResult() {}

    int value;
};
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

protected:
    MapConstraintData() {}
};
struct MapBallAndSocketData : MapConstraintData {
    MapBallAndSocketData();                                                // 0x140c70b90
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b);  // 0x140c70be0

    unsigned char m_unknown08[0x68];
};
struct MapStiffSpringData : MapConstraintData {
    MapStiffSpringData();  // 0x140c70f00
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, float length) {
        m_pivot_a = pivot_a;
        m_pivot_b = pivot_b;
        m_min_length = length;
        m_max_length = length;
    }

    unsigned char m_unknown08[0x28];
    MapVector4 m_pivot_a;  // +0x30
    MapVector4 m_pivot_b;  // +0x40
    unsigned char m_unknown50[0x20];
    float m_min_length;  // +0x70
    float m_max_length;  // +0x74
    unsigned char m_unknown78[8];
};
struct MapHingeData : MapConstraintData {
    MapHingeData();  // 0x140c710e0
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, const MapVector4& axis_a,
                        const MapVector4& axis_b);  // 0x140c71180

    unsigned char m_unknown08[0xd8];
};
struct MapLimitedHingeData : MapConstraintData {
    MapLimitedHingeData();  // 0x140c718c0
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, const MapVector4& axis_a,
                        const MapVector4& axis_b, const MapVector4& perp_a, const MapVector4& perp_b);  // 0x140c71a20

    unsigned char m_unknown08[0xf0];
    float m_min_angle;  // +0xf8
    float m_max_angle;  // +0xfc
    unsigned char m_unknown100[0x30];
};
struct MapRagdollData : MapConstraintData {
    MapRagdollData();  // 0x140c721d0
    void SetInBodySpace(const MapVector4& pivot_a, const MapVector4& pivot_b, const MapVector4& plane_a,
                        const MapVector4& plane_b, const MapVector4& twist_a, const MapVector4& twist_b);  // 0x140c72610

    unsigned char m_unknown08[0x130];
    float m_twist_min;  // +0x138
    float m_twist_max;  // +0x13c
    unsigned char m_unknown140[0x1c];
    float m_cone_max;  // +0x15c
    unsigned char m_unknown160[0x18];
    float m_plane_min;  // +0x178
    float m_plane_max;  // +0x17c
    unsigned char m_unknown180[0x20];
};
static_assert(sizeof(MapBallAndSocketData) == 0x70 && sizeof(MapStiffSpringData) == 0x80 &&
                  sizeof(MapHingeData) == 0xe0 && sizeof(MapLimitedHingeData) == 0x130 &&
                  sizeof(MapRagdollData) == 0x1a0,
              "joint data");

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

// The library wants 0 in the last part.
static inline MapVector4 ToPhysics(const EmVector& v) {
    MapVector4 result = {_mm_setr_ps(v.x, v.y, v.z, 0.0f)};
    return result;
}

static inline const EmVector& GetPosition(const EmMatrix& matrix) {
    return reinterpret_cast<const EmVector&>(matrix.r[3]);
}
static inline EmVector Subtract(const EmVector& a, const EmVector& b) {
    EmVector result = a;
    result.v = _mm_sub_ps(result.v, b.v);
    return result;
}
static inline EmVector Cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
static inline float Dot(const EmVector& a, const EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float GetLength(const EmVector& v) { return sqrtf(Dot(v, v)); }
static inline void Normalize(EmVector& v) {
    float length = GetLength(v);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}
static inline bool IsEqual(const EmVector& a, const EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
// A row of a matrix, scaled. The copy of the row keeps the order of the sums.
static inline EmVector Scale(const EmVector& row, float scale) {
    EmVector result = row;
    result.v = _mm_mul_ps(result.v, _mm_set1_ps(scale));
    return result;
}
static inline EmVector TransformPoint(const EmVector& point, const EmMatrix& matrix) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(Scale(matrix.Row(0), point.x).v, Scale(matrix.Row(1), point.y).v),
                                     Scale(matrix.Row(2), point.z).v),
                          matrix.r[3]);
    return result;
}

static const float RADIAN = 0.017453292f;

void MapConstraint::CreateBallAndSocket(int deferred) {
    MapNode *node_a, *node_b;
    MapBodyId body_a((MapBodyId::NoInit())), body_b((MapBodyId::NoInit()));
    EmVector position_a, position_b;
    m_id = INVALID_ID;
    if (!GetBodies(&node_a, &node_b, &body_a, &body_b, &position_a, &position_b)) return;
    MapBallAndSocketData* data = new MapBallAndSocketData;
    data->SetMethod(1);
    data->SetInBodySpace(ToPhysics(position_a), ToPhysics(position_b));
    data->SetStabilization(GetMapFloat(m_properties, "Stabilization", 0.0f));
    Create(body_a, body_b, data, deferred);
}

// Keeps two points at a distance; without a length in the map file, the one they have now.
void MapConstraint::CreateStiffSpring(int deferred) {
    MapNode *node_a, *node_b;
    MapBodyId body_a((MapBodyId::NoInit())), body_b((MapBodyId::NoInit()));
    EmVector position_a, position_b;
    m_id = INVALID_ID;
    if (!GetBodies(&node_a, &node_b, &body_a, &body_b, &position_a, &position_b)) return;
    MapStiffSpringData* data = new MapStiffSpringData;
    data->SetMethod(1);
    float length = GetMapFloat(m_properties, "Length", 0.0f);
    if (!(length > 0.0f)) {
        EmVector world_a = TransformPoint(position_a, node_a->m_matrix);
        EmVector world_b = TransformPoint(position_b, node_b->m_matrix);
        length = GetLength(Subtract(world_a, world_b));
    }
    data->SetInBodySpace(ToPhysics(position_a), ToPhysics(position_b), length);
    data->SetStabilization(GetMapFloat(m_properties, "Stabilization", 0.0f));
    Create(body_a, body_b, data, deferred);
}

void MapConstraint::CreateHinge(int deferred) {
    MapNode *node_a, *node_b;
    MapBodyId body_a((MapBodyId::NoInit())), body_b((MapBodyId::NoInit()));
    EmVector position_a, position_b;
    m_id = INVALID_ID;
    if (!GetBodies(&node_a, &node_b, &body_a, &body_b, &position_a, &position_b)) return;
    MapHingeData* data = new MapHingeData;
    data->SetMethod(1);
    EmVector axis_a = GetMapVector(m_properties, "AxisA", EmMathConst::vZero);
    if (IsEqual(axis_a, EmMathConst::vZero)) {
        axis_a = EmMathConst::vY;
    } else {
        Normalize(axis_a);
    }
    EmVector axis_b = GetMapVector(m_properties, "AxisB", EmMathConst::vZero);
    if (IsEqual(axis_b, EmMathConst::vZero)) {
        axis_b = EmMathConst::vY;
    } else {
        Normalize(axis_b);
    }
    data->SetInBodySpace(ToPhysics(position_a), ToPhysics(position_b), ToPhysics(axis_a), ToPhysics(axis_b));
    data->SetStabilization(GetMapFloat(m_properties, "Stabilization", 0.0f));
    Create(body_a, body_b, data, deferred);
}

// Angles in the map file are in degrees.
void MapConstraint::CreateLimitedHinge(int deferred) {
    MapNode *node_a, *node_b;
    MapBodyId body_a((MapBodyId::NoInit())), body_b((MapBodyId::NoInit()));
    EmVector position_a, position_b;
    m_id = INVALID_ID;
    if (!GetBodies(&node_a, &node_b, &body_a, &body_b, &position_a, &position_b)) return;
    MapLimitedHingeData* data = new MapLimitedHingeData;
    data->SetMethod(1);
    EmVector axis_a = GetMapVector(m_properties, "AxisA", EmMathConst::vZero);
    if (IsEqual(axis_a, EmMathConst::vZero)) {
        axis_a = EmMathConst::vY;
    } else {
        Normalize(axis_a);
    }
    EmVector axis_b = GetMapVector(m_properties, "AxisB", EmMathConst::vZero);
    if (IsEqual(axis_b, EmMathConst::vZero)) {
        axis_b = EmMathConst::vY;
    } else {
        Normalize(axis_b);
    }
    EmVector perp_a = GetMapVector(m_properties, "AxisPerpA", EmMathConst::vZero);
    if (IsEqual(perp_a, EmMathConst::vZero)) {
        perp_a = Cross(axis_a, Subtract(GetPosition(node_a->m_matrix), GetPosition(node_b->m_matrix)));
    }
    Normalize(perp_a);
    EmVector perp_b = GetMapVector(m_properties, "AxisPerpB", EmMathConst::vZero);
    if (IsEqual(perp_b, EmMathConst::vZero)) {
        perp_b = Cross(axis_b, Subtract(GetPosition(node_a->m_matrix), GetPosition(node_b->m_matrix)));
    }
    Normalize(perp_b);
    data->SetInBodySpace(ToPhysics(position_a), ToPhysics(position_b), ToPhysics(axis_a), ToPhysics(axis_b),
                         ToPhysics(perp_a), ToPhysics(perp_b));
    float min_angle = GetMapFloat(m_properties, "Min Angle", -180.0f);
    float max_angle = GetMapFloat(m_properties, "Max Angle", 180.0f);
    data->m_min_angle = min_angle * RADIAN;
    data->m_max_angle = max_angle * RADIAN;
    data->SetStabilization(GetMapFloat(m_properties, "Stabilization", 0.0f));
    Create(body_a, body_b, data, deferred);
}

// The joint of a limb: a twist, a cone and a plane limit it.
void MapConstraint::CreateRagdoll(int deferred) {
    MapNode *node_a, *node_b;
    MapBodyId body_a((MapBodyId::NoInit())), body_b((MapBodyId::NoInit()));
    EmVector position_a, position_b;
    m_id = INVALID_ID;
    if (!GetBodies(&node_a, &node_b, &body_a, &body_b, &position_a, &position_b)) return;
    MapRagdollData* data = new MapRagdollData;
    data->SetMethod(1);
    EmVector twist_a = GetMapVector(m_properties, "TwistAxisA", EmMathConst::vZero);
    if (IsEqual(twist_a, EmMathConst::vZero)) {
        twist_a = EmMathConst::vY;
    } else {
        Normalize(twist_a);
    }
    EmVector twist_b = GetMapVector(m_properties, "TwistAxisB", EmMathConst::vZero);
    if (IsEqual(twist_b, EmMathConst::vZero)) {
        twist_b = EmMathConst::vY;
    } else {
        Normalize(twist_b);
    }
    EmVector plane_a = GetMapVector(m_properties, "PlanePerpA", EmMathConst::vZero);
    if (IsEqual(plane_a, EmMathConst::vZero)) {
        plane_a = Cross(twist_a, fabsf(twist_a.x) < 0.8f ? EmMathConst::vX : EmMathConst::vZ);
    }
    Normalize(plane_a);
    EmVector plane_b = GetMapVector(m_properties, "PlanePerpB", EmMathConst::vZero);
    if (IsEqual(plane_b, EmMathConst::vZero)) {
        plane_b = Cross(twist_b, fabsf(twist_b.x) < 0.8f ? EmMathConst::vX : EmMathConst::vZ);
    }
    Normalize(plane_b);
    data->SetInBodySpace(ToPhysics(position_a), ToPhysics(position_b), ToPhysics(plane_a), ToPhysics(plane_b),
                         ToPhysics(twist_a), ToPhysics(twist_b));
    float max_angle = GetMapFloat(m_properties, "Max Angle", 180.0f);
    float min_angle = GetMapFloat(m_properties, "Min Angle", -max_angle);
    data->m_twist_min = min_angle * RADIAN;
    data->m_twist_max = max_angle * RADIAN;
    float max_plane = GetMapFloat(m_properties, "Max Plane", 90.0f);
    float min_plane = GetMapFloat(m_properties, "Min Plane", -90.0f);
    data->m_plane_min = min_plane * RADIAN;
    data->m_plane_max = max_plane * RADIAN;
    data->m_cone_max = GetMapFloat(m_properties, "Max Cone", max_plane) * RADIAN;
    data->SetStabilization(GetMapFloat(m_properties, "Stabilization", 0.0f));
    Create(body_a, body_b, data, deferred);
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
    *node_b = strcmp(node_name, "@parent") == 0 ? (*node_a)->m_parent : object->sub_1403373b0(node_name);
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
    if (!body_b->IsValid()) return 0;
    return 1;
}

void MapConstraint::QueueDelete() {
    MonitorLock lock(g_141587810);
    g_1415877f8.push_back(this);
}

}  // namespace XG
