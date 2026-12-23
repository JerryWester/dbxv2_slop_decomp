// The Clone functions allocate inside a terminate region.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "Job/Helper.h"

#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "XG/MapShadow.h"

// Last: a Windows macro in them breaks Job/Helper.h.
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "GE/Resource.h"
#undef GetObject

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
extern template void basic_string<char>::reserve(size_t);                     // 0x1402aec60
}  // namespace std

namespace XG {

// Bodies that are not part of this unit; the names carry the address.
void* sub_1403030c0(MapPhysicsWorld* world, int kind);
void sub_14031ea90(MapObjectModel* model, int channel, int arg1, int arg2);
void sub_140c80c50(MapPhysicsWorld* physics, const MapBodyId* body, int arg3, int arg4, int arg5);
void sub_140326690(MapWorld* world, void* arg1, int arg2, MapObject* object, void* arg3, void* arg4, int arg5, int arg6);
void sub_1403334b0(MapObject* object, MapPhysicsWorld* world, int arg);
void sub_14033e420(void* arg1, const void* arg2);
void sub_140303920(MapPhysicsWorld* physics, MapBodyId body);
void sub_140308560(MapPhysicsWorld* physics, MapBodyId body, int arg3);
void sub_140ab7e60(void* object);  // drops a reference
// Moves the animations on. The result says what has ended.
int sub_1403205e0(MapObjectModel* model, MapObject* object, float dt, int arg);
void sub_140320c10(MapObjectModel* model, float dt, int arg3, int arg4);
void sub_14001f580(MapObjectModel* model, Eva::EmDrawContext* context, MapObject* object);  // empty
void sub_14031d100(MapObjectModel* model, MapObject* object, int arg3, int arg4);
void sub_14032a3c0(MapNode* node, void* arg2, void* arg3, void* arg4, void* arg5);
void sub_140331db0(MapObject* object, void* arg2, void* arg3, void* arg4, void* arg5, const Eva::EmMatrix* matrix);
void sub_140333db0(MapObject* object, Eva::EmDrawContext* context, int flags, const MapDrawColor* color, int node);
void sub_140334a20(MapObject* object, Eva::EmDrawContext* context, int flags, const MapDrawColor* color, void* arg5);
void sub_140339090(MapObject* object, void* animation, float rate, int arg3, int arg4, int arg5);
void sub_140339550(MapObject* object, void* animation, float rate, int arg3, int arg4, int arg5);
int sub_140342b10(int kind);  // the bit of a material flag
void sub_140342be0(MapWorld* world, void* context, GE::VertexBuffer* buffer);  // releases it later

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

// The contact functor is created by the node (0x14032e440), outside this unit.
template class MapContactPointCallbackFunctor<void>;

void sub_140c819c0(MapPhysicsWorld* physics, const MapBodyId* body, int arg3, int arg4);  // removes the body

// What m_unknown228 points to, as far as the destructor needs it. GUESS: names.
struct MapObjectEvents {
    ~MapObjectEvents();       // folded with 0x14001f580, empty
    void Release();           // 0x14033e7b0
};

static inline void SetIdentity(Eva::EmMatrix* matrix) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    matrix->Row(0) = identity.Row(0);
    matrix->Row(1) = identity.Row(1);
    matrix->Row(2) = identity.Row(2);
    matrix->Row(3) = identity.Row(3);
}

// GUESS: the copy. It leaves no exception state in the constructor, as in XG/MapEvent.
static inline IMapPhantomCallbackFunctor* NewDefaultPhantomFunctor() {
    MapPhantomCallbackFunctor<void> functor(DefaultPhantomCallback);
    return new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(functor);
}

MapObject::MapObject() : m_body(MapBodyId::NoInit()) {
    m_data = nullptr;
    m_world = nullptr;
    m_source = nullptr;
    m_physics = nullptr;
    m_unknown020 = 0;
    m_name.reserve(0x20);
    m_name.assign("");
    m_unknown048 = 0;
    m_unknown04a = 0;
    m_shown_model = 0;
    m_flags = 0;
    m_unknown054 = -1;
    SetIdentity(&m_local);
    SetIdentity(&m_matrix);
    SetIdentity(&m_unknown0e0);
    m_shape = nullptr;
    m_first_shape = MapShapeId(0x7fff);
    m_unknown1b8 = 0;
    m_body = MapBodyId();
    m_part_num = 0;
    m_parts = nullptr;
    m_unknown250 = 0;
    m_model_num = 0;
    m_models = nullptr;
    m_has_unknown228 = 0;
    m_unknown228 = nullptr;
    m_update = nullptr;
    m_unknown218 = nullptr;
    m_phantom_enter = nullptr;
    m_phantom_leave = nullptr;
    m_next_update = nullptr;
    m_next_draw = nullptr;
    if (m_phantom_enter) delete m_phantom_enter;
    m_phantom_enter = NewDefaultPhantomFunctor();
    if (m_phantom_leave) delete m_phantom_leave;
    m_phantom_leave = NewDefaultPhantomFunctor();
    m_in_draw_list390 = 1;
    m_in_draw_list3a0 = 1;
    for (int i = 0; i < 4; ++i) m_unknown1d0[i] = nullptr;
    for (int i = 0; i < 4; ++i) m_instance_buffers[i] = nullptr;
}

MapObject::~MapObject() {
    for (int i = 0; i < 8; ++i) {
        if (m_jobs.m_handles[i]) {
            m_jobs.m_handles[i]->Detach();
            m_jobs.m_handles[i] = nullptr;
        }
    }
    if (m_world) {
        if (m_models) {
            m_world->AddFlags(0xc0000000);
        } else {
            m_world->AddFlags(0x40000000);
        }
    }
    if (m_physics && m_physics->HasBody(m_body)) sub_140c819c0(m_physics, &m_body, 1, 0);
    if (m_shape) sub_140ab7e60(m_shape);
    m_name = std::string();
    delete[] m_parts;
    if (m_has_unknown228 && m_unknown228) {
        static_cast<MapObjectEvents*>(m_unknown228)->Release();
        delete static_cast<MapObjectEvents*>(m_unknown228);
    }
    delete[] m_models;
    delete m_update;
    delete m_unknown218;
    delete m_phantom_enter;
    delete m_phantom_leave;
    for (GE::VertexBuffer*& buffer : m_unknown1d0) {
        if (buffer) {
            buffer->Release();
            buffer = nullptr;
        }
    }
    for (GE::VertexBuffer*& buffer : m_instance_buffers) {
        if (buffer) {
            buffer->Release();
            buffer = nullptr;
        }
    }
}

// Makes the object take part in the Havok world. Without force only an object
// that starts awake does.
void MapObject::Wake(int force, int deferred) {
    if ((m_flags & 0x80000000) || !m_physics || m_unknown020) return;
    if (!force && !(m_flags & 1)) return;
    m_unknown020 = 1;
    if (m_parts) {
        if (m_flags & 0x40) {
            if (m_body.IsValid()) {
                if (deferred) {
                    sub_1403082a0(m_physics, m_body);
                } else {
                    sub_140c80c50(m_physics, &m_body, 1, 2, 0);
                }
            }
        } else {
            m_parts->WakeAll(1, deferred);
        }
    }
    if (m_unknown228) sub_140326590(m_world, m_unknown228, 4, this, nullptr, nullptr, -1);
    if (!(m_flags & 0x40)) {
        for (int i = 0; i < m_model_num; ++i) GetModel(i)->StartPhysics(deferred);
    }
    m_world->m_flags |= 0xc0000000;
}

// Puts the object back to its state in the map file, or queues that for the
// next step of the physics world.
void MapObject::Reset(int deferred) {
    MapPhysicsWorld* physics = m_physics;
    if (!physics) {
        return;
    }
    if (deferred) {
        MapCallbackCommand command(
            physics, 0,
            new (nullptr, -1, nullptr) HavokCommandCallbackFunctor<MapObject>(this, &MapObject::OnResetCommand), nullptr);
        MapTaggedCommand* slot = static_cast<MapTaggedCommand*>(physics->AllocCommand(9));
        if (slot) {
            slot->tag = 0x80000008;
            slot->body = command;
        }
    } else {
        m_shown_model = m_unknown04a;
        Eva::EmMatrix matrix = m_local;
        m_matrix = *Game::Battle::PostMultiplyMatrix(&matrix, &m_world->m_matrix);
        if (m_has_unknown228) {
            sub_14033e420(m_unknown228, m_data->GetUnknown10());
        }
        if (m_flags & 0x40) {
            if (!(m_flags & 0x10)) {
                sub_1403334b0(this, m_physics, 0);
            }
        } else {
            ReleaseModelPhysics(0);
            if (m_parts) {
                m_parts->CreatePhysicsAll(nullptr);
            }
            CreateModelPhysics(m_physics);
        }
        for (int i = 0; i < m_model_num; ++i) {
            GetModel(i)->Restart(this);
        }
    }
}

void MapObject::OnResetCommand(void* arg) {
    Reset(0);
}

void MapObject::Notify(int arg) {
    if (static_cast<int>(m_flags) >= 0 && m_physics && m_unknown020 && m_unknown228) {
        sub_140326690(m_world, m_unknown228, 4, this, nullptr, nullptr, -1, arg);
    }
}

void MapObject::ClearFlag10000000(int with_parts) {
    m_flags &= ~0x10000000;
    if (with_parts && m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->ClearFlags(0x20000000);
        }
    }
}

void MapObject::ForwardToParts7a70(const void* arg1, int arg2) {
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->SetVelocity(static_cast<const Eva::EmVector*>(arg1), arg2);
        }
    }
}

void MapObject::SetBreakCheckCallback(MapBreakCheckCallbackFunctor<void>::Callback callback) {
    for (int i = 0; i < m_part_num; ++i) {
        GetPart(i)->SetBreakCheckCallback(callback);
    }
}

void MapObject::SetBreakOffCallback(MapBreakOffCallbackFunctor<void>::Callback callback) {
    for (int i = 0; i < m_part_num; ++i) {
        GetPart(i)->SetBreakOffCallback(callback);
    }
}

void MapObject::SetBreakPartsCallback(MapBreakPartsCallbackFunctor<void>::Callback callback) {
    for (int i = 0; i < m_part_num; ++i) {
        GetPart(i)->SetBreakPartsCallback(callback);
    }
}

void MapObject::SetContactPointCallback(MapContactPointCallbackFunctor<void>::Callback callback) {
    for (int i = 0; i < m_part_num; ++i) {
        GetPart(i)->SetContactPointCallback(callback);
    }
}

void MapObject::ForwardToParts7df0(int arg1, int arg2) {
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->SetUnknownE730(arg1, arg2);
        }
    }
}

void MapObject::SetFlag10000(int with_parts) {
    m_flags |= 0x10000;
    if (with_parts && m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->AddFlags(0x10000);
        }
    }
}

void MapObject::ForwardToParts7ec0(void* arg1, void* arg2, int arg3) {
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->SetVelocities(static_cast<const Eva::EmVector*>(arg1), static_cast<const Eva::EmVector*>(arg2), arg3);
        }
    }
}

void MapObject::ForwardToParts7f50(void* arg1, int arg2) {
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->SetUnknownEe70(static_cast<const Eva::EmVector*>(arg1), arg2);
        }
    }
}

void MapObject::SetAnimation(int clip, float frame, float rate, int next_clip, float arg5) {
    for (int i = 0; i < m_model_num; ++i) {
        for (int j = 0; j < 2; ++j) {
            GetModel(i)->SetClip(j, clip);
            if (frame >= 0.0f) {
                GetModel(i)->SetFrame(j, frame);
            }
            GetModel(i)->SetUnknown0c(j, arg5);
            GetModel(i)->SetRate(j, rate);
            GetModel(i)->SetNextClip(j, next_clip);
        }
    }
}

void MapObject::SetAnimationArgs(int arg1, int arg2) {
    for (int i = 0; i < m_model_num; ++i) {
        for (int j = 0; j < 2; ++j) {
            sub_14031ea90(GetModel(i), j, arg1, arg2);
        }
    }
}

void MapObject::SetAnimationArgs(int channel, int arg1, int arg2) {
    if (channel < 0) {
        for (int i = 0; i < m_model_num; ++i) {
            for (int j = 0; j < 2; ++j) {
                sub_14031ea90(GetModel(i), j, arg1, arg2);
            }
        }
    } else {
        for (int i = 0; i < m_model_num; ++i) {
            sub_14031ea90(GetModel(i), channel, arg1, arg2);
        }
    }
}

void MapObject::SetPhantomEnterCallback(MapPhantomCallbackFunctor<void>::Callback callback) {
    delete m_phantom_enter;
    if (!callback) {
        m_phantom_enter = new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(DefaultPhantomCallback);
    } else {
        m_phantom_enter = new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(callback);
    }
}

void MapObject::SetPhantomEnterFunctor(IMapPhantomCallbackFunctor* functor) {
    delete m_phantom_enter;
    if (!functor) {
        m_phantom_enter = new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(DefaultPhantomCallback);
    } else {
        m_phantom_enter = functor;
    }
}

void MapObject::SetPhantomLeaveCallback(MapPhantomCallbackFunctor<void>::Callback callback) {
    delete m_phantom_leave;
    if (!callback) {
        m_phantom_leave = new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(DefaultPhantomCallback);
    } else {
        m_phantom_leave = new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(callback);
    }
}

void MapObject::SetPhantomLeaveFunctor(IMapPhantomCallbackFunctor* functor) {
    delete m_phantom_leave;
    if (!functor) {
        m_phantom_leave = new (nullptr, -1, nullptr) MapPhantomCallbackFunctor<void>(DefaultPhantomCallback);
    } else {
        m_phantom_leave = functor;
    }
}

void MapObject::SetFlag20000(int enable) {
    if (enable) {
        m_flags |= 0x20000;
    } else {
        m_flags &= ~0x20000;
    }
}

void MapObject::ClearFlag20000000(int with_parts) {
    m_flags &= ~0x20000000;
    if (with_parts && m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->ClearFlags(0x40000000);
        }
    }
}

void MapObject::SetFlag20000000(int with_parts) {
    m_flags |= 0x20000000;
    if (with_parts && m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->AddFlags(0x40000000);
        }
    }
}

void MapObject::SetFlag200000() {
    m_flags |= 0x200000;
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->AddFlags(0x400000);
        }
    }
}

void MapObject::SetUpdateCallback(MapUpdateCallbackFunctor<void>::Callback callback) {
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->SetUpdateCallback(callback);
        }
    }
}

void MapObject::ClearFlag10000(int with_parts) {
    m_flags &= ~0x10000;
    if (with_parts && m_parts) {
        for (int i = 0; i < m_part_num; ++i) {
            GetPart(i)->ClearFlags(0x10000);
        }
    }
}

// Takes the bodies and shapes of the object out of the Havok world.
void MapObject::ReleasePhysics(int deferred) {
    for (int i = 0; i < m_model_num; ++i) GetModel(i)->ReleasePhysics(deferred);
    if (m_physics) {
        if (m_flags & 0x40) {
            if (m_physics->HasBody(m_body)) {
                if (deferred) {
                    sub_140308560(m_physics, m_body, 1);
                } else {
                    sub_140303920(m_physics, m_body);
                }
            }
            if (m_shape) {
                MapShapeTable* shapes = m_physics->m_shapes;
                MapShape* shape = m_shape;
                void* key = shape;
                int entry = shapes->m_map.FindKey(&key);
                void* value = entry <= shapes->m_map.m_last ? shapes->m_map.m_entries[entry].value : nullptr;
                shapes->Remove(shape);
                if (value) sub_140ab7e60(value);
                sub_140ab7e60(m_shape);
                m_shape = nullptr;
            }
            m_body = MapBodyId();
            m_unknown1a0 = std::vector<void*>();
            m_unknown1b8 = 0;
        } else if (m_parts) {
            m_parts->ReleasePhysics(deferred);
        }
        m_unknown020 = 0;
        m_physics = nullptr;
    }
}

int MapObject::GetDrawNum390(int node) const {
    if (node >= 0 && node < static_cast<int>(m_draws390.size())) return static_cast<int>(m_draws390[node].size());
    return 0;
}

int MapObject::GetDrawNum3a0(int node) const {
    if (node >= 0 && node < static_cast<int>(m_draws3a0.size())) return static_cast<int>(m_draws3a0[node].size());
    return 0;
}

MapNode* MapObject::sub_140337380(int index) const {
    if (index >= 0 && index < m_part_num) return &m_parts[index];
    return nullptr;
}

// Moves the animations on and reports those that have ended.
void MapObject::Update(float dt, int arg) {
    if (!m_unknown020) return;
    int events = 0;
    for (int i = 0; i < m_model_num; ++i) {
        events |= sub_1403205e0(GetModel(i), this, dt, arg);
        sub_140320c10(GetModel(i), dt, 1, arg);
    }
    if (events & 3) {
        MapEventData* data = static_cast<MapEventData*>(m_unknown228);
        if (data && (data->m_flags & 0x40000)) {
            sub_140326590(m_world, data, 0x40, this, nullptr, nullptr, -1);
        }
        if ((m_unknown250 & 0x40) && m_parts) m_parts->SendEventAll(0x40, nullptr);
    }
    if (events & 4) m_flags |= 0x100000;
    if (m_update) m_update->Invoke(this, dt);
}

// Updates the objects that share this job.
void MapObject::OnUpdateJob(Job::HandlePrefix* job) {
    MapObject* object = this;
    do {
        float dt = m_world->m_dt;
        if (object->m_unknown020) {
            int events = 0;
            for (int i = 0; i < object->m_model_num; ++i) {
                events |= sub_1403205e0(object->GetModel(i), object, dt, 1);
                sub_140320c10(object->GetModel(i), dt, 1, 1);
            }
            if (events & 3) {
                MapEventData* data = static_cast<MapEventData*>(object->m_unknown228);
                if (data && (data->m_flags & 0x40000)) {
                    sub_140326590(object->m_world, data, 0x40, object, nullptr, nullptr, -1);
                }
                if ((object->m_unknown250 & 0x40) && object->m_parts) object->m_parts->SendEventAll(0x40, nullptr);
            }
            if (events & 4) object->m_flags |= 0x100000;
            if (object->m_update) object->m_update->Invoke(object, dt);
        }
        object = object->m_next_update;
    } while (object);
    job->Detach();
}

// The same without detaching the job.
void MapObject::OnFirstUpdateJob(Job::HandlePrefix*) {
    MapObject* object = this;
    do {
        float dt = m_world->m_dt;
        if (object->m_unknown020) {
            int events = 0;
            for (int i = 0; i < object->m_model_num; ++i) {
                events |= sub_1403205e0(object->GetModel(i), object, dt, 1);
                sub_140320c10(object->GetModel(i), dt, 1, 1);
            }
            if (events & 3) {
                MapEventData* data = static_cast<MapEventData*>(object->m_unknown228);
                if (data && (data->m_flags & 0x40000)) {
                    sub_140326590(object->m_world, data, 0x40, object, nullptr, nullptr, -1);
                }
                if ((object->m_unknown250 & 0x40) && object->m_parts) object->m_parts->SendEventAll(0x40, nullptr);
            }
            if (events & 4) object->m_flags |= 0x100000;
            if (object->m_update) object->m_update->Invoke(object, dt);
        }
        object = object->m_next_update;
    } while (object);
}

// Object numbers of a list, by an offset from its start.
static inline const short* GetObjectNumbers(const MapObjectList* list) {
    const unsigned int offset = list->m_unknown08;
    return offset ? reinterpret_cast<const short*>(reinterpret_cast<const char*>(list) + offset) : nullptr;
}

MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world) {
    if (index < 0 || index >= list->m_count) return nullptr;
    return world->GetObject(GetObjectNumbers(list)[index]);
}

// Whether two matrices are the same.
int sub_1403311b0(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    return a.m[0][0] == b.m[0][0] && a.m[0][1] == b.m[0][1] && a.m[0][2] == b.m[0][2] && a.m[0][3] == b.m[0][3] &&
           a.m[1][0] == b.m[1][0] && a.m[1][1] == b.m[1][1] && a.m[1][2] == b.m[1][2] && a.m[1][3] == b.m[1][3] &&
           a.m[2][0] == b.m[2][0] && a.m[2][1] == b.m[2][1] && a.m[2][2] == b.m[2][2] && a.m[2][3] == b.m[2][3] &&
           a.m[3][0] == b.m[3][0] && a.m[3][1] == b.m[3][1] && a.m[3][2] == b.m[3][2] && a.m[3][3] == b.m[3][3];
}

void MapObjectJobs::Clear() {
    for (int i = 0; i < 8; ++i) {
        if (m_handles[i]) {
            m_handles[i]->Detach();
            m_handles[i] = nullptr;
        }
    }
}

void MapObjectJobs::Clear(int kind) {
    if (m_handles[kind]) {
        m_handles[kind]->Detach();
        m_handles[kind] = nullptr;
    }
}

int MapObjectJobs::Has(int kind) const { return m_handles[kind] != nullptr; }

void MapObjectJobs::Set(int kind, Job::HandlePrefix* job) {
    if (m_handles[kind]) m_handles[kind]->Detach();
    m_handles[kind] = job;
}

// Copies a vector with length one. A zero vector stays as it is.
void sub_140331a90(Eva::EmVector& out, const Eva::EmVector& in) {
    out = in;
    float length = sqrtf(out.x * out.x + out.y * out.y + out.z * out.z);
    if (length != 0.0f) out.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), out.v);
}

void MapObject::AttachModels(void* arg1, void* arg2, void* arg3, void* arg4) {
    if (!(m_flags & 0x10) || !m_source || !m_parts) return;
    if (m_flags & 0x40) {
        sub_140331db0(this, arg1, arg2, arg3, arg4, &Eva::EmMathConst::mIdentity);
    } else {
        for (int i = 0; i < m_part_num; ++i) sub_14032a3c0(GetPart(i), arg1, arg2, arg3, arg4);
    }
}

void MapObject::LinkDrawAfter(MapObject* previous) {
    if (previous) previous->m_next_draw = this;
    m_next_draw = nullptr;
}

void MapObject::LinkUpdateAfter(MapObject* previous) {
    if (previous) previous->m_next_update = this;
    m_next_update = nullptr;
}

// Adds the shown model to the shadow map and remembers whether it is in reach.
int MapObject::AddToShadow(MapShadow* shadow, float height) {
    m_flags &= ~0x40000000;
    if (!(m_flags & 2) || !HasShownModel()) return 0;
    int result = GetModel(m_shown_model)->AddToShadow(shadow, height);
    if (result) m_flags |= 0x40000000;
    return result;
}

void MapObject::CreateModelPhysics(MapPhysicsWorld* physics) {
    for (int i = 0; i < m_model_num; ++i) GetModel(i)->CreatePhysics(physics);
}

void MapObject::ReleaseModelPhysics(int deferred) {
    for (int i = 0; i < m_model_num; ++i) GetModel(i)->ReleasePhysics(deferred);
}

// Collects the object for a pass. The flags of the pass choose the kinds of
// objects; 0x400 and 0x800 are drawn after the rest, the last with a color.
void MapObject::Collect(Eva::EmDrawContext* context, int flags, const MapDrawColor* color) {
    if (m_flags & 0x10000) return;
    if ((flags & 0x100) && !(m_flags & 0x40000000)) return;
    if (!(flags & 0x200) && !m_unknown020) return;
    switch (m_unknown048) {
    case 0:
        if (flags & 0x10) break;
        return;
    case 1:
        if (flags & 0x20) break;
        return;
    default:
        if (flags & 0x40) break;
        return;
    }
    context->SetFrustumCullingEnable(~(m_flags >> 2) & 1, nullptr, nullptr);
    sub_140334a20(this, context, flags & ~0xc00, nullptr, nullptr);
    if (m_unknown048 & 0x8100) return;
    if (flags & 0x400) sub_140334a20(this, context, flags & ~0x800, nullptr, nullptr);
    if (flags & 0x800) sub_140334a20(this, context, flags & ~0x400, color, nullptr);
}

void MapObject::OnCollectJob(Job::HandlePrefix* job) {
    MapWorld* world = m_world;
    MapDrawPass* pass = &world->m_passes[static_cast<int>(reinterpret_cast<__int64>(job->GetTarget()))];
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(pass->scene));
    device->SetPrioritySubScene(pass->sub_scene);
    device->ApplyPriority();
    MapObject* object = this;
    do {
        if ((!object->m_in_draw_list390 && !(object->m_flags & 0x40)) || (pass->flags & 0x806)) {
            object->Collect(context, pass->flags, pass->color);
        }
        object = object->m_next_draw;
    } while (object);
    if (pass->flags & 0x6000) {
        object = this;
        do {
            if (!(object->m_flags & 0x20000000) && object->HasShownModel() && !(object->m_flags & 0x40) &&
                (pass->flags & 0x2000)) {
                sub_14001f580(object->GetModel(object->m_shown_model), context, object);
            }
            object = object->m_next_draw;
        } while (object);
    }
    job->Detach();
}

void MapObject::OnCollectListJob(Job::HandlePrefix* job) {
    MapWorld* world = m_world;
    unsigned __int64 target = reinterpret_cast<unsigned __int64>(job->GetTarget());
    MapDrawPass* pass = &world->m_passes[static_cast<unsigned short>(target)];
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(pass->scene));
    device->SetPrioritySubScene(pass->sub_scene);
    device->ApplyPriority();
    int node = 0;
    if (m_flags & 0x40) {
        node = static_cast<int>(reinterpret_cast<unsigned __int64>(job->GetTarget()) >> 24);
    } else if (FindModel(m_shown_model)) {
        node = FindModel(m_shown_model)->m_node_index;
    }
    sub_140333db0(this, context, pass->flags, pass->color, node);
    job->Detach();
}

void MapObject::Draw(Eva::EmDrawContext* context, int custom, void* arg3) {
    if ((m_flags & 0x10000) || !(m_flags & 0x40000000) || !m_unknown020) return;
    if (!arg3) context->SetFrustumCullingEnable(0, nullptr, nullptr);
    int has_flag = HasMaterialFlag(sub_140342b10(1));
    if (custom) {
        if (!has_flag && !(m_flags & 0x1000)) return;
    } else {
        if (has_flag && !(m_flags & 0x1000)) return;
    }
    if ((m_flags & 0x20000000) || !HasShownModel() || !(m_flags & 0x40000000)) return;
    switch (GetModel(m_shown_model)->GetDrawKind()) {
    case 0:
        DrawSingle(context, custom);
        break;
    case 1:
        DrawInstanced(context, custom, arg3);
        break;
    }
}

// A mirror image is drawn through the object it was made for.
void MapObject::DrawSingle(Eva::EmDrawContext* context, int custom) {
    MapObjectModel* model = GetModel(m_shown_model);
    if (model->m_mirror_flags & 1) {
        m_shown_model = model->m_object->m_shown_model;
        if (!HasShownModel()) return;
        model = GetModel(m_shown_model);
    }
    sub_14031d100(model, this, 0x171, 0);
    model->Draw(context, nullptr);
}

void MapObject::DrawInstanced(Eva::EmDrawContext* context, int custom, void* arg3) {
    MapObjectModel* model = GetModel(m_shown_model);
    if (model->m_mirror_flags & 1) {
        m_shown_model = model->m_object->m_shown_model;
        if (!HasShownModel()) return;
        model = GetModel(m_shown_model);
    }
    sub_14031d100(model, this, 0x171, 0);
    if (custom) {
        model->DrawCustom(context, arg3);
    } else {
        model->Draw(context, arg3);
    }
}

void MapObject::DrawAlways(Eva::EmDrawContext* context) {
    context->SetFrustumCullingEnable(~(m_flags >> 2) & 1, nullptr, nullptr);
    if ((m_flags & 0x20000000) || !HasShownModel()) return;
    switch (GetModel(m_shown_model)->GetDrawKind()) {
    case 0:
        DrawSingle(context, 0);
        break;
    case 1:
        DrawInstanced(context, 0, nullptr);
        break;
    }
}

float MapObject::GetUnknown5950() const {
    const MapObjectModel* model = FindModel(m_shown_model);
    return model ? model->m_radius : 0.0f;
}

const char* MapObject::GetSourceText() const {
    if (!m_source || m_source->m_kind != 1) return nullptr;
    const MapObjectSource::Entry* entry = m_source->m_resource->GetEntry();
    if (!entry) return nullptr;
    const char* text = entry->GetText()->GetText();
    return entry->m_kind == 1 ? text : nullptr;
}

MapObjectModel* MapObject::GetShownModel(int index) const { return FindModel(index); }

Eva::EmMaterialContainer* MapObject::GetMaterials(int index) const { return FindMaterials(index); }

Eva::EmObject* MapObject::GetEvaObject(int index) const {
    if (index < 0 || index >= m_model_num) return nullptr;
    return m_models[index].m_eva_objects[0];
}

Eva::EmTextureContainer* MapObject::GetTextures(int index) const {
    if (index < 0 || index >= m_model_num) return nullptr;
    MapTextureResource* textures = m_models[index].m_textures;
    return textures ? textures->m_textures : nullptr;
}

// The index of the instance a child shape belongs to, or -1.
int MapObject::GetInstance(const MapShapeId& shape, void** instance) const {
    if (!(m_flags & 0x40) || !shape.IsValid() || !m_first_shape.IsValid() || m_instances.size() == 0) return -1;
    int index = shape.value - m_first_shape.value;
    if (instance && index >= 0 && index < static_cast<int>(m_unknown1a0.size())) *instance = m_unknown1a0[index];
    return index / m_unknown1b8;
}

int MapObject::GetInstance(unsigned int key, void** instance) const {
    if (!(m_flags & 0x40) || !m_shape || !m_first_shape.IsValid() || m_instances.size() == 0) return -1;
    int result = -1;
    MapShapeId shape(key >> static_cast<unsigned char>(0x20 - m_shape->m_key_bits));
    if (shape.IsValid() && shape.value < static_cast<int>(m_unknown1a0.size())) {
        if (instance) *instance = m_unknown1a0[shape.value];
        result = (shape.value - m_first_shape.value) / m_unknown1b8;
    }
    return result;
}

// The place of an instance without its scale.
int MapObject::GetInstanceMatrix(int index, Eva::EmMatrix& matrix) const {
    if (!(m_flags & 0x40) || index < 0 || index >= static_cast<int>(m_instances.size())) return 0;
    const Eva::EmMatrix& source = m_instances[index];
    sub_140331a90(matrix.Row(0), source.Row(0));
    sub_140331a90(matrix.Row(1), source.Row(1));
    sub_140331a90(matrix.Row(2), source.Row(2));
    matrix.Row(3) = source.Row(3);
    return 1;
}

float MapObject::GetFrame(int channel) const {
    return m_models ? m_models[m_shown_model].GetFrame(channel) : 0.0f;
}

int MapObject::GetClip(int channel) const {
    return m_models ? m_models[m_shown_model].m_channels[channel].clip : 0;
}

MapNode* MapObject::sub_1403373b0(const char* name) const {
    for (int i = 0; i < m_part_num; ++i) {
        if (strcmp(m_parts[i].m_name->c_str(), name) == 0) return GetPart(i);
    }
    return nullptr;
}

void* MapObject::GetUnknown7490() const { return m_unknown228; }

int MapObject::HasAnimation() const {
    for (int i = 0; i < m_model_num; ++i) {
        if (GetModel(i)->HasAnimation()) return 1;
    }
    return 0;
}

int MapObject::HasUnknown7510() const {
    return m_models ? m_models[m_shown_model].m_physics != nullptr : 0;
}

// Whether a material of the shown model has a custom flag.
int MapObject::HasMaterialFlag(unsigned int flag) const {
    if (!HasShownModel() || !FindModel(m_shown_model)) return 0;
    Eva::EmMaterialContainer* container = FindMaterials(m_shown_model);
    if (!container) return 0;
    for (int i = 0; i < container->GetSize(); ++i) {
        Eva::EmMaterial* material = container->GetMaterial(i);
        if (material) {
            Eva::EmContextParameter* parameter = material->GetContextParameter();
            if (parameter && parameter->IsCustomFlag(flag)) return 1;
        }
    }
    return 0;
}

void MapObject::OnAnimationJob(Job::HandlePrefix* job) {
    MapWorld* world = m_world;
    int arg4 = world->m_unknown098;
    void* animation = world->m_animation;
    void* unknown0a8 = world->m_unknown0a8;
    float rate = world->m_animation_rate;
    int arg3 = world->m_unknown094;
    MapObject* object = this;
    do {
        sub_140339090(object, animation, rate, arg3, arg4, 1);
        sub_140339550(object, unknown0a8, rate, arg3, arg4, 1);
        object = object->m_next_draw;
    } while (object);
    job->Detach();
}

void MapObject::OnFirstAnimationJob(Job::HandlePrefix* job) {
    MapWorld* world = m_world;
    int arg4 = world->m_unknown098;
    void* animation = world->m_animation;
    void* unknown0a8 = world->m_unknown0a8;
    float rate = world->m_animation_rate;
    int arg3 = world->m_unknown094;
    MapObject* object = this;
    do {
        sub_140339090(object, animation, rate, arg3, arg4, 1);
        sub_140339550(object, unknown0a8, rate, arg3, arg4, 1);
        object = object->m_next_draw;
    } while (object);
}

// Makes the buffer for `count` matrices, or keeps the one of the last frame,
// and fills it.
void MapObject::UpdateInstanceBuffer(void* context, GE::VertexBuffer** result, unsigned int count, const void* data,
                                     int index) {
    GE::VertexBuffer** slot = &m_instance_buffers[index];
    unsigned int old_count = 0;
    if (*slot) old_count = (*slot)->GetCreationDesc().size / sizeof(Eva::EmMatrix);
    if (old_count != count) {
        if (*slot) {
            sub_140342be0(m_world, context, *slot);
            *slot = nullptr;
        }
        GE::VertexBufferCreationDesc desc;
        desc.stride = sizeof(Eva::EmMatrix);
        desc.size = count * sizeof(Eva::EmMatrix);
        desc.usage = 0x10000;
        desc.data = nullptr;
        GE::CreateVertexBuffer(desc, slot, "InstanceShadowBuffer");
    }
    if (data) {
        void* target = nullptr;
        (*slot)->Map(&target, 0);
        memcpy(target, data, count * sizeof(Eva::EmMatrix));
        (*slot)->Unmap();
    }
    *result = *slot;
}

}  // namespace XG
