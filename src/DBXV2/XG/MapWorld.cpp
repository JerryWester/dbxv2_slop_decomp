// XG::MapWorld: one loaded map with its objects.
#include "XG/MapWorld.h"
#include "XG/MapLight.h"

#include <float.h>
#include <string.h>
#include <algorithm>
#include <functional>
#include <list>

#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "Job/Functor.h"
#include "XG/Heap.h"
#include "XG/HavokWorld.h"
#include "XG/MapBodyInfo.h"
#include "XG/MapBreakOffModifier.h"
#include "XG/MapFileEva.h"
#include "XG/MapHelper.h"
#include "XG/Monitor.h"

// Last: a Windows macro in them breaks Job/Helper.h.
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Game/Common/GameRenderPass.h"
#undef GetObject

namespace std {
extern template void basic_string<char>::reserve(size_t);  // 0x1402aec60
}

namespace XG {
class MapWorld;

namespace Game {
// The stage files that the lobbies share, as in Lobby/CResource. Only declared.
struct StageFiles {
    void sub_1403c4720(MapWorld* world);  // 0x1403c4720, called before the map is deleted
};
extern StageFiles* g_141582828;
}
}

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;

// The addresses next to the list of loaded maps.
extern int g_141495200;
extern int g_141587a30[3];  // the bits of three material flags, see GetMaterialFlag
extern int g_141587a2c;

// Bodies that are not part of this unit; the names carry the address.
void* sub_1403030c0(MapPhysicsWorld* world, int kind);
void sub_14020ef00(MapPhysicsWorld* world);
void sub_1403085b0(MapPhysicsWorld* world);
void sub_140308740(MapPhysicsWorld* world);
void sub_140308290(MapPhysicsWorld* world);
int sub_140309f50(int arg);
void sub_140309230(EmMatrix* out, const EmMatrix* matrix);  // inverse of a rigid transform
int sub_1403311b0(const EmMatrix& a, const EmMatrix& b);   // equal
MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world);
int sub_14033b880(void* animation, float time);

extern int g_1415877c8;  // set while the map files are owned by someone else
extern MapWorld* g_141587a20;  // whose textures are being loaded
extern int g_141587a28;        // nodes of a collision file to load in one step, 0 for all
extern int g_141587a3c;        // an option of the textures
Job::HandlePrefix* SubmitObjectJob(MapJobQueue* queue, MapObject* object,
                                   void (MapObject::*callback)(Job::HandlePrefix*), void* owner);
void PostObjectJob(MapJobQueue* queue, MapObject* object, void (MapObject::*callback)(Job::HandlePrefix*), void* owner);

namespace {

inline MapWorld* GetWorld(int index) {
    if (index < 0 || index >= static_cast<int>(g_141587a58.size())) return nullptr;
    return g_141587a58[index];
}

}  // namespace

// More of the physics library; the names carry the address, what the arguments mean is a GUESS.
struct MapPhysicsBaseObject {
    virtual ~MapPhysicsBaseObject();  // 0x140ab7dd0
};
struct MapPhysicsObject : MapPhysicsBaseObject {
    virtual ~MapPhysicsObject() {}

    unsigned int m_size_and_references;  // +0x08

protected:
    MapPhysicsObject() : m_size_and_references(0x1ffff) {}
};
struct MapHalf {
    void Set(float v) {
        union {
            float f;
            int i;
        } bits;
        bits.f = v;
        value = static_cast<short>(bits.i >> 16);
    }

    short value;  // the upper half of a float
};
struct MapSmallFloat {
    void sub_140acf4d0(const float& v);

    unsigned char value;
};
struct MapMaterial : MapPhysicsObject {
    MapMaterial();  // 0x140ca6ec0

    MapPhysicsName m_name;       // +0x10
    unsigned __int64 m_unknown18;
    void SetType(int type) { m_type = static_cast<unsigned char>(type); }

    unsigned char m_type;        // +0x20
    MapSmallFloat m_unknown21;
    MapHalf m_dynamic_friction;  // +0x22
    MapHalf m_static_friction;   // +0x24
    MapHalf m_restitution;       // +0x26
    void* m_unknown28[7];
};
static_assert(sizeof(MapMaterial) == 0x60, "MapMaterial");
struct MapMotionProperties {
    MapMotionProperties() : m_unknown00(0) { sub_140ca9a80(1, 9.81f, 1.0f); }
    void sub_140ca9a80(int arg1, float gravity, float arg3);

    int m_unknown00;
    int m_unknown04;
    float m_unknown08;
    float m_unknown0c;
    float m_unknown10;
    float m_unknown14;
    float m_unknown18;
    float m_unknown1c;
    void* m_unknown20[4];
};
struct MapMotionId {
    MapMotionId() {}

    unsigned short value;
};
struct MapNamedPhysics : MapPhysicsWorld {
    MapMaterialId sub_140302c80(const char* name, const MapMaterial& material);
    MapMotionId sub_140302ea0(const char* name, const MapMotionProperties& properties);
    void sub_140308070(const char* name);
    void sub_140308180(const char* name);
};
struct MapFilterBase : MapPhysicsObject {
    MapFilterBase();  // 0x14013e6e0
    virtual ~MapFilterBase();

    unsigned char m_type;  // +0x10
    unsigned char m_unknown11[0x17];
    unsigned __int64 m_masks[64];  // +0x28, by layer: the layers it touches
};
struct MapGroupFilter : MapFilterBase {
    static void* operator new(size_t, int size) { return AllocPhysics(size); }
    MapGroupFilter() { m_type = 2; }
    virtual ~MapGroupFilter();

    void Enable(int a, int b) {
        m_masks[a] |= 1ull << b;
        m_masks[b] |= 1ull << a;
    }
    void Disable(int a, int b) {
        m_masks[a] &= ~(1ull << b);
        m_masks[b] &= ~(1ull << a);
    }

    unsigned __int64 m_unknown228;
};
static_assert(sizeof(MapGroupFilter) == 0x230, "allocation size");
union MapPhysicsVector {
    __m128 v;
    float f[4];
};
void sub_140c7ff60(MapPhysicsWorld* physics, MapGroupFilter* filter);
void sub_140c7ff40(MapPhysicsWorld* physics, const MapPhysicsVector& gravity);

inline void* MapBreakOffModifier::operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
void MapBreakOffModifier::operator delete(void* memory, size_t) {
    if (memory) FreePhysics(memory, sizeof(MapBreakOffModifier));
}

// Shapes, as far as this file needs them; XG/MapAttachment.cpp has more of them.
struct MapListAllocator {
    virtual void vf00();
    virtual void vf08();
    virtual void vf10();
    virtual void vf18();
    virtual void Free(void* memory, int size);
};
MapListAllocator* sub_140ab7dc0();
void sub_140ab7df0(void* object);  // adds a reference

struct MapShapePart {
    unsigned char m_unknown00[0x50];
    MapPhysicsRef m_shape;  // +0x50
    unsigned char m_unknown58[0x28];
};
struct MapShapePartList {
    MapShapePartList() : m_parts(nullptr), m_num(0), m_capacity(0x80000000) {}
    __forceinline ~MapShapePartList() {  // GUESS: forced, as in XG/MapAttachment.cpp
        MapListAllocator* allocator = sub_140ab7dc0();
        MapShapePart* parts = m_parts;
        for (int i = m_num - 1; i >= 0; --i) parts[i].~MapShapePart();
        m_num = 0;
        if (static_cast<int>(m_capacity) >= 0) {
            const int size = static_cast<int>(m_capacity & 0x3fffffff) * static_cast<int>(sizeof(MapShapePart));
            allocator->Free(m_parts, size);
        }
    }

    MapShapePart* m_parts;
    int m_num;
    unsigned int m_capacity;
};
struct MapMaterialTags : MapPhysicsObject {
    static void* operator new(size_t, int size) { return AllocPhysics(size); }

    void* m_entries = nullptr;  // +0x10
    int m_num = 0;
    unsigned int m_capacity = 0x80000000;
};
static_assert(sizeof(MapMaterialTags) == 0x20, "allocation size");
struct MapCompoundInfo {
    MapCompoundInfo(const MapShapePart* parts, int num, int arg3);  // 0x140c8d310

    void* m_unknown00[5];
};
struct MapCompoundShape {
    static void* operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
    explicit MapCompoundShape(const MapCompoundInfo& info);  // 0x140c8ea90

    unsigned char m_unknown00[0xe0];
};
struct MapShapeTags : MapShapeTable {
    void sub_140caaa90(void* shape, MapMaterialTags* tags);  // GUESS: keeps the tags of a shape
};

// What a physics world is made from.
struct MapPhysicsWorldInfo {
    MapPhysicsWorldInfo();   // 0x140ca9150
    ~MapPhysicsWorldInfo();  // 0x140ca93a0

    int m_body_capacity;  // GUESS
    int m_unknown04[3];
    int m_motion_capacity;  // +0x10, GUESS
    int m_unknown14[0x13];
    __m128 m_gravity;  // +0x60
    int m_unknown70[4];
    __m128 m_min;  // +0x80
    __m128 m_max;  // +0x90
    int m_unknowna0[0x18];
};
HavokWorld* sub_140303690(MapPhysicsWorldInfo* info, int arg2, int arg3, int arg4, unsigned int arg5);
void sub_1403334b0(MapObject* object, MapPhysicsWorld* physics, int arg);  // GUESS: makes the bodies of its nodes

inline MapShapeTags* GetShapes(const MapPhysicsWorld* physics) { return static_cast<MapShapeTags*>(physics->m_shapes); }
inline bool IsSimulated(const MapPhysicsWorld* physics, MapBodyId id) {
    const unsigned int index = id.value & 0xffffff;
    if (index >= physics->m_body_num) return false;
    const MapPhysicsBody& body = physics->m_bodies[index];
    return (body.m_flags & 3) != 0 && body.m_id == id.value &&
           physics->m_bodies[id.value & 0xffffff].m_unknown78 + 1 != 0;
}

// Casting a line into the world.
extern const MapVector4 g_1414c6be0;
extern const MapVector4 g_141182660;  // twos
extern const MapVector4 dat_1414c69f0;  // ones
struct MapRay {
    void Set(const __m128& start, const __m128& end) {
        __m128 direction = _mm_sub_ps(end, start);
        direction = _mm_shuffle_ps(direction, _mm_unpackhi_ps(direction, dat_1414c69f0.v), _MM_SHUFFLE(3, 0, 1, 0));
        direction = _mm_andnot_ps(_mm_cmpeq_ps(_mm_setzero_ps(), direction), direction);
        const __m128 none = _mm_cmpeq_ps(_mm_setzero_ps(), direction);
        const __m128 guess = _mm_rcp_ps(direction);
        const __m128 inverse = _mm_mul_ps(_mm_sub_ps(g_141182660.v, _mm_mul_ps(guess, direction)), guess);
        MapPhysicsVector result;
        result.v = _mm_or_ps(_mm_and_ps(_mm_set1_ps(FLT_MAX), none), _mm_andnot_ps(none, inverse));
        reinterpret_cast<int*>(result.f)[3] =
            (_mm_movemask_ps(_mm_cmple_ps(_mm_setzero_ps(), direction)) & 7) | 0x3f000000;  // the signs
        m_direction = direction;
        m_inverse = result.v;
        m_start = start;
    }

    __m128 m_start;
    __m128 m_direction;  // +0x10
    __m128 m_inverse;    // +0x20
};
struct MapRayQuery {
    MapRayQuery() : m_material(0xffff), m_unknown18(nullptr), m_unknown20(2), m_unknown60(0) {}

    void* m_shapes;           // +0x00
    MapGroupFilter* m_group_filter;
    unsigned short m_material;  // +0x10
    unsigned int m_filter;    // +0x14
    void* m_unknown18;
    int m_unknown20;
    MapRay m_ray;  // +0x30
    int m_unknown60;
};
struct MapHitCollector : MapPhysicsBaseObject {
    MapHitCollector() : m_unknown08(0), m_unknown0c(0) {}
    virtual ~MapHitCollector() {}
    virtual void vf01() = 0;
    virtual void AddHit(const void* hit) = 0;

    int m_unknown08;
    int m_unknown0c;
};
// A list that has room for its first elements. GUESS: forced, as the lists of XG/MapAttachment.cpp are.
template <class T, int N>
struct MapInlineList {
    __forceinline MapInlineList() : m_data(m_inline), m_num(0), m_capacity(0x80000000 | N) {}
    __forceinline ~MapInlineList() {
        MapListAllocator* allocator = sub_140ab7dc0();
        m_num = 0;
        if (static_cast<int>(m_capacity) >= 0) {
            const int size = static_cast<int>(m_capacity & 0x3fffffff) * static_cast<int>(sizeof(T));
            allocator->Free(m_data, size);
        }
        m_data = nullptr;
        m_capacity = 0x80000000;
    }

    T* m_data;
    int m_num;
    unsigned int m_capacity;
    T m_inline[N];
};
struct MapHit {
    void* m_unknown00[14];
};
struct MapHitList : MapHitCollector {
    static void* operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void* memory, size_t) {
        if (memory) FreePhysics(memory, sizeof(MapHitList));
    }
    __forceinline MapHitList() {}
    __forceinline virtual ~MapHitList() { Reset(); }
    void Reset() {
        m_limit = g_1414c6be0.v;
        m_unknown0c = 0;
        m_done = false;
        m_hits.m_num = 0;
    }

    bool m_done;     // +0x10
    __m128 m_limit;  // +0x20
    MapInlineList<MapHit, 10> m_hits;  // +0x30
    void* m_unknown4a0[2];
};
// Collects the nodes whose bodies are hit.
class MapAllHitCollector : public MapHitList {
public:
    explicit MapAllHitCollector(MapPhysicsWorld* physics) {
        m_physics = physics;
        m_nodes.m_num = 0;
        Reset();
    }
    virtual ~MapAllHitCollector() {}
    virtual void vf01();
    virtual void AddHit(const void* hit);  // 0x140310300

    MapPhysicsWorld* m_physics;  // +0x4b0
    MapInlineList<MapNode*, 8> m_nodes;
};
static_assert(sizeof(MapAllHitCollector) == 0x510, "MapAllHitCollector");
void sub_140ca6530(MapPhysicsWorld* physics, const MapRayQuery& query, MapAllHitCollector* collector);

namespace {

// Havok command that calls a functor back between two steps.
struct MapCallbackCommand {
    MapCallbackCommand(MapPhysicsWorld* world_, int arg_, IHavokCommandCallbackFunctor* callback_, void* user_)
        : world(world_), arg(arg_), callback(callback_), user(user_) {}

    MapPhysicsWorld* world;
    int arg;
    IHavokCommandCallbackFunctor* callback;
    void* user;
};
#pragma pack(push, 4)
struct MapTaggedCommand {
    unsigned int tag;
    MapCallbackCommand body;
};
#pragma pack(pop)

inline __m128 MultiplyRow(const Eva::EmVector& row, const EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.w), m.r[3]), _mm_mul_ps(_mm_set1_ps(row.z), m.r[2])),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(row.x), m.r[0])));
}

__forceinline void Multiply(EmMatrix& out, const EmMatrix& a, const EmMatrix& b) {
    Eva::EmVector r0 = a.Row(0), r1 = a.Row(1), r2 = a.Row(2), r3 = a.Row(3);
    out.r[0] = MultiplyRow(r0, b);
    out.r[1] = MultiplyRow(r1, b);
    out.r[2] = MultiplyRow(r2, b);
    out.r[3] = MultiplyRow(r3, b);
}

}  // namespace

// Queues a call of a member function for the next step of the Havok world.
template <class T>
void QueueHavokCallback(MapPhysicsWorld* world, int arg, T* object, void (T::*callback)(void*), void* user) {
    MapCallbackCommand command(world, arg, new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<T>(object, callback),
                               user);
    MapTaggedCommand* slot = static_cast<MapTaggedCommand*>(sub_1403030c0(world, 9));
    if (slot) {
        slot->tag = 0x80000008;
        slot->body = command;
    }
}

void MapWorld::AttachPhysics(MapPhysicsWorld* physics, int arg, unsigned __int64 flags) {
    unsigned int bits = static_cast<unsigned int>(flags);
    AttachPhysics(physics, bits & 0x80000000, arg, flags & 0x7fffffff, 0);
}

void MapWorld::ForwardToObjects3b40(void* arg1, int arg2, void* arg3) {
    std::for_each(m_objects.begin(), m_objects.end(), [=](MapObject* object) {
        if (object) object->Collect(static_cast<Eva::EmDrawContext*>(arg1), arg2, static_cast<const MapDrawColor*>(arg3));
    });
}

void MapWorld::ForwardFlagged4d10(void* arg) {
    std::for_each(m_objects.begin(), m_objects.end(), [=](MapObject* object) {
        if (object && (object->m_flags & 0x40000000)) object->Draw(static_cast<Eva::EmDrawContext*>(arg), 0, nullptr);
    });
}

void MapWorld::ForwardAll4d10(void* arg) {
    std::for_each(m_objects.begin(), m_objects.end(), [=](MapObject* object) {
        if (object) object->Draw(static_cast<Eva::EmDrawContext*>(arg), 1, nullptr);
    });
}

MapBodyId MapWorld::GetBodyId() const { return m_body; }

MapNode* MapWorld::FindNodeByShape(unsigned int key, int* instance) const {
    if (!m_shape) return nullptr;
    MapNode* node = nullptr;
    MapShapeId shape(key >> static_cast<unsigned char>(0x20 - m_shape->m_key_bits));
    if (shape.IsValid() && shape.value < static_cast<int>(m_shape_nodes.size())) {
        node = *m_shape_nodes[shape.value];
        if (instance) *instance = node->m_object->GetInstance(shape, nullptr);
    }
    return node;
}

void* MapWorld::GetNode258(int index) const {
    if (index < 0 || index >= static_cast<int>(m_unknown258.size())) return nullptr;
    return m_unknown258[index];
}

const MapDataMaterial* MapWorld::GetEntry(int index) const {
    const MapData* data = m_data;
    if (index < 0 || index >= data->m_material_num) return nullptr;
    const MapDataMaterial* entries = data->GetMaterials();
    return &entries[static_cast<size_t>(index)];
}

MapObjectList* MapWorld::FindList(const char* name) const {
    if (name) {
        int count = m_data->m_list_num;
        for (int i = 0; i < count; ++i) {
            MapObjectList* list = &m_lists[i];
            if (strcmp(list->GetName(), name) == 0) return list;
        }
    }
    return nullptr;
}

std::vector<MapObject*>* MapWorld::FindDrawList390(MapModelNode* node, int animation, float frame, int clip) {
    DrawLists::iterator it = m_draw_lists390.find(MapDrawKey(node, clip, animation, frame));
    return it != m_draw_lists390.end() ? &it->second : nullptr;
}

std::vector<MapObject*>* MapWorld::FindDrawList3a0(MapModelNode* node, int animation, float frame, int clip) {
    DrawLists::iterator it = m_draw_lists3a0.find(MapDrawKey(node, clip, animation, frame));
    return it != m_draw_lists3a0.end() ? &it->second : nullptr;
}

MapObject* MapWorld::GetObject(int index) const {
    if (index < 0 || index >= static_cast<int>(m_objects.size())) return nullptr;
    return m_objects[index];
}

MapObject* MapWorld::FindObject(const char* name) const {
    if (name) {
        int count = static_cast<int>(m_objects.size());
        for (int i = 0; i < count; ++i) {
            MapObject* object = m_objects[i];
            if (object && strcmp(object->m_name.c_str(), name) == 0) return object;
        }
    }
    return nullptr;
}

MapObject* MapWorld::FindObjectOrList(const char* name, MapObjectList** list) {
    *list = FindList(name);
    if (!*list) return FindObject(name);
    return sub_14033a370(*list, 0, this);
}

MapTimer* MapWorld::GetTimer(int index) {
    if (index >= 0 && index < 4) return &m_timers[index];
    return nullptr;
}

void MapWorld::ResetMatrix() {
    if (sub_1403311b0(m_matrix, EmMathConst::mIdentity)) return;
    EmMatrix inverse;
    sub_140309230(&inverse, &m_matrix);
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        MapObject* object = m_objects[i];
        if (object) {
            EmMatrix matrix;
            Multiply(matrix, object->m_matrix, inverse);
            object->SetMatrix(matrix, 0);
        }
    }
    m_matrix.Row(0) = EmMathConst::mIdentity.Row(0);
    m_matrix.Row(1) = EmMathConst::mIdentity.Row(1);
    m_matrix.Row(2) = EmMathConst::mIdentity.Row(2);
    m_matrix.Row(3) = EmMathConst::mIdentity.Row(3);
}

inline void MapWorld::DestroyAll(int deferred) {
    int count = static_cast<int>(g_141587a58.size());
    if (deferred) {
        for (int i = 0; i < count; ++i) {
            MapWorld* world = g_141587a58[i];
            if (world) world->m_flags |= 0x8000000;
        }
    } else {
        for (int i = 0; i < count; ++i) {
            MapWorld* world = g_141587a58[i];
            if (world) delete world;
        }
        g_141587a58.clear();
        g_141587a40.clear();
    }
}

// Forgets the maps that are still loaded and makes room for `count` maps.
void MapWorld::Initialize(int count) {
    DestroyAll(0);
    g_141587a58.reserve(count);
    g_141495200 = sub_140309f50(0);
    for (int i = 0; i < 3; ++i) g_141587a30[i] = -1;
}

void MapWorld::Collect(void* arg1, void* arg2, int arg3, void* arg4) {
    if (arg1) {
        Collect5090(static_cast<MapJobQueue*>(arg1), static_cast<Eva::EmDrawContext*>(arg2), arg3,
                    static_cast<const MapDrawColor*>(arg4));
    } else {
        ForwardToObjects3b40(arg2, arg3, arg4);
    }
}

void MapWorld::StartAnimation(MapJobQueue* queue, void* animation, void* arg3) {
    sub_14033b880(animation, 0.0f);
    if (queue) {
        m_animation = animation;
        m_animation_rate = 1.0f;
        m_unknown094 = -1;
        m_unknown098 = 1;
        m_unknown0a8 = arg3;
        if (m_animation_slots.size() > 0) {
            std::find_if(m_animation_slots.begin(), m_animation_slots.end(), [queue](const ObjectSlot& slot) -> bool {
                MapObject* object = slot.m_object;
                if (!object) return true;
                queue->Post(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob), nullptr);
                return false;
            });
        } else {
            std::for_each(m_objects.begin(), m_objects.end(), [queue](MapObject* object) {
                if (object) {
                    queue->Post(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob),
                                nullptr);
                }
            });
        }
    } else {
        SetAnimation(animation, 1.0f, -1, 1, 1);
        int count = static_cast<int>(m_objects.size());
        for (int i = 0; i < count; ++i) {
            if (m_objects[i]) m_objects[i]->TestShadow(static_cast<MapShadow*>(arg3), 1.0f, -1, 1, 1);
        }
    }
    int count = static_cast<int>(g_141587a58.size());
    for (int i = 0; i < count; ++i) {
        MapWorld* world = g_141587a58[i];
        if (world && !world->m_unknown384) {
            std::for_each(world->m_nodes.begin(), world->m_nodes.end(), [](MapModelNode* node) { node->SwapDraws(); });
        }
    }
}


void MapWorld::Destroy(int index, int deferred) {
    if (index >= 0 && index < static_cast<int>(g_141587a58.size())) {
        MapWorld* world = g_141587a58[index];
        if (world) {
            if (deferred) {
                world->m_flags |= 0x8000000;
            } else {
                delete world;
            }
        }
    }
}

MapWorld* MapWorld::Create(const MapData* data, const char* directory, int index, MapFile* file) {
    int count = static_cast<int>(g_141587a58.size());
    if (index == -1) {
        for (int i = 0; i < count; ++i) {
            if (g_141587a58[i] == nullptr) {
                return XG_NEW MapWorld(i, data, directory, file);
            }
        }
        g_141587a58.push_back(nullptr);
        return XG_NEW MapWorld(count, data, directory, file);
    }
    if (index >= count) {
        for (int i = 0; i <= index - count; ++i) {
            g_141587a58.push_back(nullptr);
        }
        return XG_NEW MapWorld(index, data, directory, file);
    }
    if (g_141587a58[index] != nullptr) {
        if (Game::g_141582828 != nullptr) {
            Game::g_141582828->sub_1403c4720(g_141587a58[index]);
        }
        delete g_141587a58[index];
    }
    return XG_NEW MapWorld(index, data, directory, file);
}

// Takes the map out of the Havok world, at once or before its next step.
void MapWorld::ReleasePhysics(int deferred) {
    if (!m_physics) return;
    if (deferred) {
        QueueHavokCallback(m_physics, 0, this, &MapWorld::OnReleasePhysics, nullptr);
        sub_140308740(m_physics);
        m_physics = nullptr;
        return;
    }
    sub_1403085b0(m_physics);
    m_physics->m_monitor.Lock();
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->ReleasePhysics(0);
    }
    if (m_body.IsValid()) {
        sub_140303920(m_physics, m_body);
        m_body = MapBodyId();
    }
    if (m_shape) {
        sub_14030ae00(m_physics->m_shapes, m_shape);
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
    RemoveMotionProperties();
    RemoveMaterials();
    m_physics->m_monitor.Unlock();
    sub_140308290(m_physics);
    m_physics = nullptr;
    m_shape_nodes.clear();
}

void MapWorld::OnReleasePhysics(void* arg) {
    MapPhysicsWorld* physics = static_cast<MapPhysicsWorld*>(arg);
    if (!physics) return;
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->ReleasePhysics(0);
    }
    if (m_body.IsValid()) {
        sub_140303920(physics, m_body);
        m_body = MapBodyId();
    }
    if (m_shape) {
        MapShapeTable* shapes = physics->m_shapes;
        MapShape* shape = m_shape;
        void* key = shape;
        int index = shapes->m_map.FindKey(&key);
        void* value = index <= shapes->m_map.m_last ? shapes->m_map.m_entries[index].value : nullptr;
        shapes->Remove(shape);
        if (value) sub_140ab7e60(value);
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
    RemoveMotionProperties();
    RemoveMaterials();
    m_physics = nullptr;
}

void MapWorld::RestartAt(int index) {
    if (index >= 0 && index < static_cast<int>(g_141587a58.size())) {
        MapWorld* world = g_141587a58[index];
        if (world) world->Restart();
    }
}

void MapWorld::SetObjectsEnabled(int enable) {
    if (enable) {
        std::for_each(m_objects.begin(), m_objects.end(), [](MapObject*& object) {
            if (object) {
                object->ClearFlag10000000(1);
                object->SetFlag20000000(0);
            }
        });
    } else {
        std::for_each(m_objects.begin(), m_objects.end(), [](MapObject*& object) {
            if (object) {
                object->ClearFlag10000000(1);
                object->ClearFlag20000000(1);
            }
        });
    }
}

void MapWorld::NotifyObjects(int arg) {
    if (!m_physics) return;
    m_physics->m_monitor.Lock();
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->Notify(arg);
    }
    m_physics->m_monitor.Unlock();
}

void MapWorld::SetBreakOffCallback(MapBreakOffCallbackFunctor<void>::Callback callback) {
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->SetBreakOffCallback(callback);
    }
}

void MapWorld::SetBreakPartsCallback(MapBreakPartsCallbackFunctor<void>::Callback callback) {
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->SetBreakPartsCallback(callback);
    }
}

void MapWorld::SetPhantomEnterCallback(MapPhantomCallbackFunctor<void>::Callback callback) {
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->SetPhantomEnterCallback(callback);
    }
}

void MapWorld::SetPhantomLeaveCallback(MapPhantomCallbackFunctor<void>::Callback callback) {
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->SetPhantomLeaveCallback(callback);
    }
}

void MapWorld::SetTimer(int index, float value, float speed, float limit) {
    if (index >= 0 && index < 4) {
        MapTimer& timer = m_timers[index];
        timer.speed = speed;
        timer.value = value;
        timer.limit = limit;
    }
}

// Moves the map: every object keeps its place relative to the map.
void MapWorld::SetMatrix(const EmMatrix& matrix) {
    if (sub_1403311b0(matrix, m_matrix)) return;
    EmMatrix inverse;
    sub_140309230(&inverse, &m_matrix);
    EmMatrix relative = inverse;
    EmMatrix delta = *Game::Battle::PostMultiplyMatrix(&relative, &matrix);
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        MapObject* object = m_objects[i];
        if (object) {
            EmMatrix moved;
            Multiply(moved, object->m_matrix, delta);
            object->SetMatrix(moved, 0);
        }
    }
    m_matrix = matrix;
}

void MapWorld::SetName(const char* name) { m_name = name; }

void MapWorld::SetAnimation(void* animation, float rate, int arg3, int arg4, int arg5) {
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->UpdateView(static_cast<Eva::EmCamera*>(animation), rate, arg3, arg4, arg5);
    }
}

void MapWorld::SortAll(int pass) {
    int count = static_cast<int>(g_141587a58.size());
    for (int i = 0; i < count; ++i) {
        if (g_141587a58[i]) g_141587a58[i]->Sort(pass);
    }
}

void MapWorld::Update(float dt, int arg2, int arg3) {
    DeleteRemoved(arg3);
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->UpdateStep(dt, m_timer_flags, arg2, arg3);
    }
}

void MapWorld::UpdatePhysicsEffects(float dt) {
    if (m_physics) sub_14020ef00(m_physics);
}

void MapWorld::Update1f8(float dt) { m_light->Update(dt); }

void MapWorld::UpdateTimers(float dt, int arg) {
    m_timer_flags = 0;
    for (int i = 0; i < 4; ++i) {
        if (m_timers[i].Update(dt)) m_timer_flags |= 0x100 << i;
    }
    if (m_physics) {
        int count = static_cast<int>(m_objects.size());
        for (int i = 0; i < count; ++i) {
            MapObject* object = m_objects[i];
            if (object && (object->HasAnimation() || object->HasUnknown7510())) object->Update(dt, arg);
        }
    }
}

// Like UpdateTimers, with one job for each object that needs an update.
void MapWorld::QueueUpdate(MapJobQueue* queue, float dt, int wait) {
    m_dt = dt;
    if (m_flags & 0x40000000) {
        SortUpdateJobs(0);
        m_flags &= ~0x40000000;
    }
    m_timer_flags = 0;
    for (int i = 0; i < 4; ++i) {
        if (m_timers[i].Update(dt)) m_timer_flags |= 0x100 << i;
    }
    if (m_update_slots.size() > 0) {
        for (const ObjectSlot& slot : m_update_slots) {
            MapObject* object = slot.m_object;
            if (!object) break;
            queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::sub_1403397a0), nullptr);
        }
    } else {
        std::for_each(m_objects.begin(), m_objects.end(), [queue, wait](MapObject*& entry) {
            if (entry && (entry->HasAnimation() || entry->HasUnknown7510())) {
                MapObject* object = entry;
                if (wait) {
                    if (!object->m_jobs.Has(1)) {
                        object = entry;
                        Job::HandlePrefix* job = queue->Submit(
                            new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnFirstUpdateJob), nullptr);
                        entry->m_jobs.Set(1, job);
                    }
                } else {
                    queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnUpdateJob), nullptr);
                }
            } else if (wait && entry) {
                entry->m_jobs.Clear(1);
            }
        });
    }
}

// Adds a copy of an object of this map under a new name.
MapObject* MapWorld::AddObject(MapObject* source, const char* name) {
    if (!source || source->m_world != this || FindObject(name)) return nullptr;
    MapObject* object = source->Clone(name, 0);
    for (unsigned int i = 0; i < m_objects.size(); ++i) {
        if (!m_objects[i]) {
            m_objects[i] = object;
            return object;
        }
    }
    m_objects.push_back(object);
    return object;
}

// Queues the drawing of every object, once alone and once by the draw lists.
void MapWorld::Collect5090(MapJobQueue* queue, Eva::EmDrawContext* context, int flags, const MapDrawColor* color) {
    Eva::EmGeDeviceContext* device;
    if (context) {
        device = context->GetGeDeviceContext();
    } else {
        device = Eva::EmDraw::GetInstance()->GetContext(0)->GetGeDeviceContext();
    }
    size_t index = m_passes.size();
    MapDrawPass pass;
    pass.flags = flags;
    pass.unknown0c = 0;
    pass.own_color = MapDrawColor();
    pass.scene = device->GetPriorityScene();
    pass.sub_scene = device->GetPrioritySubScene();
    pass.color = nullptr;
    m_passes.push_back(pass);
    pass.flags = flags & ~1;
    m_passes.push_back(pass);
    if (color) {
        MapDrawColor& first = m_passes[index].own_color;
        first.m_unknown0 = color->m_unknown0;
        first.m_unknown4 = color->m_unknown4;
        m_passes[index].color = &m_passes[index].own_color;
        MapDrawColor& second = m_passes[index + 1].own_color;
        second.m_unknown0 = color->m_unknown0;
        second.m_unknown4 = color->m_unknown4;
        m_passes[index + 1].color = &m_passes[index + 1].own_color;
    }
    if (m_flags & 0x80000000) {
        SortDrawJobs(0);
        m_flags &= 0x7fffffff;
    }
    if (Game::Common::GameRenderPass::IsRenderingEnable() && m_draw_num390 && (flags & 1)) {
        size_t list_index = m_passes.size();
        pass.flags = (flags & 0x100) | 0x71;
        pass.own_color.m_unknown4 = 1;
        m_passes.push_back(pass);
        m_passes[list_index].color = &m_passes[list_index].own_color;
        for (DrawLists::value_type& entry : m_draw_lists390) {
            std::vector<MapObject*>& list = entry.second;
            if (list.size() != 0) {
                MapObject* object = list[0];
                if (object->m_flags & 0x40) {
                    PostObjectJob(queue, object, &MapObject::OnCollectListJob,
                                  reinterpret_cast<void*>((reinterpret_cast<size_t>(list[1]) << 24) | list_index));
                } else {
                    PostObjectJob(queue, object, &MapObject::OnCollectListJob, reinterpret_cast<void*>(list_index));
                }
            }
        }
    }
    if (Game::Common::GameRenderPass::IsRenderingEnable()) {
        void* owner = reinterpret_cast<void*>(index);
        if (m_animation_slots.size() > 0) {
            std::find_if(m_animation_slots.begin(), m_animation_slots.end(), [queue, owner](const ObjectSlot& slot) -> bool {
                MapObject* object = slot.m_object;
                if (!object) return true;
                queue->Post(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnCollectJob), owner);
                return false;
            });
        } else {
            std::for_each(m_objects.begin(), m_objects.end(), [queue, owner](MapObject*& object) {
                if (object && object->m_unknown020 && object->GetShownModel(object->m_shown_model) &&
                    !object->m_in_draw_list390 && !(object->m_flags & 0x48)) {
                    PostObjectJob(queue, object, &MapObject::OnCollectJob, owner);
                }
            });
        }
    }
}

// Finds an object by "map/object"; without a map name `*world` is searched.
MapObject* MapWorld::FindObjectByPath(const char* path, MapWorld** world) {
    if (path) {
        char* name = nullptr;
        const char* world_name = nullptr;
        SplitMapPath(path, &name, &world_name);
        if (world_name) {
            *world = Find(world_name, 0);
            if (!*world) {
                operator delete(name);
                return nullptr;
            }
        }
        MapObject* object = (*world)->FindObject(name);
        operator delete(name);
        return object;
    }
    return nullptr;
}

// The same for the name of an object or of a list.
MapObject* MapWorld::FindObjectByPath(const char* path, MapWorld** world, MapObjectList** list) {
    if (path) {
        char* name = nullptr;
        const char* world_name = nullptr;
        SplitMapPath(path, &name, &world_name);
        if (world_name) {
            *world = Find(world_name, 0);
            if (!*world) {
                operator delete(name);
                return nullptr;
            }
        }
        MapObject* object = (*world)->FindObjectOrList(name, list);
        operator delete(name);
        return object;
    }
    return nullptr;
}

MapWorld* MapWorld::Find(const char* name, int first) {
    if (name) {
        int i = first >= 0 ? first : 0;
        int count = static_cast<int>(g_141587a58.size());
        for (; i < count; ++i) {
            MapWorld* world = GetWorld(i);
            if (world) {
                const char* world_name = world->m_name.c_str();
                if (world_name && strcmp(world_name, name) == 0) return world;
            }
        }
    }
    return nullptr;
}

void MapWorld::ClearDrawLists() {
    std::vector<MapModelNode*>::iterator end = m_nodes.end();
    std::for_each(m_nodes.begin(), end, [](MapModelNode* node) { node->ClearDraws(); });
    m_draw_lists390 = DrawLists();
}

// Puts all objects back to their state in the map file.
int MapWorld::Restart() {
    const EmMatrix& identity = EmMathConst::mIdentity;
    m_matrix.Row(0) = identity.Row(0);
    m_matrix.Row(1) = identity.Row(1);
    m_matrix.Row(2) = identity.Row(2);
    m_matrix.Row(3) = identity.Row(3);
    m_unknown1f0 = 0;
    const auto last = m_objects.end();
    for (auto it = m_objects.begin(); it != last; ++it) {
        if (*it) (*it)->m_jobs.Clear();
    }
    int num = m_data->m_object_num;
    if (m_physics) {
        m_physics->m_monitor.Lock();
        if (m_shape) {
            if (m_body.IsValid()) sub_140303920(m_physics, m_body);
            MapBodyInfo info;
            info.m_shape = m_shape;
            info.m_motion_type = 0;
            m_body = m_physics->AddBody(info, 2, 0);
            SetBodyOwner(m_physics, m_body, this, nullptr, 0);
        }
        int i = 0;
        for (; i < num; ++i) {
            if (m_objects[i]) {
                m_objects[i]->sub_140337650(0, 1, 0);
                m_objects[i]->Reset(0);
                m_objects[i]->Wake(0, 0);
            }
        }
        int count = static_cast<int>(m_objects.size());
        for (; i < count; ++i) {
            MapObject* object = m_objects[i];
            if (object) {
                delete object;
                m_objects[i] = nullptr;
            }
        }
        m_physics->m_monitor.Unlock();
    }
    return 1;
}

// Like SetAnimation, with one job for each object.
void MapWorld::QueueAnimation(MapJobQueue* queue, void* animation, void* arg3, float rate, int arg5, int arg6) {
    m_unknown094 = arg5;
    m_unknown098 = arg6;
    m_animation_rate = rate;
    m_animation = animation;
    m_unknown0a8 = arg3;
    if (m_animation_slots.size() > 0) {
        std::find_if(m_animation_slots.begin(), m_animation_slots.end(), [queue](const ObjectSlot& slot) -> bool {
            MapObject* object = slot.m_object;
            if (!object) return true;
            queue->Post(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob), nullptr);
            return false;
        });
    } else {
        std::for_each(m_objects.begin(), m_objects.end(), [queue](MapObject* object) {
            if (object) {
                queue->Post(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob),
                            nullptr);
            }
        });
    }
}

void MapWorld::QueueAnimation(MapJobQueue* queue, void* animation, void* arg3, float rate, int arg5, int arg6,
                              int wait) {
    m_unknown094 = arg5;
    m_unknown098 = arg6;
    m_animation_rate = rate;
    m_animation = animation;
    m_unknown0a8 = arg3;
    if (m_animation_slots.size() > 0) {
        std::find_if(m_animation_slots.begin(), m_animation_slots.end(), [queue](const ObjectSlot& slot) -> bool {
            MapObject* object = slot.m_object;
            if (!object) return true;
            queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob), nullptr);
            return false;
        });
    } else {
        std::for_each(m_objects.begin(), m_objects.end(), [queue, wait](MapObject*& entry) {
            if (entry && entry->m_unknown020 && entry->GetShownModel(entry->m_shown_model)) {
                MapObject* object = entry;
                if (wait) {
                    if (!object->m_jobs.Has(4)) {
                        Job::HandlePrefix* job = SubmitObjectJob(queue, entry, &MapObject::OnFirstAnimationJob, nullptr);
                        entry->m_jobs.Set(4, job);
                    }
                } else {
                    queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob),
                                  nullptr);
                }
            } else if (wait && entry) {
                entry->m_jobs.Clear(4);
            }
        });
    }
}

// Collects the objects that are drawn together: pass 0 for the scene, pass 1
// for the shadows.
void MapWorld::Sort(int pass) {
    if (pass == 0) {
        m_draw_num390 = 0;
        for (DrawLists::value_type& entry : m_draw_lists390) entry.second.clear();
        std::vector<MapModelNode*>::iterator end = m_nodes.end();
        std::for_each(m_nodes.begin(), end, [](MapModelNode* node) { node->m_draw_nums[0] = 0; });
    } else if (pass == 1) {
        m_draw_num3a0 = 0;
        m_draw_lists3a0.clear();
        for (MapModelNode* node : m_nodes) node->m_draw_nums[1] = 0;
    }
    std::vector<MapObject*>::iterator end = m_objects.end();
    unsigned short id = 1;
    for (std::vector<MapObject*>::iterator it = m_objects.begin(); it != end; ++it) {
        MapObject* object = *it;
        if (!object) continue;
        if (pass == 0) {
            object->m_in_draw_list390 = 0;
        } else if (pass == 1) {
            object->m_in_draw_list3a0 = 0;
        }
        MapObjectModel* model = object->GetShownModel(object->m_shown_model);
        if (!model) continue;
        int index = model->m_node_index;
        if (!(object->m_flags & 8) || !object->m_unknown020 || !object->IsShown()) continue;
        if (object->m_flags & 0x40) {
            MapDrawKey key;
            key.animation = model->m_channels[0].unknown10 == 0.0f ? 0 : id++;
            key.clip = static_cast<unsigned short>(model->m_channels[0].clip);
            key.frame = model->GetFrame(0);
            if (pass == 0) {
                DrawLists::iterator last = m_draw_lists390.end();
                int num = static_cast<int>(model->m_lod_distances.size());
                for (int i = 0; i < num; ++i) {
                    MapModelNode* node = model->GetNode(i);
                    if (node && object->GetDrawNum390(i) > 0) {
                        ++node->m_draw_nums[0];
                        key.node = node;
                        DrawLists::iterator found = last;
                        if (!key.animation) found = m_draw_lists390.find(key);
                        std::vector<MapObject*>& list = found != last ? found->second : m_draw_lists390[key];
                        list.push_back(object);
                        list.push_back(reinterpret_cast<MapObject*>(static_cast<size_t>(i)));
                        m_draw_num390 = 1;
                        object->m_in_draw_list390 = 1;
                    }
                }
            } else if (pass == 1) {
                int num = static_cast<int>(model->m_lod_distances.size());
                if (model->m_node) {
                    ++model->m_node->m_draw_nums[1];
                    key.node = model->m_node;
                    m_draw_lists3a0[key].push_back(object);
                    m_draw_lists3a0[key].push_back(nullptr);
                    m_draw_num3a0 = 1;
                    object->m_in_draw_list3a0 = 1;
                } else {
                    for (int i = 0; i < num; ++i) {
                        MapModelNode* node = model->GetNode(i);
                        if (node && object->GetDrawNum3a0(i) > 0) {
                            DrawLists::iterator last = m_draw_lists3a0.end();
                            DrawLists::iterator found = last;
                            ++node->m_draw_nums[1];
                            key.node = node;
                            if (!key.animation) found = m_draw_lists3a0.find(key);
                            std::vector<MapObject*>& list =
                                found != last ? found->second : m_draw_lists3a0[key];
                            list.push_back(object);
                            list.push_back(reinterpret_cast<MapObject*>(static_cast<size_t>(i)));
                            m_draw_num3a0 = 1;
                            object->m_in_draw_list3a0 = 1;
                        }
                    }
                }
            }
        } else if (!(object->m_flags & 0x20000000) && !(object->m_flags & 0x10000000)) {
            MapModelNode* node = nullptr;
            if (pass == 0) {
                if (!(object->m_flags & 4) && !model->IsUnknownB9a0() && index >= 0 && !model->IsUnknownB9c0()) {
                    node = model->GetNode(index);
                }
            } else if (pass == 1) {
                if (!model->IsUnknownB9b0()) {
                    node = model->m_node;
                    if (!node) node = model->GetNode(index < 0 ? 0 : index);
                }
            }
            if (node) {
                if (pass == 0) {
                    ++node->m_draw_nums[0];
                    float blend = model->m_channels[0].unknown10;
                    MapDrawKey key;
                    key.node = node;
                    key.animation = blend > 0.0f ? id : 0;
                    id = blend > 0.0f ? id + 1 : id;
                    key.clip = static_cast<unsigned short>(model->m_channels[0].clip);
                    key.frame = model->GetFrame(0);
                    m_draw_lists390[key].push_back(object);
                    m_draw_num390 = 1;
                    object->m_in_draw_list390 = 1;
                } else if (pass == 1) {
                    ++node->m_draw_nums[1];
                    float blend = model->m_channels[0].unknown10;
                    MapDrawKey key;
                    key.node = node;
                    key.animation = blend > 0.0f ? id : 0;
                    id = blend > 0.0f ? id + 1 : id;
                    key.clip = static_cast<unsigned short>(model->m_channels[0].clip);
                    key.frame = model->GetFrame(0);
                    m_draw_lists3a0[key].push_back(object);
                    m_draw_num3a0 = 1;
                    object->m_in_draw_list3a0 = 1;
                }
            }
        }
    }
    if (pass == 0) {
        for (DrawLists::iterator it = m_draw_lists390.begin(); it != m_draw_lists390.end();) {
            if (it->first.animation && it->second.size() == 0) {
                it = m_draw_lists390.erase(it);
            } else {
                ++it;
            }
        }
    }
}

// Frees everything that was made from the map file, and the file.
void MapWorld::Clear() {
    ReleasePhysics(0);
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        MapObject* entry = m_objects[i];
        if (entry) delete entry;
    }
    m_objects.clear();
    count = static_cast<int>(m_unknown258.size());
    for (int i = 0; i < count; ++i) {
        MapCollisionFile* entry = m_unknown258[i];
        if (entry) delete entry;
    }
    m_unknown258.clear();
    count = static_cast<int>(m_nodes.size());
    for (int i = 0; i < count; ++i) {
        MapModelNode* entry = m_nodes[i];
        if (entry) delete entry;
    }
    m_nodes.clear();
    count = static_cast<int>(m_textures.size());
    for (int i = 0; i < count; ++i) {
        MapTextureResource* entry = m_textures[i];
        if (entry) delete entry;
    }
    m_textures.clear();
    count = static_cast<int>(m_materials.size());
    for (int i = 0; i < count; ++i) {
        MapMaterialResource* entry = m_materials[i];
        if (entry) delete entry;
    }
    m_materials.clear();
    count = static_cast<int>(m_motions.size());
    for (int i = 0; i < count; ++i) {
        MapMotionResource* entry = m_motions[i];
        if (entry) delete entry;
    }
    m_motions.clear();
    if (m_file) {
        if (!g_1415877c8) delete m_file;
        m_file = nullptr;
    }
    m_unknown1f0 = 0;
    if (m_data && (m_flags & 0x4000000)) {
        operator delete(const_cast<MapData*>(m_data));
        m_data = nullptr;
    }
    m_unknown3b0.clear();
    ClearDrawLists();
}

// Deletes the objects that asked for it.
void MapWorld::DeleteRemoved(int deferred) {
    std::vector<MapObject*>::iterator end = m_objects.end();
    int index = 0;
    for (std::vector<MapObject*>::iterator it = m_objects.begin(); it != end; ++it, ++index) {
        MapObject* object = *it;
        if (object && (object->m_flags & 0x80000000)) {
            if (deferred) object->ReleasePhysics(deferred);
            delete object;
            if (static_cast<unsigned int>(index) == m_objects.size() - 1) {
                m_objects.pop_back();
                break;
            }
            *it = nullptr;
        }
    }
}

// Adds the casters of the map to the shadow map.
int MapWorld::AddToShadow(MapShadow* shadow) {
    int result = 0;
    for (MapObject* object : m_objects) {
        if (object) result |= object->AddToShadow(shadow, m_shadow_height);
    }
    return result;
}

// "map:name", with the number of the map when it has no name.
void MapWorld::GetMaterialName(int index, std::string* name) const {
    if (index >= 0 && index < m_data->m_material_num) {
        if (m_name.size() == 0) {
            *name = static_cast<char>('0' + m_index / 10);
            *name += static_cast<char>('0' + m_index % 10);
            *name += ':';
        } else {
            *name = m_name + ":";
        }
        const char* text = m_data->GetMaterials()[index].GetName();
        *name += text;
    } else {
        *name = "";
    }
}

void MapWorld::GetMotionName(int index, std::string* name) const {
    if (index < 0 || index >= m_data->m_motion_properties_num) {
        *name = "";
    } else {
        if (m_name.size() == 0) {
            *name = static_cast<char>('0' + m_index / 10);
            *name += static_cast<char>('0' + m_index % 10);
            *name += ':';
        } else {
            *name = m_name + ":";
        }
        *name += m_data->GetMotionProperties()[index].GetName();
    }
}

// Goes on with loading. The steps: 0 nothing to wait for, 1 resources, 2 collision files, 3 objects.
int MapWorld::UpdateLoad() {
    if (!m_data) return 1;
    switch (m_load_step) {
        case 1:
            if (!(m_data->m_flags & MapData::kFlag_Resources)) {
                if (m_nodes.size() > 0) {
                    int count = static_cast<int>(m_nodes.size());
                    for (int i = 0; i < count; ++i) {
                        if (m_nodes[i] && !m_nodes[i]->Update()) return 0;
                    }
                }
                if (m_textures.size() > 0) {
                    int count = static_cast<int>(m_textures.size());
                    for (int i = 0; i < count; ++i) {
                        g_141587a20 = this;
                        if (m_textures[i] && !m_textures[i]->Update()) return 0;
                    }
                }
                if (m_materials.size() > 0) {
                    int count = static_cast<int>(m_materials.size());
                    for (int i = 0; i < count; ++i) {
                        if (m_materials[i] && !m_materials[i]->Update()) return 0;
                    }
                }
                if (m_motions.size() > 0) {
                    int count = static_cast<int>(m_motions.size());
                    for (int i = 0; i < count; ++i) {
                        if (m_motions[i] && !m_motions[i]->Update()) return 0;
                    }
                }
            }
            if (m_physics_data.size() > 0) {
                int count = static_cast<int>(m_physics_data.size());
                for (int i = 0; i < count; ++i) {
                    if (m_physics_data[i] && !m_physics_data[i]->Update()) return 0;
                }
            }
        case 0: {
            m_settings = m_data->GetSettings();
            m_unknown058 = m_data->GetCollisionLayers();
            m_unknown060 = m_unknown058 + 0xfc;
            const MapDataSettings* settings = m_settings;
            if (settings) {
                m_flags = settings->m_flags | 0xc0000000;
                m_direction.Set(settings->m_direction[0], settings->m_direction[1],
                                            settings->m_direction[2], 0.0f);
                m_color130.Set(settings->m_color2c[0], settings->m_color2c[1], settings->m_color2c[2], 1.0f);
                m_color140.Set(settings->m_color38[0], settings->m_color38[1], settings->m_color38[2], 1.0f);
                m_value150 = settings->m_value44;
                m_value154 = settings->m_value48;
                m_color160.Set(settings->m_color4c[0], settings->m_color4c[1], settings->m_color4c[2], 1.0f);
                m_color170.Set(settings->m_color58[0], settings->m_color58[1], settings->m_color58[2], 1.0f);
                m_value180 = settings->m_value64;
                m_value184 = settings->m_value68;
                m_value188 = settings->m_value6c;
                m_shadow_height = settings->m_shadow_height;
                m_color190.Set(settings->m_color74[0], settings->m_color74[1], settings->m_color74[2], 1.0f);
                m_value1a0 = settings->m_value80;
                m_value1a4 = settings->m_value84;
                m_value1a8 = settings->m_value88;
            }
            m_load_step = 2;
            m_load_index = 0;
            m_load_node = 0;
            int num = m_data->m_shape_group_num;
            if (num > 0) {
                m_unknown258.reserve(num);
                break;
            }
        }
        case 2: {
            int num = m_data->m_shape_group_num;
            if (num > 0) {
                int bits = m_data->m_flags & 0x30;
                const MapCollisionFileData* data = &m_data->Get<MapCollisionFileData>(m_data->m_shape_groups)[m_load_index];
                for (;;) {
                    // The record of the object has the offset of the second file where that file has it.
                    const MapCollisionFileExtra* extra =
                        reinterpret_cast<const MapCollisionFileExtra*>(FindBreakable(m_load_index));
                    MapCollisionFile* file;
                    if (m_load_node == 0) {
                        file = MapCollisionFile::Create(data, extra, bits, -1, g_141587a28);
                        m_unknown258.push_back(file);
                    } else {
                        file = m_unknown258[m_unknown258.size() - 1];
                        file->Load(data, bits, extra, m_load_node, g_141587a28);
                    }
                    if (g_141587a28 > 0) {
                        m_load_node += g_141587a28;
                        if (m_load_node >= file->m_node_num) {
                            m_load_node = 0;
                            ++m_load_index;
                            if (m_load_index >= num) break;
                        }
                        return 0;
                    }
                    ++m_load_index;
                    if (m_load_index >= num) break;
                    ++data;
                }
            }
            if (m_data->m_list_num > 0) {
                m_lists = m_data->GetLists();
                if (reinterpret_cast<const char*>(m_lists) == m_unknown060) m_unknown060 = nullptr;
            }
            ++m_load_step;
            m_load_index = 0;
            m_load_node = 0;
            int object_num = m_data->m_object_num;
            if (object_num > 0) {
                m_objects.reserve(object_num);
                break;
            }
        }
        case 3: {
            int num = m_data->m_object_num;
            if (num > 0) {
                do {
                    m_objects.push_back(MapObject::Create(this, m_data, m_load_index));
                } while (++m_load_index < num);
                if (m_data->m_list_num == 0 &&
                    m_data->m_objects == static_cast<unsigned __int64>(m_data->m_collision_layers) + 0xfc) {
                    m_unknown060 = nullptr;
                }
            }
            for (int i = 0; i < 5; ++i) m_paths[i] = std::vector<const char*>();
            ++m_load_step;
            m_load_index = 0;
            m_load_node = 0;
            return 1;
        }
        default:
            return 1;
    }
    return 0;
}

// The path of a file in the directory, if there is one.
#define MAP_FILE_PATH(LIST)        \
    std::string path("");          \
    if (directory) path = directory; \
    path += m_paths[LIST][i];

void MapWorld::Load(const char* directory, MapFile* file) {
    if (!file) file = m_file;
    int nodes_num = m_data->m_node_files.m_num;
    if (nodes_num > 0) {
        m_nodes.reserve(nodes_num);
        if (m_data->m_flags & MapData::kFlag_Resources) {
            const unsigned int* offsets = m_data->Get<unsigned int>(m_data->m_node_files.m_offsets);
            for (int i = 0; i < nodes_num; ++i) {
                MapModelNode* resource;
                if (offsets[i]) {
                    const void* data = reinterpret_cast<const char*>(m_data) + offsets[i];
                    resource = new (nullptr, -1, nullptr) MapModelNode(data);
                    m_nodes.push_back(resource);
                } else {
                    resource = nullptr;
                    m_nodes.push_back(resource);
                }
            }
        } else {
            for (int i = 0; i < nodes_num; ++i) {
                MAP_FILE_PATH(0)
                MapFile* source = file ? file->vf01(path.c_str()) : new (nullptr, -1, nullptr) MapFileEva(path.c_str(), 0);
                MapModelNode* resource = new (nullptr, -1, nullptr) MapModelNode(source);
                m_nodes.push_back(resource);
            }
        }
    }
    int textures_num = m_data->m_texture_files.m_num;
    if (textures_num > 0) {
        m_textures.reserve(textures_num);
        if (m_data->m_flags & MapData::kFlag_Resources) {
            const unsigned int* offsets = m_data->Get<unsigned int>(m_data->m_texture_files.m_offsets);
            for (int i = 0; i < textures_num; ++i) {
                MapTextureResource* resource;
                if (offsets[i]) {
                    const void* data = reinterpret_cast<const char*>(m_data) + offsets[i];
                    resource = new (nullptr, -1, nullptr) MapTextureResource(data, 0);
                    m_textures.push_back(resource);
                } else {
                    resource = nullptr;
                    m_textures.push_back(resource);
                }
            }
        } else {
            for (int i = 0; i < textures_num; ++i) {
                MAP_FILE_PATH(1)
                MapTextureResource* resource = new (nullptr, -1, nullptr) MapTextureResource(path.c_str(), g_141587a3c);
                m_textures.push_back(resource);
            }
        }
    }
    int materials_num = m_data->m_material_files.m_num;
    if (materials_num > 0) {
        m_materials.reserve(materials_num);
        if (m_data->m_flags & MapData::kFlag_Resources) {
            const unsigned int* offsets = m_data->Get<unsigned int>(m_data->m_material_files.m_offsets);
            for (int i = 0; i < materials_num; ++i) {
                MapMaterialResource* resource;
                if (offsets[i]) {
                    const void* data = reinterpret_cast<const char*>(m_data) + offsets[i];
                    resource = new (nullptr, -1, nullptr) MapMaterialResource(data);
                    m_materials.push_back(resource);
                } else {
                    resource = nullptr;
                    m_materials.push_back(resource);
                }
            }
        } else {
            for (int i = 0; i < materials_num; ++i) {
                MAP_FILE_PATH(2)
                MapFile* source = file ? file->vf01(path.c_str()) : new (nullptr, -1, nullptr) MapFileEva(path.c_str(), 0);
                MapMaterialResource* resource = new (nullptr, -1, nullptr) MapMaterialResource(source);
                m_materials.push_back(resource);
            }
        }
    }
    int motions_num = m_data->m_motion_files.m_num;
    if (motions_num > 0) {
        m_motions.reserve(motions_num);
        if (m_data->m_flags & MapData::kFlag_Resources) {
            const unsigned int* offsets = m_data->Get<unsigned int>(m_data->m_motion_files.m_offsets);
            for (int i = 0; i < motions_num; ++i) {
                MapMotionResource* resource;
                if (offsets[i]) {
                    const void* data = reinterpret_cast<const char*>(m_data) + offsets[i];
                    resource = new (nullptr, -1, nullptr) MapMotionResource(data);
                    m_motions.push_back(resource);
                } else {
                    resource = nullptr;
                    m_motions.push_back(resource);
                }
            }
        } else {
            for (int i = 0; i < motions_num; ++i) {
                MAP_FILE_PATH(3)
                MapFile* source = file ? file->vf01(path.c_str()) : new (nullptr, -1, nullptr) MapFileEva(path.c_str(), 0);
                MapMotionResource* resource = new (nullptr, -1, nullptr) MapMotionResource(source);
                m_motions.push_back(resource);
            }
        }
    }
    int data_num = m_data->m_model_files.m_num;
    if (data_num > 0) {
        m_physics_data.reserve(data_num);
        for (int i = 0; i < data_num; ++i) {
            MAP_FILE_PATH(4)
            MapFile* source = file ? file->vf01(path.c_str()) : new (nullptr, -1, nullptr) MapFileEva(path.c_str(), 0);
            MapDataResource* resource = new (nullptr, -1, nullptr) MapDataResource(source);
            m_physics_data.push_back(resource);
        }
    }
    m_load_step = 1;
    m_load_index = 0;
    m_load_node = 0;
    UpdateLoad();
}

// Takes a map file and lists the files it needs.
void MapWorld::SetData(const MapData* data) {
    Clear();
    const_cast<MapData*>(data)->Resolve();
    m_data = data;
    for (int i = 0; i < 5; ++i) m_paths[i].clear();
    if (data->m_flags & MapData::kFlag_Resources) return;
    int nodes_num = data->m_node_files.m_num;
    if (nodes_num > 0) {
        m_paths[0].reserve(nodes_num);
        const unsigned int* offsets = data->Get<unsigned int>(data->m_node_files.m_offsets);
        for (int i = 0; i < nodes_num; ++i) {
            const char* path = data->Get<char>(offsets[i]);
            m_paths[0].push_back(path);
        }
    }
    int textures_num = data->m_texture_files.m_num;
    if (textures_num > 0) {
        m_paths[1].reserve(textures_num);
        const unsigned int* offsets = data->Get<unsigned int>(data->m_texture_files.m_offsets);
        for (int i = 0; i < textures_num; ++i) {
            const char* path = data->Get<char>(offsets[i]);
            m_paths[1].push_back(path);
        }
    }
    int materials_num = data->m_material_files.m_num;
    if (materials_num > 0) {
        m_paths[2].reserve(materials_num);
        const unsigned int* offsets = data->Get<unsigned int>(data->m_material_files.m_offsets);
        for (int i = 0; i < materials_num; ++i) {
            const char* path = data->Get<char>(offsets[i]);
            m_paths[2].push_back(path);
        }
    }
    int motions_num = data->m_motion_files.m_num;
    if (motions_num > 0) {
        m_paths[3].reserve(motions_num);
        const unsigned int* offsets = data->Get<unsigned int>(data->m_motion_files.m_offsets);
        for (int i = 0; i < motions_num; ++i) {
            const char* path = data->Get<char>(offsets[i]);
            m_paths[3].push_back(path);
        }
    }
    int models_data_num = data->m_model_files.m_num;
    if (models_data_num > 0) {
        m_paths[4].reserve(models_data_num);
        const unsigned int* offsets = data->Get<unsigned int>(data->m_model_files.m_offsets);
        for (int i = 0; i < models_data_num; ++i) {
            const char* path = data->Get<char>(offsets[i]);
            m_paths[4].push_back(path);
        }
    }
}

Job::HandlePrefix* SubmitObjectJob(MapJobQueue* queue, MapObject* object,
                                   void (MapObject::*callback)(Job::HandlePrefix*), void* owner) {
    return queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, callback), owner);
}

void PostObjectJob(MapJobQueue* queue, MapObject* object, void (MapObject::*callback)(Job::HandlePrefix*), void* owner) {
    queue->Post(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, callback), owner);
}

MapWorld::MapWorld(int index, const MapData* data, const char* directory, MapFile* file)
    : m_body(MapBodyId::NoInit()) {
    m_index = -1;
    m_file = nullptr;
    m_physics = nullptr;
    m_data = nullptr;
    m_settings = nullptr;
    m_unknown058 = nullptr;
    m_unknown060 = nullptr;
    m_lists = nullptr;
    m_dt = 0.0f;
    m_unknown07c = 1;
    m_timer_flags = 0;
    m_animation = nullptr;
    m_animation_rate = 1.0f;
    m_unknown094 = -1;
    m_unknown098 = 1;
    m_unknown09c = 1;
    m_unknown0a0 = nullptr;
    m_unknown0a8 = nullptr;
    m_unknown0b0 = 1.0f;
    m_unknown0b4 = -1;
    m_unknown0b8 = 1;
    m_unknown0bc = 1;
    m_unknown0c0 = nullptr;
    m_passes.reserve(32);
    m_flags = 0;
    m_value150 = 0.0f;
    m_value154 = 1.0f;
    m_value180 = 0.0f;
    m_value184 = 1.0f;
    m_value188 = 10.0f;
    m_shadow_height = 10.0f;
    m_value1a0 = 0.1f;
    m_value1a4 = 1000.0f;
    m_value1a8 = 0.785398f;
    const EmMatrix& identity = EmMathConst::mIdentity;
    m_matrix.Row(0) = identity.Row(0);
    m_matrix.Row(1) = identity.Row(1);
    m_matrix.Row(2) = identity.Row(2);
    m_matrix.Row(3) = identity.Row(3);
    m_unknown1f0 = 0;
    m_light = new (nullptr, -1, nullptr) MapLight;
    m_body = MapBodyId();
    m_shape = nullptr;
    m_load_step = 0;
    m_load_index = 0;
    m_load_node = 0;
    m_unknown3b0.clear();
    m_unknown3b0.reserve(30);
    m_unknown384 = g_141587a2c;
    m_draw_num390 = 1;
    m_draw_num3a0 = 1;
    m_index = index;
    g_141587a58[index] = this;
    m_name = "";
    int tens = index / 10;
    m_name += static_cast<char>('0' + tens);
    m_name += static_cast<char>('0' + (index - tens * 10));
    if (data) {
        SetData(data);
        if (directory) Load(directory, file);
    }
}

MapWorld::~MapWorld() {
    Clear();
    if (m_light->Release()) m_light = nullptr;
    if (m_index >= 0 && m_index < static_cast<int>(g_141587a58.size())) g_141587a58[m_index] = nullptr;
}

void MapWorld::ClearJobs() {
    std::for_each(m_objects.begin(), m_objects.end(), [](MapObject* object) {
        if (object) object->m_jobs.Clear();
    });
}

int MapWorld::GetMaterialFlag(int kind) {
    if (static_cast<unsigned int>(kind) <= 2) return g_141587a30[kind];
    return -1;
}

void MapWorld::SetMaterialFlag(int kind, int flag) {
    if (static_cast<unsigned int>(kind) <= 2) g_141587a30[kind] = flag;
}

// Whether one of the materials has the flag.
int MapWorld::HasMaterialFlag(Eva::EmMaterialContainer* materials, int kind) const {
    if (materials && static_cast<unsigned int>(kind) <= 2 && g_141587a30[kind] != -1) {
        for (int i = 0; i < materials->GetSize(); ++i) {
            Eva::EmMaterial* material = materials->GetMaterial(i);
            if (!material) continue;
            Eva::EmContextParameter* parameter = material->GetContextParameter();
            if (parameter && parameter->IsCustomFlag(g_141587a30[kind])) return 1;
        }
    }
    return 0;
}

void MapWorld::ReleaseBuffer(Eva::EmDrawContext* context, GE::VertexBuffer* buffer) {
    Game::Common::GameRenderPass* render_pass = Game::Common::GameRenderPass::GetInstancePtr();
    if (render_pass) render_pass->DisposableBufferMgr().RegisterAsDisposableBuffer(context, buffer);
}

void MapWorld::AddMaterials() {
    const MapDataMaterial* entry = m_data->GetMaterials();
    int num = m_data->m_material_num;
    for (int i = 0; i < num; ++i, ++entry) {
        std::string name = m_name + ":" + entry->GetName();
        MapMaterial material;
        material.m_unknown18 = 1;
        material.SetType(entry->m_type);
        material.m_dynamic_friction.Set(entry->m_dynamic_friction);
        material.m_static_friction.Set(entry->m_static_friction);
        material.m_restitution.Set(entry->m_restitution);
        material.m_unknown21.sub_140acf4d0(entry->m_unknown14);
        static_cast<MapNamedPhysics*>(m_physics)->sub_140302c80(name.c_str(), material);
    }
}

void MapWorld::AddMotionProperties() {
    const MapDataMotionProperties* motion = m_data->GetMotionProperties();
    int num = m_data->m_motion_properties_num;
    for (int i = 0; i < num; ++i, ++motion) {
        std::string name = m_name + ":" + motion->GetName();
        MapMotionProperties properties;
        properties.m_unknown00 = 1;
        properties.m_unknown04 = 0;
        properties.m_unknown08 = motion->m_unknown04;
        properties.m_unknown0c = motion->m_unknown08;
        properties.m_unknown10 = motion->m_unknown0c;
        properties.m_unknown14 = motion->m_unknown10;
        properties.m_unknown18 = motion->m_unknown14;
        properties.m_unknown1c = motion->m_unknown18;
        static_cast<MapNamedPhysics*>(m_physics)->sub_140302ea0(name.c_str(), properties);
    }
}

void MapWorld::RemoveMaterials() {
    const MapDataMaterial* entry = m_data->GetMaterials();
    int num = m_data->m_material_num;
    for (int i = 0; i < num; ++i, ++entry) {
        std::string name = m_name + ":" + entry->GetName();
        static_cast<MapNamedPhysics*>(m_physics)->sub_140308070(name.c_str());
    }
}

void MapWorld::RemoveMotionProperties() {
    const MapDataMotionProperties* motion = m_data->GetMotionProperties();
    int num = m_data->m_motion_properties_num;
    for (int i = 0; i < num; ++i, ++motion) {
        std::string name = m_name + ":" + motion->GetName();
        static_cast<MapNamedPhysics*>(m_physics)->sub_140308180(name.c_str());
    }
}

// Reads the bits of the table, which has one for each pair of layers.
// GUESS: forced; the game has it expanded in both of its users.
__forceinline MapGroupFilter* MapWorld::CreateFilter() const {
    MapGroupFilter* filter = new (static_cast<int>(sizeof(MapGroupFilter))) MapGroupFilter;
    const int* word = reinterpret_cast<const int*>(m_unknown058);
    int bit = 1;
    for (int i = 1; i < 64; ++i) {
        for (int j = i; j < 64; ++j) {
            if (*word & bit) {
                filter->Enable(i, j);
            } else {
                filter->Disable(i, j);
            }
            bit <<= 1;
            if (!bit) {
                ++word;
                bit = 1;
            }
        }
    }
    return filter;
}

void MapWorld::SetCollisionFilter(MapPhysicsWorld* physics) const {
    if (m_unknown058) {
        MapGroupFilter* filter = CreateFilter();
        sub_140c7ff60(physics, filter);
        sub_140ab7e60(filter);
    }
}

void MapWorld::SetGravity(MapPhysicsWorld* physics) const {
    if (m_settings) {
        MapPhysicsVector gravity;
        gravity.v = _mm_setr_ps(0.0f, m_settings->m_gravity, 0.0f, 0.0f);
        sub_140c7ff40(physics, gravity);
    }
}

namespace {

// An object and the work it makes.
struct MapObjectLoad {
    int load;
    MapObject* object;
};

}  // namespace

void MapWorld::SortDrawJobs(int reserved) {
    int num = g_141495200 - reserved;
    if (num > 0 && (m_flags & 0x20000000)) {
        std::list<int> order(num);          // the jobs, the one with the least work first
        std::vector<MapObject*> last(num);  // the last object of each
        order.clear();
        last.clear();
        m_animation_slots.resize(num);
        for (int i = 0; i < num; ++i) {
            m_animation_slots[i].m_load = 0;
            m_animation_slots[i].m_object = nullptr;
            last.push_back(nullptr);
            order.push_back(i);
        }
        size_t count = m_objects.size();
        if (count) {
            std::list<MapObjectLoad> loads(count);  // the objects, the one with the most work first
            const auto last_load = loads.end();
            const auto last_object = m_objects.end();
            loads.clear();
            for (auto it = m_objects.begin(); it != last_object; ++it) {
                MapObject* object = *it;
                if (!object || !object->m_unknown020) continue;
                MapObjectModel* model = object->GetShownModel(object->m_shown_model);
                if (!model) continue;
                MapObjectLoad entry;
                entry.load = ((*it)->m_flags & 4) ? static_cast<int>(model->m_model_parts.size() + 1) : 1;
                entry.object = *it;
                auto at = loads.begin();
                while (at != last_load && at->load >= entry.load) ++at;
                loads.insert(at, entry);
            }
            const auto last_job = order.end();
            for (auto it = loads.begin(); it != last_load; ++it) {
                MapObject* object = it->object;
                if (!object->GetShownModel(object->m_shown_model)) continue;
                auto first = order.begin();
                int index = *first;
                int load = m_animation_slots[index].m_load;
                m_animation_slots[index].m_load += it->load;
                if (!m_animation_slots[index].m_object) m_animation_slots[index].m_object = object;
                object->LinkDrawAfter(last[index]);
                last[index] = object;
                auto at = first;
                ++at;
                while (at != last_job && m_animation_slots[*at].m_load <= load) ++at;
                order.erase(first);
                if (at != last_job) {
                    order.insert(at, index);
                } else {
                    order.push_back(index);
                }
            }
        }
    } else {
        const auto end = m_objects.end();
        std::for_each(m_objects.begin(), end, [](MapObject* object) {
            if (object) object->LinkDrawAfter(nullptr);
        });
        m_animation_slots = std::vector<ObjectSlot>();
    }
}

void MapWorld::SortUpdateJobs(int reserved) {
    int num = g_141495200 - reserved;
    if (num > 0 && (m_flags & 0x20000000)) {
        std::list<int> order(num);          // the jobs, the one with the least work first
        std::vector<MapObject*> last(num);  // the last object of each
        order.clear();
        last.clear();
        m_update_slots.resize(num);
        for (int i = 0; i < num; ++i) {
            m_update_slots[i].m_load = 0;
            m_update_slots[i].m_object = nullptr;
            last.push_back(nullptr);
            order.push_back(i);
        }
        size_t count = m_objects.size();
        if (count) {
            std::list<MapObjectLoad> loads(count);  // the objects, the one with the most work first
            const auto last_load = loads.end();
            const auto last_object = m_objects.end();
            loads.clear();
            for (auto it = m_objects.begin(); it != last_object; ++it) {
                MapObject* object = *it;
                if (!object || !object->m_unknown020) continue;
                if (!object->m_part_num && !object->HasAnimation()) continue;
                MapObjectLoad entry;
                entry.load = (*it)->m_part_num + 1;
                entry.object = *it;
                auto at = loads.begin();
                while (at != last_load && at->load >= entry.load) ++at;
                loads.insert(at, entry);
            }
            const auto last_job = order.end();
            for (auto it = loads.begin(); it != last_load; ++it) {
                MapObject* object = it->object;
                auto first = order.begin();
                int index = *first;
                int load = m_update_slots[index].m_load;
                m_update_slots[index].m_load += it->load;
                if (!m_update_slots[index].m_object) m_update_slots[index].m_object = object;
                object->LinkUpdateAfter(last[index]);
                last[index] = object;
                auto at = first;
                ++at;
                while (at != last_job && m_update_slots[*at].m_load <= load) ++at;
                order.erase(first);
                if (at != last_job) {
                    order.insert(at, index);
                } else {
                    order.push_back(index);
                }
            }
        }
    } else {
        const auto end = m_objects.end();
        std::for_each(m_objects.begin(), end, [](MapObject* object) {
            if (object) object->LinkUpdateAfter(nullptr);
        });
        m_update_slots = std::vector<ObjectSlot>();
    }
}

void MapWorld::AttachPhysics(MapPhysicsWorld* physics, int start, int arg3, unsigned int arg4, int deferred) {
    if (physics && deferred) {
        const unsigned int flags = start ? arg4 | 0x80000000 : arg4;
        typedef void (MapWorld::*Attach)(MapPhysicsWorld*, int, unsigned __int64);
        QueueHavokCallback(physics, arg3, this,
                           reinterpret_cast<void (MapWorld::*)(void*)>(static_cast<Attach>(&MapWorld::AttachPhysics)),
                           reinterpret_cast<void*>(static_cast<size_t>(flags)));
        return;
    }
    if (m_physics) {
        if (m_physics == physics) return;
        ReleasePhysics(0);
    }
    if (physics) {
        sub_140ab7df0(physics);
        m_physics = physics;
    } else {
        MapPhysicsWorldInfo info;
        info.m_body_capacity = 0x4000;
        info.m_motion_capacity = 0x4000;
        const MapDataSettings* settings = m_settings;
        info.m_gravity = _mm_setr_ps(0.0f, settings->m_gravity, 0.0f, 0.0f);
        const __m128 half = _mm_setr_ps(settings->m_half_size[0], settings->m_half_size[1], settings->m_half_size[2], 0.0f);
        const __m128 center = _mm_setr_ps(settings->m_center[0], settings->m_center[1], settings->m_center[2], 0.0f);
        info.m_min = _mm_sub_ps(center, half);
        info.m_max = _mm_add_ps(center, half);
        m_physics = reinterpret_cast<MapPhysicsWorld*>(sub_140303690(&info, 1, 1, arg3, arg4));
        m_physics->m_monitor.Lock();
        MapPhysicsWorld* created = m_physics;
        if (m_unknown058) {
            MapGroupFilter* filter = CreateFilter();
            sub_140c7ff60(created, filter);
            sub_140ab7e60(filter);
        }
        m_physics->m_monitor.Unlock();
    }
    if (!reinterpret_cast<HavokWorld*>(m_physics)->HasOwnedObject()) {
        MapBreakOffModifier* modifier = new MapBreakOffModifier;
        reinterpret_cast<HavokWorld*>(m_physics)->SetOwnedObject(0x40000000, reinterpret_cast<HavokOwnedObject*>(modifier));
    }
    AddMaterials();
    AddMotionProperties();
    m_physics->m_monitor.Lock();
    if (m_shape) {
        sub_14030ae00(GetShapes(m_physics), m_shape);
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
    {
        MapShapePartList parts;
        MapMaterialTags* tags = new (static_cast<int>(sizeof(MapMaterialTags))) MapMaterialTags;
        int num = static_cast<int>(m_objects.size());
        for (int i = 0; i < num; ++i) {
            MapObject* object = m_objects[i];
            if (object && (object->m_flags & 0x11) == 0x11) object->AttachModels(&parts, &m_shape_nodes, m_physics, tags);
        }
        if (parts.m_num > 0) {
            const MapCompoundInfo info(parts.m_parts, parts.m_num, 0);
            MapCompoundShape* shape = new MapCompoundShape(info);
            m_shape = reinterpret_cast<MapShape*>(shape);
            GetShapes(m_physics)->sub_140caaa90(shape, tags);
            sub_140ab7df0(tags);
        }
        sub_140ab7e60(tags);
        if (m_shape) {
            MapBodyInfo info;
            info.m_shape = m_shape;
            info.m_motion_type = 0;
            m_body = m_physics->AddBody(info, 0, 0);
            SetBodyOwner(m_physics, m_body, this, nullptr, 0);
        }
        for (int i = 0; i < num; ++i) {
            if (m_objects[i]) sub_1403334b0(m_objects[i], m_physics, 0);
        }
        if (start) {
            if (m_physics->HasBody(m_body) && !IsSimulated(m_physics, m_body)) {
                sub_140c80c50(m_physics, &m_body, 1, 2, 0);
            }
            int count = static_cast<int>(m_objects.size());
            for (int i = 0; i < count; ++i) {
                if (m_objects[i]) m_objects[i]->Wake(0, 0);
            }
        }
        m_physics->m_monitor.Unlock();
    }
}

int MapWorld::LimitNodesOnLines(const std::vector<Line>& lines, unsigned int filter) {
    int result = 0;
    MapRayQuery query;
    MapAllHitCollector collector(m_physics);
    int num = static_cast<int>(lines.size());
    MapGroupFilter* group_filter = new (static_cast<int>(sizeof(MapGroupFilter))) MapGroupFilter;
    query.m_group_filter = group_filter;
    query.m_filter = filter;
    query.m_shapes = m_physics->m_shapes;
    for (int i = 0; i < num; ++i) {
        const __m128 end = _mm_setr_ps(lines[i].m_end[0], lines[i].m_end[1], lines[i].m_end[2], 0.0f);
        const __m128 start = _mm_setr_ps(lines[i].m_start[0], lines[i].m_start[1], lines[i].m_start[2], 0.0f);
        query.m_ray.Set(start, end);
        sub_140ca6530(m_physics, query, &collector);
    }
    int hits = collector.m_nodes.m_num;
    for (int i = 0; i < hits; ++i) {
        MapNode* node = collector.m_nodes.m_data[i];
        if (node->m_object->m_world == this) {
            node->SetLimit(0x80000004, 0);
            result = 1;
        }
    }
    sub_140ab7e60(query.m_group_filter);
    return result;
}

// With `only_active` an object without anything that moves gets no job, and one that runs already no second.
void MapWorld::QueueObjectUpdate(MapJobQueue* queue, float dt, int arg3, int deferred, int only_active) {
    DeleteRemoved(deferred);
    m_dt = dt;
    m_unknown07c = arg3;
    if (m_flags & 0x40000000) {
        SortUpdateJobs(0);
        m_flags &= ~0x40000000;
    }
    if (m_update_slots.size() > 0) {
        std::find_if(m_update_slots.begin(), m_update_slots.end(), [queue](const ObjectSlot& slot) -> bool {
            MapObject* object = slot.m_object;
            if (!object) return true;
            queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::sub_1403397a0), nullptr);
            return false;
        });
    } else {
        auto it = m_objects.begin();
        for (const auto end = m_objects.end(); it != end; ++it) {
            MapObject* object = *it;
            if (object && object->m_unknown020 && object->m_part_num > 0) {
                if (only_active) {
                    // Whether something of it still falls or can be moved.
                    int active = 0;
                    MapNode* node = object->sub_140337380(0);
                    if (node) {
                        if (node->m_break_body.IsValid()) {
                            if (node->GetBreakTime() > 0.0f || (node->m_flags & 0x10000000)) {
                                active = 1;
                            } else {
                                if (!node->m_breakable) {
                                    std::function<int(MapNode*)> falling = [&falling](MapNode* fragment) -> int {
                                        if (!fragment) return 0;
                                        if (fragment->m_break_time > 0.0f) return 1;
                                        if (falling(fragment->m_next)) return 1;
                                        if (falling(fragment->m_child)) return 1;
                                        return 0;
                                    };
                                    active = falling(node);
                                }
                                if (!active && node->m_break_body.IsValid()) {
                                    const MapNodeMoveData* move =
                                        static_cast<const MapNodeMoveData*>(node->m_data->GetBreakData());
                                    if (move && move->m_type) active = 1;
                                }
                            }
                        } else if (node->m_body.IsValid()) {
                            const MapNodeMoveData* move = node->m_data->GetMove();
                            if (move && move->m_type) active = 1;
                        }
                    }
                    MapObjectJobs& jobs = (*it)->m_jobs;
                    int queued = jobs.Has(0);
                    if (active) {
                        if (!queued) jobs.Set(0, SubmitObjectJob(queue, *it, &MapObject::sub_140339940, nullptr));
                    } else if (queued) {
                        jobs.Clear(0);
                    }
                } else {
                    queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::sub_1403397a0),
                                  nullptr);
                }
            } else if (only_active && object) {
                object->m_jobs.Clear(0);
            }
        }
    }
}

}  // namespace XG
