// XG::MapWorld: one loaded map with its objects.
#include "XG/MapWorld.h"

#include <string.h>
#include <algorithm>

#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "Job/Functor.h"
#include "XG/Heap.h"
#include "XG/MapFile.h"
#include "XG/Monitor.h"

// Last: a Windows macro in them breaks Job/Helper.h.
#include "Eva/EmDrawContext.h"
#include "Game/Common/GameRenderPass.h"
#undef GetObject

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

// Bodies that are not part of this unit; the names carry the address.
void* sub_1403030c0(MapPhysicsWorld* world, int kind);
void sub_14020ef00(MapPhysicsWorld* world);
void sub_1403085b0(MapPhysicsWorld* world);
void sub_140308740(MapPhysicsWorld* world);
void sub_140308290(MapPhysicsWorld* world);
int sub_140309f50(int arg);
void sub_140309230(EmMatrix* out, const EmMatrix* matrix);  // inverse of a rigid transform
int sub_1403311b0(const EmMatrix& a, const EmMatrix& b);   // equal
void sub_140323960(MapModelNode* node);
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

extern int g_1415877c8;  // set while the map files are owned by someone else
void sub_14030fa50(MapPhysicsWorld* physics, MapBodyId body, void* user_data, int arg4, int arg5);
void sub_14030fb20(const char* path, char** name, const char** world_name);  // splits "world/name"
MapObject* sub_1403322e0(MapObject* source, const char* name, int arg);      // a copy
void sub_140323360(MapModelNode* node);
void sub_140331450(MapObjectJobs* jobs);
int sub_140336cd0(MapObject* object, int node);
int sub_1403372a0(MapObject* object, int node);
void sub_140337650(MapObject* object, int arg2, int arg3, int arg4);
void sub_140343c60(std::vector<std::string>* list);  // clears it
void sub_140343020(MapWorld* world, int arg);
Job::HandlePrefix* sub_140341690(MapJobQueue* queue, MapObject* object, void (MapObject::*callback)(Job::HandlePrefix*),
                                 void* owner);
void sub_140341710(MapJobQueue* queue, MapObject* object, void (MapObject::*callback)(Job::HandlePrefix*), void* owner);

namespace {

inline MapWorld* GetWorld(int index) {
    if (index < 0 || index >= static_cast<int>(g_141587a58.size())) return nullptr;
    return g_141587a58[index];
}

}  // namespace

// A counted reference to an object of the Havok world.
struct MapPhysicsRef {
    MapPhysicsRef() {}
    ~MapPhysicsRef() {
        if (object) sub_140ab7e60(object);
    }

    void* object;
};

struct MapPhysicsArray {
    MapPhysicsArray() {}
    ~MapPhysicsArray();  // 0x140ab94f0

    unsigned char m_unknown00[0x10];
};

// What a new body of the Havok world is made from. Opaque but for the shape.
struct MapBodyInfo {
    MapBodyInfo();  // 0x140c7df50

    MapShape* m_shape;  // +0x00
    unsigned char m_unknown08[0x10];
    MapPhysicsArray m_unknown18;  // +0x18
    unsigned char m_unknown28;    // +0x28
    unsigned char m_unknown29[0x4f];
    MapPhysicsRef m_unknown78;  // +0x78
    unsigned char m_unknown80[0x10];
    MapPhysicsRef m_unknown90;  // +0x90
    unsigned char m_unknown98[8];
};
static_assert(sizeof(MapBodyInfo) == 0xa0, "MapBodyInfo");
static_assert(offsetof(MapBodyInfo, m_unknown90) == 0x90, "MapBodyInfo::m_unknown90");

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

std::vector<MapObject*>* MapWorld::FindDrawList390(MapModelNode* node, unsigned short animation, float frame,
                                              unsigned short clip) {
    DrawLists::iterator it = m_draw_lists390.find(MapDrawKey(node, clip, animation, frame));
    return it != m_draw_lists390.end() ? &it->second : nullptr;
}

std::vector<MapObject*>* MapWorld::FindDrawList3a0(MapModelNode* node, unsigned short animation, float frame,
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
            if (m_objects[i]) sub_140339550(m_objects[i], arg3, 1.0f, -1, 1, 1);
        }
    }
    int count = static_cast<int>(g_141587a58.size());
    for (int i = 0; i < count; ++i) {
        MapWorld* world = g_141587a58[i];
        if (world && !world->m_unknown384) {
            std::for_each(world->m_nodes.begin(), world->m_nodes.end(), [](MapModelNode* node) { sub_140323960(node); });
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
    m_physics->m_monitor.Lock();
    int count = static_cast<int>(m_objects.size());
    for (int i = 0; i < count; ++i) {
        if (m_objects[i]) sub_140333950(m_objects[i], 0);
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
    ReleaseShapes();
    ReleaseBodies();
    m_physics->m_monitor.Unlock();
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
    ReleaseShapes();
    ReleaseBodies();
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
    DeleteRemoved(arg3);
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

// Adds a copy of an object of this map under a new name.
MapObject* MapWorld::AddObject(MapObject* source, const char* name) {
    if (!source || source->m_world != this || FindObject(name)) return nullptr;
    MapObject* object = sub_1403322e0(source, name, 0);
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
        sub_140343020(this, 0);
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
                    sub_140341710(queue, object, &MapObject::OnCollectListJob,
                                  reinterpret_cast<void*>((reinterpret_cast<size_t>(list[1]) << 24) | list_index));
                } else {
                    sub_140341710(queue, object, &MapObject::OnCollectListJob, reinterpret_cast<void*>(list_index));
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
                    sub_140341710(queue, object, &MapObject::OnCollectJob, owner);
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
        sub_14030fb20(path, &name, &world_name);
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
        sub_14030fb20(path, &name, &world_name);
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
    std::for_each(m_nodes.begin(), end, [](MapModelNode* node) { sub_140323360(node); });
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
    std::vector<MapObject*>::iterator end = m_objects.end();
    std::for_each(m_objects.begin(), end, [](MapObject* object) {
        if (object) sub_140331450(&object->m_jobs);
    });
    int num = m_data->m_object_num;
    if (m_physics) {
        m_physics->m_monitor.Lock();
        if (m_shape) {
            if (m_body.IsValid()) sub_140303920(m_physics, m_body);
            MapBodyInfo info;
            info.m_shape = m_shape;
            info.m_unknown28 = 0;
            m_body = m_physics->AddBody(info, 2, 0);
            sub_14030fa50(m_physics, m_body, this, 0, 0);
        }
        int i = 0;
        for (; i < num; ++i) {
            if (m_objects[i]) {
                sub_140337650(m_objects[i], 0, 1, 0);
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
                    if (!sub_1403314d0(&object->m_jobs, 4)) {
                        Job::HandlePrefix* job = sub_140341690(queue, entry, &MapObject::OnFirstAnimationJob, nullptr);
                        sub_140331ae0(&entry->m_jobs, 4, job);
                    }
                } else {
                    queue->Submit(new (nullptr, -1, nullptr) Job::Functor<MapObject>(object, &MapObject::OnAnimationJob),
                                  nullptr);
                }
            } else if (wait && entry) {
                sub_1403314a0(&entry->m_jobs, 4);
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
        std::for_each(m_nodes.begin(), end, [](MapModelNode* node) { node->m_draw_num390 = 0; });
    } else if (pass == 1) {
        m_draw_num3a0 = 0;
        m_draw_lists3a0.clear();
        for (MapModelNode* node : m_nodes) node->m_draw_num3a0 = 0;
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
                int num = static_cast<int>(model->m_node_ids.size());
                for (int i = 0; i < num; ++i) {
                    MapModelNode* node = model->GetNode(i);
                    if (node && sub_140336cd0(object, i) > 0) {
                        ++node->m_draw_num390;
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
                int num = static_cast<int>(model->m_node_ids.size());
                if (model->m_node) {
                    ++model->m_node->m_draw_num3a0;
                    key.node = model->m_node;
                    m_draw_lists3a0[key].push_back(object);
                    m_draw_lists3a0[key].push_back(nullptr);
                    m_draw_num3a0 = 1;
                    object->m_in_draw_list3a0 = 1;
                } else {
                    for (int i = 0; i < num; ++i) {
                        MapModelNode* node = model->GetNode(i);
                        if (node && sub_1403372a0(object, i) > 0) {
                            DrawLists::iterator last = m_draw_lists3a0.end();
                            DrawLists::iterator found = last;
                            ++node->m_draw_num3a0;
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
                    ++node->m_draw_num390;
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
                    ++node->m_draw_num3a0;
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
        MapResource258* entry = m_unknown258[i];
        if (entry) delete entry;
    }
    m_unknown258.clear();
    count = static_cast<int>(m_nodes.size());
    for (int i = 0; i < count; ++i) {
        MapModelNode* entry = m_nodes[i];
        if (entry) delete entry;
    }
    m_nodes.clear();
    count = static_cast<int>(m_unknown2a0.size());
    for (int i = 0; i < count; ++i) {
        MapResource2a0* entry = m_unknown2a0[i];
        if (entry) delete entry;
    }
    m_unknown2a0.clear();
    count = static_cast<int>(m_unknown2b8.size());
    for (int i = 0; i < count; ++i) {
        MapResource2b8* entry = m_unknown2b8[i];
        if (entry) delete entry;
    }
    m_unknown2b8.clear();
    count = static_cast<int>(m_unknown2d0.size());
    for (int i = 0; i < count; ++i) {
        MapResource2d0* entry = m_unknown2d0[i];
        if (entry) delete entry;
    }
    m_unknown2d0.clear();
    if (m_file) {
        if (!g_1415877c8) delete m_file;
        m_file = nullptr;
    }
    m_unknown1f0 = 0;
    if (m_data && (m_flags & 0x4000000)) {
        operator delete(const_cast<MapWorldData*>(m_data));
        m_data = nullptr;
    }
    sub_140343c60(&m_unknown3b0);
    ClearDrawLists();
}

// Deletes the objects that asked for it.
void MapWorld::DeleteRemoved(int deferred) {
    std::vector<MapObject*>::iterator end = m_objects.end();
    int index = 0;
    for (std::vector<MapObject*>::iterator it = m_objects.begin(); it != end; ++it, ++index) {
        MapObject* object = *it;
        if (object && (object->m_flags & 0x80000000)) {
            if (deferred) sub_140333950(object, deferred);
            delete object;
            if (static_cast<unsigned int>(index) == m_objects.size() - 1) {
                m_objects.pop_back();
                break;
            }
            *it = nullptr;
        }
    }
}

}  // namespace XG
