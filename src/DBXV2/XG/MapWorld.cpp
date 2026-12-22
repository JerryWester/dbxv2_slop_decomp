// XG::MapWorld: one loaded map with its objects.
#include "XG/MapWorld.h"

#include <string.h>
#include <algorithm>

#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "Job/Functor.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;

// The addresses next to the list of loaded maps.
extern int g_141495200;
extern __int64 g_141587a30;
extern int g_141587a38;

// A table of the Havok world: shape -> reference counted object.
struct MapShapeTable {
    struct Entry {
        void* key;
        void* value;
    };
    struct Map {
        int FindKey(void* const* key) const;  // 0x140ad8f40

        Entry* m_entries;  // +0x0
        int m_size;        // +0x8
        int m_last;        // +0xc
    };

    void Remove(void* shape);  // 0x140caac30

    unsigned char m_unknown00[0x40];
    Map m_map;  // +0x40
};

// The parts of the Havok world used here.
struct MapPhysicsView {
    unsigned char m_unknown000[0xa50];
    Monitor m_monitor;       // +0xa50
    MapShapeTable* m_shapes;  // +0xa78
};
static_assert(offsetof(MapPhysicsView, m_shapes) == 0xa78, "MapPhysicsView::m_shapes");

inline MapPhysicsView* View(MapPhysicsWorld* physics) { return reinterpret_cast<MapPhysicsView*>(physics); }

// Bodies that are not part of this unit; the names carry the address.
void* sub_1403030c0(MapPhysicsWorld* world, int kind);
void sub_14020ef00(MapPhysicsWorld* world);
void sub_1403085b0(MapPhysicsWorld* world);
void sub_140308740(MapPhysicsWorld* world);
void sub_140308290(MapPhysicsWorld* world);
void sub_140303920(MapPhysicsWorld* world, MapBodyId body);
void sub_14030ae00(MapShapeTable* shapes, MapCompoundShape* shape);
void sub_140ab7e60(void* object);  // removes a reference
int sub_140309f50(int arg);
void sub_140309230(EmMatrix* out, const EmMatrix* matrix);  // inverse of a rigid transform
int sub_1403311b0(const EmMatrix& a, const EmMatrix& b);   // equal
void sub_140323960(MapNode* node);
void sub_140326e60(void* object, float dt);
void sub_140333950(MapObject* object, int arg);
void sub_140333b40(MapObject* object, void* arg1, int arg2, void* arg3);
void sub_140334d10(MapObject* object, void* arg1, int arg2, int arg3);
int sub_140336d20(const MapObjectData* data, const MapShapeId& shape, int arg);
int sub_1403374a0(MapObject* object);
int sub_140337510(MapObject* object);
void sub_140338ac0(MapObject* object, const EmMatrix& matrix, int arg);
void sub_140339090(MapObject* object, void* animation, float rate, int arg3, int arg4, int arg5);
void sub_140339550(MapObject* object, void* animation, float rate, int arg3, int arg4, int arg5);
void sub_140339650(MapObject* object, float dt, unsigned int timer_flags, int arg3, int arg4);
void sub_140339f50(MapObject* object, float dt, int arg);
MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world);
void sub_14033b880(void* animation, float time);
void sub_1403314a0(MapObjectJobs* jobs, int kind);
int sub_1403314d0(MapObjectJobs* jobs, int kind);
void sub_140331ae0(MapObjectJobs* jobs, int kind, Job::HandlePrefix* job);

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

int MapWorld::AttachPhysics(MapPhysicsWorld* physics, int arg, unsigned __int64 flags) {
    unsigned int bits = static_cast<unsigned int>(flags);
    return AttachPhysics(physics, bits & 0x80000000, arg, flags & 0x7fffffff, 0);
}

void MapWorld::ForwardToObjects3b40(void* arg1, int arg2, void* arg3) {
    std::for_each(m_objects.begin(), m_objects.end(), [=](MapObject* object) {
        if (object) sub_140333b40(object, arg1, arg2, arg3);
    });
}

void MapWorld::ForwardFlagged4d10(void* arg) {
    std::for_each(m_objects.begin(), m_objects.end(), [=](MapObject* object) {
        if (object && (object->m_flags & 0x40000000)) sub_140334d10(object, arg, 0, 0);
    });
}

void MapWorld::ForwardAll4d10(void* arg) {
    std::for_each(m_objects.begin(), m_objects.end(), [=](MapObject* object) {
        if (object) sub_140334d10(object, arg, 1, 0);
    });
}

MapBodyId MapWorld::GetBodyId() const { return m_body; }

MapObject* MapWorld::FindObjectByShape(unsigned int key, int* part) const {
    if (!m_shape) return nullptr;
    MapObject* object = nullptr;
    MapShapeId shape(key >> static_cast<unsigned char>(0x20 - m_shape->m_key_bits));
    if (shape.IsValid() && shape.value < static_cast<int>(m_shape_objects.size())) {
        object = *m_shape_objects[shape.value];
        if (part) *part = sub_140336d20(object->m_data, shape, 0);
    }
    return object;
}

void* MapWorld::GetNode258(int index) const {
    if (index < 0 || index >= static_cast<int>(m_unknown258.size())) return nullptr;
    return m_unknown258[index];
}

const MapWorldEntry* MapWorld::GetEntry(int index) const {
    const MapWorldData* data = m_data;
    if (index < 0 || index >= data->m_entry_num) return nullptr;
    const MapWorldEntry* entries = data->GetEntries();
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

std::vector<void*>* MapWorld::FindDrawList390(MapNode* node, unsigned short animation, float frame,
                                              unsigned short clip) {
    DrawLists::iterator it = m_draw_lists390.find(MapDrawKey(node, clip, animation, frame));
    return it != m_draw_lists390.end() ? &it->second : nullptr;
}

std::vector<void*>* MapWorld::FindDrawList3a0(MapNode* node, unsigned short animation, float frame,
                                              unsigned short clip) {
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
            sub_140338ac0(object, matrix, 0);
        }
    }
    m_matrix.Row(0) = EmMathConst::mIdentity.Row(0);
    m_matrix.Row(1) = EmMathConst::mIdentity.Row(1);
    m_matrix.Row(2) = EmMathConst::mIdentity.Row(2);
    m_matrix.Row(3) = EmMathConst::mIdentity.Row(3);
}

// Forgets the maps that are still loaded and makes room for `count` maps.
void MapWorld::Initialize(int count) {
    DestroyAll(0);
    g_141587a58.reserve(count);
    g_141495200 = sub_140309f50(0);
    g_141587a30 = -1;
    g_141587a38 = -1;
}

void MapWorld::Collect(void* arg1, void* arg2, int arg3, void* arg4) {
    if (arg1) {
        Collect5090(arg1, arg2, arg3, arg4);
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
            if (m_objects[i]) sub_140339550(m_objects[i], arg3, 1.0f, -1, 1, 1);
        }
    }
    int count = static_cast<int>(g_141587a58.size());
    for (int i = 0; i < count; ++i) {
        MapWorld* world = g_141587a58[i];
        if (world && !world->m_unknown384) {
            std::for_each(world->m_nodes.begin(), world->m_nodes.end(), [](MapNode* node) { sub_140323960(node); });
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
    View(m_physics)->m_monitor.Lock();
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) sub_140333950(m_objects[i], 0);
    }
    if (m_body.IsValid()) {
        sub_140303920(m_physics, m_body);
        m_body = MapBodyId();
    }
    if (m_shape) {
        sub_14030ae00(View(m_physics)->m_shapes, m_shape);
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
    ReleaseShapes();
    ReleaseBodies();
    View(m_physics)->m_monitor.Unlock();
    sub_140308290(m_physics);
    m_physics = nullptr;
    m_shape_objects.clear();
}

void MapWorld::OnReleasePhysics(void* arg) {
    MapPhysicsWorld* physics = static_cast<MapPhysicsWorld*>(arg);
    if (!physics) return;
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) sub_140333950(m_objects[i], 0);
    }
    if (m_body.IsValid()) {
        sub_140303920(physics, m_body);
        m_body = MapBodyId();
    }
    if (m_shape) {
        MapShapeTable* shapes = View(physics)->m_shapes;
        MapCompoundShape* shape = m_shape;
        void* key = shape;
        int index = shapes->m_map.FindKey(&key);
        void* value = index <= shapes->m_map.m_last ? shapes->m_map.m_entries[index].value : nullptr;
        shapes->Remove(shape);
        if (value) sub_140ab7e60(value);
        sub_140ab7e60(m_shape);
        m_shape = nullptr;
    }
    ReleaseShapes();
    ReleaseBodies();
    m_physics = nullptr;
}

void MapWorld::Update8840(int index) {
    if (index >= 0 && index < static_cast<int>(g_141587a58.size())) {
        MapWorld* world = g_141587a58[index];
        if (world) world->Update8840();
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
    View(m_physics)->m_monitor.Lock();
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) m_objects[i]->Notify(arg);
    }
    View(m_physics)->m_monitor.Unlock();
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
            sub_140338ac0(object, moved, 0);
        }
    }
    m_matrix = matrix;
}

void MapWorld::SetName(const char* name) { m_name = name; }

void MapWorld::SetAnimation(void* animation, float rate, int arg3, int arg4, int arg5) {
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) sub_140339090(m_objects[i], animation, rate, arg3, arg4, arg5);
    }
}

void MapWorld::SortAll(int pass) {
    int count = static_cast<int>(g_141587a58.size());
    for (int i = 0; i < count; ++i) {
        if (g_141587a58[i]) g_141587a58[i]->Sort(pass);
    }
}

void MapWorld::Update(float dt, int arg2, int arg3) {
    Prepareb210(arg3);
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) sub_140339650(m_objects[i], dt, m_timer_flags, arg2, arg3);
    }
}

void MapWorld::UpdatePhysicsEffects(float dt) {
    if (m_physics) sub_14020ef00(m_physics);
}

void MapWorld::Update1f8(float dt) { sub_140326e60(m_unknown1f8, dt); }

void MapWorld::UpdateTimers(float dt, int arg) {
    m_timer_flags = 0;
    for (int i = 0; i < 4; ++i) {
        if (m_timers[i].Update(dt)) m_timer_flags |= 0x100 << i;
    }
    if (m_physics) {
        int count = static_cast<int>(m_objects.size());
        for (int i = 0; i < count; ++i) {
            MapObject* object = m_objects[i];
            if (object && (sub_1403374a0(object) || sub_140337510(object))) sub_140339f50(object, dt, arg);
        }
    }
}

// Like UpdateTimers, with one job for each object that needs an update.
void MapWorld::QueueUpdate(MapJobQueue* queue, float dt, int wait) {
    m_dt = dt;
    if (m_flags & 0x40000000) {
        Update35c0(0);
        m_flags &= ~0x40000000;
    }
    m_timer_flags = 0;
    for (int i = 0; i < 4; ++i) {
        if (m_timers[i].Update(dt)) m_timer_flags |= 0x100 << i;
    }
    if (m_update_slots.size() > 0) {
        std::find_if(m_update_slots.begin(), m_update_slots.end(), [queue](const ObjectSlot& slot) -> bool {
            MapObject* object = slot.m_object;
            if (!object) return true;
            queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnUpdateJob), nullptr);
            return false;
        });
    } else {
        std::for_each(m_objects.begin(), m_objects.end(), [queue, wait](MapObject*& entry) {
            if (entry && (sub_1403374a0(entry) || sub_140337510(entry))) {
                MapObject* object = entry;
                if (wait) {
                    if (!sub_1403314d0(&object->m_jobs, 1)) {
                        object = entry;
                        Job::HandlePrefix* job = queue->Submit(
                            new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnFirstUpdateJob), nullptr);
                        sub_140331ae0(&entry->m_jobs, 1, job);
                    }
                } else {
                    queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnUpdateJob), nullptr);
                }
            } else if (wait && entry) {
                sub_1403314a0(&entry->m_jobs, 1);
            }
        });
    }
}

}  // namespace XG
