// The Clone functions allocate inside a terminate region.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "Job/Helper.h"

#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAttachPhysics.h"
#include "XG/MapShadow.h"

// Last: a Windows macro in them breaks Job/Helper.h.
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/ModelRenderer.h"
#include "GE/Resource.h"
#include "render_pass_x64/Game/Common/System/RenderSettings.h"
#undef GetObject

namespace std {
extern template void basic_string<char>::reserve(size_t);                     // 0x1402aec60
extern template void vector<XG::Eva::EmMatrix>::_Assign_range(XG::Eva::EmMatrix*, XG::Eva::EmMatrix*,
                                                              forward_iterator_tag);  // 0x1403304c0
extern template void _Destroy_range<allocator<vector<void*>>>(vector<void*>*, vector<void*>*,
                                                              allocator<vector<void*>>&);  // 0x140330620
}  // namespace std

namespace XG {

// Asked before a model is drawn; 0 leaves the model out. Demo/Stage.cpp declares it for itself.
struct IMapDrawCallbackFunctor {
    virtual ~IMapDrawCallbackFunctor() {}
    virtual IMapDrawCallbackFunctor* Clone() const = 0;
    virtual int Invoke(MapObjectModel* model, Eva::EmDrawContext* context, int flags, const MapDrawColor* color) = 0;
};

// Bodies that are not part of this unit; the names carry the address.
void* sub_1403030c0(MapPhysicsWorld* world, int kind);
void sub_14031ea90(MapObjectModel* model, int channel, int arg1, int arg2);
void sub_140c80c50(MapPhysicsWorld* physics, const MapBodyId* body, int arg3, int arg4, int arg5);
void sub_140326690(MapWorld* world, void* arg1, int arg2, MapObject* object, void* arg3, void* arg4, int arg5, int arg6);
void sub_1403334b0(MapObject* object, MapPhysicsWorld* world, int arg);
void sub_14033e420(void* arg1, const void* arg2);
MapEventData* sub_14033d830(const void* data);  // makes one from its record or from another
void sub_140303920(MapPhysicsWorld* physics, MapBodyId body);
void sub_14031efd0(MapObjectModel* model);  // the model moves its bones and parts
int sub_140346050(const MapWorld* world, const MapObject* object);
void sub_140309230(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);  // the inverse
void sub_140308c20(MapPhysicsWorld* physics, MapBodyId body, const MapVector4* transform);
void sub_140c9c4f0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4* transform, int arg4);
extern const MapVector4 g_1414c6b90[3];  // the unit rotation
void sub_140308560(MapPhysicsWorld* physics, MapBodyId body, int arg3);
void sub_140ab7e60(void* object);  // drops a reference
// Moves the animations on. The result says what has ended.
int sub_1403205e0(MapObjectModel* model, MapObject* object, float dt, int arg);
void sub_140320c10(MapObjectModel* model, float dt, int arg3, int arg4);
void sub_14001f580(MapObjectModel* model, Eva::EmDrawContext* context, MapObject* object);  // empty
void sub_14031d100(MapObjectModel* model, MapObject* object, int arg3, int arg4);
void sub_14032a3c0(MapNode* node, void* arg2, void* arg3, void* arg4, void* arg5);
void sub_140331db0(MapObject* object, void* arg2, void* arg3, void* arg4, void* arg5, const Eva::EmMatrix* matrix);
// Whether the camera cannot see the points or the sphere around them.
int sub_14033b3b0(const Eva::EmVector* points, int num, const Eva::EmVector& center, float radius, float far_z);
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
    for (int i = 0; i < 4; ++i) m_draw_buffers[i] = nullptr;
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
    for (GE::VertexBuffer*& buffer : m_draw_buffers) {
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
            sub_14033e420(m_unknown228, m_data->GetProperties());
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

MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world) {
    if (index < 0 || index >= list->m_count) return nullptr;
    return world->GetObject(list->GetObjectNumbers()[index]);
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
    DrawPass(context, flags & ~0xc00, nullptr, nullptr);
    if (m_unknown048 & 0x8100) return;
    if (flags & 0x400) DrawPass(context, flags & ~0x800, nullptr, nullptr);
    if (flags & 0x800) DrawPass(context, flags & ~0x400, color, nullptr);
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
    DrawList(context, pass->flags, pass->color, node);
    job->Detach();
}

// The body of Draw. The game has it once more in DrawList, which also calls Draw.
__forceinline void MapObject::DrawModel(Eva::EmDrawContext* context, int custom, void* arg3) {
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

void MapObject::Draw(Eva::EmDrawContext* context, int custom, void* arg3) { DrawModel(context, custom, arg3); }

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
        object->UpdateView(static_cast<Eva::EmCamera*>(animation), rate, arg3, arg4, 1);
        object->TestShadow(static_cast<MapModelTest*>(unknown0a8), rate, arg3, arg4, 1);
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
        object->UpdateView(static_cast<Eva::EmCamera*>(animation), rate, arg3, arg4, 1);
        object->TestShadow(static_cast<MapModelTest*>(unknown0a8), rate, arg3, arg4, 1);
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

// Colors for the eight steps in which parts come and go.
const float kObjectFadeColors[8][4] = {
    {1.0f, 1.0f, 1.0f, 0.2f}, {1.0f, 1.0f, 1.0f, 0.3f}, {1.0f, 1.0f, 1.0f, 0.4f}, {1.0f, 1.0f, 1.0f, 0.5f},
    {1.0f, 1.0f, 1.0f, 0.6f}, {1.0f, 1.0f, 1.0f, 0.7f}, {1.0f, 1.0f, 1.0f, 0.8f}, {1.0f, 1.0f, 1.0f, 0.9f},
};
const float kSkeletonFadeColors[8][4] = {
    {1.0f, 1.0f, 1.0f, 0.2f}, {1.0f, 1.0f, 1.0f, 0.3f}, {1.0f, 1.0f, 1.0f, 0.4f}, {1.0f, 1.0f, 1.0f, 0.5f},
    {1.0f, 1.0f, 1.0f, 0.6f}, {1.0f, 1.0f, 1.0f, 0.7f}, {1.0f, 1.0f, 1.0f, 0.8f}, {1.0f, 1.0f, 1.0f, 0.9f},
};

// Draws the shown model for one pass, or in eight steps for the parts that fade.
void MapObject::DrawPass(Eva::EmDrawContext* context, int flags, const MapDrawColor* color, void* instances) {
    if (m_flags & 0x20000000) return;
    if (!HasShownModel()) return;
    if ((flags & 0x100) && !(m_flags & 0x40000000)) return;
    if (flags & 4) return;
    MapObjectModel* model = GetModel(m_shown_model);
    if (m_unknown218 && !m_unknown218->Invoke(model, context, flags, color)) return;
    switch (model->GetNodeKind()) {
    case 0: {
        MapObjectModel* shown = GetModel(m_shown_model);
        if (!shown->m_eva_objects[0]) return;
        if (shown->m_mirror_flags & 1) {
            m_shown_model = shown->m_object->m_shown_model;
            if (!HasShownModel()) return;
            shown = GetModel(m_shown_model);
            if (!shown->m_eva_objects[0]) return;
        }
        if ((flags & 0x900) == 0x800) {
            for (unsigned int i = 0; i < 8; ++i) {
                shown->SelectParts(this, flags, i);
                shown->DrawParts(context, flags, const_cast<float*>(kObjectFadeColors[i]),
                                 const_cast<MapDrawColor*>(color), 0, nullptr);
            }
        } else {
            shown->SelectParts(this, flags, 0);
            shown->DrawParts(context, flags, nullptr, nullptr, 0, nullptr);
        }
        break;
    }
    case 1: {
        MapObjectModel* shown = GetModel(m_shown_model);
        if (!shown->m_skeletons[0]) return;
        if (shown->m_mirror_flags & 1) {
            m_shown_model = shown->m_object->m_shown_model;
            if (!HasShownModel()) return;
            shown = GetModel(m_shown_model);
            if (!shown->m_skeletons[0]) return;
        }
        if ((flags & 0x8900) == 0x800) {
            for (unsigned int i = 0; i < 8; ++i) {
                shown->SelectParts(this, flags, i);
                shown->DrawParts(context, flags, const_cast<float*>(kSkeletonFadeColors[i]),
                                 const_cast<MapDrawColor*>(color), 0, nullptr);
            }
        } else {
            shown->SelectParts(this, flags, 0);
            shown->DrawParts(context, flags, nullptr, const_cast<MapDrawColor*>(color), 0, instances);
        }
        break;
    }
    }
}

int MapObject::GetIndex() const { return sub_140346050(m_world, this); }

// Takes the object out of the simulation.
void MapObject::sub_140337650(int woken, int slept, int deferred) {
    if (!m_physics || !m_unknown020) return;
    for (int i = 0; i < m_model_num; ++i) GetModel(i)->StopPhysics(deferred);
    if (m_parts) {
        if (m_flags & 0x40) {
            if (m_body.IsValid()) {
                if (deferred) {
                    sub_1403086f0(m_physics, m_body, 1);
                } else {
                    sub_140c815a0(m_physics, &m_body, 1, 0);
                }
            }
        } else {
            for (int i = 0; i < m_part_num; ++i) GetPart(i)->Sleep(woken, slept, deferred);
        }
    }
    if (m_unknown228 && slept) sub_140326590(m_world, m_unknown228, 8, this, nullptr, nullptr, -1);
    m_unknown020 = 0;
    m_world->m_flags |= 0xc0000000;
}

// Sets the animation of one channel, or of both with a channel below 0.
void MapObject::sub_140337fd0(int channel, int clip, float frame, float rate, int next_clip, float arg6) {
    if (channel < 0) {
        for (int i = 0; i < m_model_num; ++i) {
            for (int j = 0; j < 2; ++j) {
                GetModel(i)->SetClip(j, clip);
                if (frame >= 0.0f) GetModel(i)->SetFrame(j, frame);
                GetModel(i)->SetUnknown0c(j, arg6);
                GetModel(i)->SetRate(j, rate);
                GetModel(i)->SetNextClip(j, next_clip);
            }
        }
    } else {
        for (int i = 0; i < m_model_num; ++i) {
            GetModel(i)->SetClip(channel, clip);
            if (frame >= 0.0f) GetModel(i)->SetFrame(channel, frame);
            GetModel(i)->SetUnknown0c(channel, arg6);
            GetModel(i)->SetRate(channel, rate);
            GetModel(i)->SetNextClip(channel, next_clip);
        }
    }
}

// Meant to move the object there without turning it, but the game does so
// only if the object is already at that place.
void MapObject::SetPosition(const Eva::EmVector& position, int deferred) {
    const Eva::EmVector from = m_matrix.Row(3);
    const Eva::EmVector to = position;
    if (from.x == to.x && from.y == to.y && from.z == to.z) {
        Eva::EmMatrix matrix = m_matrix;
        matrix.Row(3) = position;
        matrix.m[3][3] = 1.0f;
        SetMatrix(matrix, deferred);
    }
}

// Finds out whether the object is drawn into the shadow map.
void MapObject::TestShadow(MapModelTest* test, float rate, int arg3, int arg4, int arg5) {
    if (!test) return;
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c <= 0) return;
    MapObjectModel* model = FindModel(m_shown_model);
    if (!model) return;
    if (!(m_flags & 2)) return;
    if (m_flags & 0x40) {
        CollectShadowInstances(m_draws3a0, m_unknown180, test);
        m_flags |= 0x40000000;
    } else if (test->vf06()) {
        m_flags &= ~0x40000000;
        if (!(m_flags & 2)) return;
        if (!HasShownModel()) return;
        if (model->TestShadow(test)) m_flags |= 0x40000000;
    } else {
        model->TestShadow(test);
    }
}

void MapObject::UpdateStep(float dt, unsigned int timer_flags, int moved, int arg4) {
    if (static_cast<const MapEventData*>(m_unknown228)->m_flags & ((timer_flags & 0xff7f) << 12)) {
        sub_140326590(m_world, m_unknown228, timer_flags, this, nullptr, nullptr, -1);
    }
    if (m_unknown020) {
        if (m_parts) {
            MapUpdateResult result;
            result.value = 0xffffff;
            m_parts->Update(dt, timer_flags, result, arg4);
        }
        if (m_models && m_models->m_physics) {
            Game::Common::CharaAttachPhysics* physics = m_models->m_physics;
            physics->UpdateNodes(1);
            if (dt > 0.0f) {
                physics->Update(1.0f / dt, arg4);
            } else {
                physics->Carry(arg4);
            }
        }
    } else if ((m_unknown250 & timer_flags) && m_parts) {
        m_parts->SendEventAll(timer_flags, nullptr);
    }
    MapObjectModel* model = FindModel(m_shown_model);
    if (model) model->Update(this);
    if (moved) UpdateModelMatrix();
}

__forceinline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix t = a;
    for (int i = 0; i < 4; ++i) {
        __m128 x = _mm_set1_ps(t.m[i][0]);
        __m128 y = _mm_set1_ps(t.m[i][1]);
        __m128 z = _mm_set1_ps(t.m[i][2]);
        __m128 w = _mm_set1_ps(t.m[i][3]);
        t.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(y, b.r[1]), _mm_mul_ps(x, b.r[0])),
                            _mm_add_ps(_mm_mul_ps(w, b.r[3]), _mm_mul_ps(z, b.r[2])));
    }
    return t;
}

// The mirror image at a plane.
inline void GetMirror(Eva::EmMatrix* out, const Eva::EmVector& plane) {
    const float x = plane.x, y = plane.y, z = plane.z;
    out->m[0][0] = 1.0f - 2.0f * x * x;
    out->m[0][1] = -2.0f * y * x;
    out->m[0][2] = -2.0f * z * x;
    out->m[0][3] = 0.0f;
    out->m[1][0] = -2.0f * x * y;
    out->m[1][1] = 1.0f - 2.0f * y * y;
    out->m[1][2] = -2.0f * z * y;
    out->m[1][3] = 0.0f;
    out->m[2][0] = -2.0f * x * z;
    out->m[2][1] = -2.0f * y * z;
    out->m[2][2] = 1.0f - 2.0f * z * z;
    out->m[2][3] = 0.0f;
    out->m[3][0] = -2.0f * x * plane.w;
    out->m[3][1] = -2.0f * y * plane.w;
    out->m[3][2] = -2.0f * z * plane.w;
    out->m[3][3] = 1.0f;
}

// Gives the shown model the place of the object, or its mirror image.
void MapObject::UpdateModelMatrix() {
    if (m_flags & 0x100000) {
        MapObjectModel* models = m_models;
        if (models) {
            for (int i = 0; i < m_model_num; ++i) models[i].m_unknown1b8 |= 0x1000;
        }
        m_flags &= ~0x100000;
    }
    MapObjectModel* model = FindModel(m_shown_model);
    if (!model) return;
    Eva::EmMatrix matrix = m_matrix;
    if (model->m_mirror_flags & 1) {
        Eva::EmMatrix mirror;
        GetMirror(&mirror, model->m_mirror_plane);
        matrix = Multiply(m_matrix, mirror);
    }
    model->SetMatrix(matrix);
    sub_14031efd0(model);
}

inline void SetRotationXYZ(Eva::EmMatrix* m, float x, float y, float z) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->r[0] = identity.r[0];
    m->r[1] = identity.r[1];
    m->r[2] = identity.r[2];
    m->r[3] = identity.r[3];
    const float sx = sinf(x);
    const float cx = cosf(x);
    const float sy = sinf(y);
    const float cy = cosf(y);
    const float sz = sinf(z);
    const float cz = cosf(z);
    m->m[0][0] = cz * cy;
    m->m[0][1] = sz * cy;
    m->m[0][2] = -sy;
    m->m[1][0] = sy * sx * cz - sz * cx;
    m->m[1][1] = cz * cx + sy * sx * sz;
    m->m[1][2] = cy * sx;
    m->m[2][0] = sy * cx * cz + sz * sx;
    m->m[2][1] = sz * sy * cx - cz * sx;
    m->m[2][2] = cy * cx;
}
inline Eva::EmMatrix MultiplyBy(Eva::EmMatrix a, const Eva::EmMatrix& b) {
    return *Game::Battle::PostMultiplyMatrix(&a, &b);
}
// The transform for a body, as in XG/MapNode.
union MapTransform {
    MapVector4 v[4];
    float m[4][4];
};
inline void SetTransform(MapTransform* out, const Eva::EmMatrix& matrix) {
    out->v[0].v = g_1414c6b90[0].v;
    out->v[1].v = g_1414c6b90[1].v;
    out->v[2].v = g_1414c6b90[2].v;
    out->m[0][0] = matrix.m[0][0];
    out->m[0][1] = matrix.m[0][1];
    out->m[0][2] = matrix.m[0][2];
    out->m[1][0] = matrix.m[1][0];
    out->m[1][1] = matrix.m[1][1];
    out->m[1][2] = matrix.m[1][2];
    out->m[2][0] = matrix.m[2][0];
    out->m[2][1] = matrix.m[2][1];
    out->m[2][2] = matrix.m[2][2];
    out->v[3].v = _mm_setr_ps(matrix.m[3][0], matrix.m[3][1], matrix.m[3][2], 0.0f);
}

// Moves the object with its parts, its instances and its body.
void MapObject::SetMatrix(const Eva::EmMatrix& matrix, int deferred) {
    if (sub_1403311b0(m_matrix, matrix)) return;
    m_matrix = matrix;
    if (m_parts) {
        for (int i = 0; i < m_part_num; ++i) GetPart(i)->Transform(&m_matrix, deferred);
    }
    if (!(m_flags & 0x40)) return;
    sub_140309230(&m_unknown0e0, &m_local);
    m_unknown0e0 = MultiplyBy(m_unknown0e0, m_matrix);
    const MapDataTree* tree = m_data->GetTree();
    const MapDataInstance* data = tree->GetInstances();
    for (ptrdiff_t i = 0, num = tree->m_num; i < num; ++i) {
        Eva::EmMatrix place;
        SetRotationXYZ(&place, data[i].m_angles[0], data[i].m_angles[1], data[i].m_angles[2]);
        place.r[3] = _mm_setr_ps(data[i].m_position[0], data[i].m_position[1], data[i].m_position[2], 1.0f);
        Eva::EmVector scale;
        scale.v = _mm_setr_ps(data[i].m_scale[0], data[i].m_scale[1], data[i].m_scale[2], 0.0f);
        Eva::EmMatrix& out = m_instances[i];
        out = MultiplyBy(place, m_unknown0e0);
        out.r[0] = _mm_mul_ps(_mm_set1_ps(scale.x), out.r[0]);
        out.r[1] = _mm_mul_ps(_mm_set1_ps(scale.y), out.r[1]);
        out.r[2] = _mm_mul_ps(_mm_set1_ps(scale.z), out.r[2]);
    }
    if (m_body.IsValid()) {
        MapTransform transform;
        SetTransform(&transform, m_matrix);
        if (deferred) {
            sub_140308c20(m_physics, m_body, transform.v);
        } else {
            sub_140c9c4f0(m_physics, m_body, transform.v, 0);
        }
    }
}

// Marks the instances that lie in the cells within the radius of the point. A cell has a bit
// for each axis that it does not divide, and a child for each side.
void MapObject::MarkInstances(const MapDataCell* cell, std::vector<unsigned int>& bits, const Eva::EmVector& point,
                              float radius) {
    if (!(cell->m_type & 1)) {
        Eva::EmVector middle;
        middle.v = _mm_setr_ps(cell->m_middle[0], cell->m_middle[1], cell->m_middle[2], 0.0f);
        switch (~cell->m_type & 7) {
        case 1:
            if (middle.x > point.x - radius) {
                const MapDataCell* child = cell->GetChild(0);
                if (child) MarkInstances(child, bits, point, radius);
            }
            if (middle.x < point.x + radius) {
                const MapDataCell* child = cell->GetChild(1);
                if (child) MarkInstances(child, bits, point, radius);
            }
            break;
        case 2:
            if (middle.y > point.y - radius) {
                const MapDataCell* child = cell->GetChild(0);
                if (child) MarkInstances(child, bits, point, radius);
            }
            if (middle.y < point.y + radius) {
                const MapDataCell* child = cell->GetChild(1);
                if (child) MarkInstances(child, bits, point, radius);
            }
            break;
        case 3: {
            unsigned int mask = 0xf;
            if (middle.x < point.x - radius) {
                mask = 0xa;
            } else if (middle.x > point.x + radius) {
                mask = 5;
            }
            if (middle.y < point.y - radius) mask &= ~3;
            for (int i = 0; mask; ++i, mask >>= 1) {
                if (mask & 1) {
                    const MapDataCell* child = cell->GetChild(i);
                    if (child) MarkInstances(child, bits, point, radius);
                }
            }
            break;
        }
        case 4:
            if (middle.z > point.z - radius) {
                const MapDataCell* child = cell->GetChild(0);
                if (child) MarkInstances(child, bits, point, radius);
            }
            if (middle.z < point.z + radius) {
                const MapDataCell* child = cell->GetChild(1);
                if (child) MarkInstances(child, bits, point, radius);
            }
            break;
        case 5: {
            unsigned int mask = 0xf;
            if (middle.x < point.x - radius) {
                mask = 0xa;
            } else if (middle.x > point.x + radius) {
                mask = 5;
            }
            if (middle.z < point.z - radius) mask &= ~3;
            for (int i = 0; mask; ++i, mask >>= 1) {
                if (mask & 1) {
                    const MapDataCell* child = cell->GetChild(i);
                    if (child) MarkInstances(child, bits, point, radius);
                }
            }
            break;
        }
        case 6: {
            unsigned int mask = 0xf;
            if (middle.y < point.y - radius) {
                mask = 0xa;
            } else if (middle.y > point.y + radius) {
                mask = 5;
            }
            if (middle.z < point.z - radius) mask &= ~3;
            for (int i = 0; mask; ++i, mask >>= 1) {
                if (mask & 1) {
                    const MapDataCell* child = cell->GetChild(i);
                    if (child) MarkInstances(child, bits, point, radius);
                }
            }
            break;
        }
        case 7: {
            unsigned int mask = 0xff;
            if (middle.x < point.x - radius) {
                mask = 0xaa;
            } else if (middle.x > point.x + radius) {
                mask = 0x55;
            }
            if (middle.y < point.y - radius) {
                mask &= ~0xf;
            } else if (middle.y > point.y + radius) {
                mask &= ~0xf0;
            }
            if (middle.z < point.z - radius) {
                mask &= ~0x33;
            } else if (middle.z > point.z + radius) {
                mask &= ~0xcc;
            }
            for (int i = 0; mask; ++i, mask >>= 1) {
                if (mask & 1) {
                    const MapDataCell* child = cell->GetChild(i);
                    if (child) MarkInstances(child, bits, point, radius);
                }
            }
            break;
        }
        }
    } else {
        const unsigned short* indices = cell->m_indices;
        for (unsigned short i = 0, num = cell->m_num; i < num; ++i) {
            const size_t index = indices[i];
            const unsigned int bit = 1 << (index & 31);
            bits[index >> 5] |= bit;
        }
    }
}

inline Eva::EmVector TransformPoint(Eva::EmVector v, const Eva::EmMatrix& m) {
    return Eva::EmVector(v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + v.w * m.m[3][0],
                         v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + v.w * m.m[3][1],
                         v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + v.w * m.m[3][2],
                         v.x * m.m[0][3] + v.y * m.m[1][3] + v.z * m.m[2][3] + v.w * m.m[3][3]);
}
inline void MovePoint(Eva::EmVector* out, const Eva::EmVector& v, const Eva::EmMatrix& m) {
    __m128 r = _mm_mul_ps(_mm_set1_ps(v.x), m.r[0]);
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(v.y), m.r[1]));
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    out->v = _mm_add_ps(r, m.r[3]);
}

// One bit for each instance that may lie within the radius of the point.
void MapObject::FindInstances(std::vector<unsigned int>& bits, const Eva::EmVector& point, float radius) {
    bits.clear();
    if (m_instances.size() == 0) return;
    Eva::EmMatrix inverse;
    sub_140309230(&inverse, &m_unknown0e0);
    const Eva::EmVector local = TransformPoint(point, inverse);
    const MapDataTree* tree = m_data->GetTree();
    const MapDataCell* cells = tree->GetRoot();
    bits.resize((tree->m_bound_num + 31) >> 5, 0);
    MarkInstances(cells, bits, local, radius);
}

// Lists the instances that are drawn into the shadow map.
void MapObject::CollectShadowInstances(std::vector<std::vector<void*>>& draws, std::vector<unsigned int>& bits,
                                       MapModelTest* test) {
    draws.resize(1);
    draws[0].clear();
    Eva::EmVector center = test->GetCenter();
    const float radius = test->GetRadius();
    Eva::EmMatrix view = test->GetViewMatrix();
    Eva::EmMatrix inverse;
    sub_140309230(&inverse, &view);
    MovePoint(&center, center, inverse);
    FindInstances(bits, center, radius);
    const MapDataTree* tree = m_data->GetTree();
    const MapDataBound* bounds = tree->GetBounds();
    int index = 0;
    if (sub_1403311b0(m_unknown0e0, Eva::EmMathConst::mIdentity)) {
        for (unsigned int word : bits) {
            if (!word) {
                index += 32;
                continue;
            }
            for (; word; word >>= 1, ++index) {
                if (word & 1) {
                    void* item = const_cast<MapDataBound*>(&bounds[index]);
                    const MapDataBound* bound = static_cast<const MapDataBound*>(item);
                    center.v = _mm_setr_ps(bound->m_x, bound->m_y, bound->m_z, 0.0f);
                    if (!test->IsVisible(center, bound->m_radius)) {
                        draws[0].push_back(item);
                    }
                }
            }
            index = (index + 31) & ~31;
        }
    } else {
        for (unsigned int word : bits) {
            if (!word) {
                index += 32;
                continue;
            }
            for (; word; word >>= 1, ++index) {
                if (word & 1) {
                    void* item = const_cast<MapDataBound*>(&bounds[index]);
                    const MapDataBound* bound = static_cast<const MapDataBound*>(item);
                    center.v = _mm_setr_ps(bound->m_x, bound->m_y, bound->m_z, 0.0f);
                    MovePoint(&center, center, m_unknown0e0);
                    if (!test->IsVisible(center, bound->m_radius)) {
                        draws[0].push_back(item);
                    }
                }
            }
            index = (index + 31) & ~31;
        }
    }
}

// Lists the instances in view, each in the list of its level of detail, or all in that of `lod`.
void MapObject::CollectInstances(std::vector<std::vector<void*>>& draws, std::vector<unsigned int>& bits,
                                 Eva::EmCamera* camera, int lod, float rate) {
    const Eva::EmFrustum& frustum = camera->GetFrustum();
    float far_z = frustum.far_clip;
    const MapObjectModel* model = FindModel(m_shown_model);
    const std::vector<float>* distances = nullptr;
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    int num;
    if (model) {
        distances = &model->m_lod_distances;
        num = static_cast<int>(distances->size());
        far_z = desc.GetMapLODMul() * distances->at(num - 1);
        draws.resize(num);
        lod = lod < num - 1 ? lod : num - 1;
        for (int i = 0; i < num; ++i) draws[i].clear();
    } else {
        lod = 0;
        num = 1;
        draws.resize(num);
        draws[0].clear();
    }

    // The sphere around the frustum.
    Eva::EmVector center;
    float squared;
    if (frustum.fov_y < 0.0f) {
        const float depth = frustum.far_clip - frustum.near_clip;
        center.v = _mm_setr_ps(0.0f, 0.0f, depth * 0.5f + frustum.near_clip, 0.0f);
        squared = (frustum.width * frustum.width + frustum.height * frustum.height) * 0.25f + depth * depth * 0.0625f;
    } else {
        const float near_z = frustum.near_clip;
        const float top = tanf(frustum.fov_y * 0.5f) * near_z;
        const float corner = (frustum.aspect * frustum.aspect + 1.0f) * top * top;
        center.v = _mm_setr_ps(0.0f, 0.0f, (corner / near_z + 1.0f) * (near_z + far_z) * 0.5f, 0.0f);
        squared = (center.z - near_z) * (center.z - near_z) + corner;
    }
    Eva::EmMatrix view = camera->GetViewMatrix();
    Eva::EmMatrix inverse;
    sub_140309230(&inverse, &view);
    MovePoint(&center, center, inverse);
    FindInstances(bits, center, sqrtf(squared));

    const MapDataBound* bounds = m_data->GetTree()->GetBounds();
    int index = 0;
    const Eva::EmMatrix to_view = Multiply(m_unknown0e0, view);
    int kind = 0;  // how the corners are moved
    if (!sub_1403311b0(m_unknown0e0, Eva::EmMathConst::mIdentity)) {
        kind = 2;
    } else {
        const Eva::EmVector position = m_unknown0e0.Row(3);
        const Eva::EmVector none = Eva::EmMathConst::vW;
        if (position.x != none.x || position.y != none.y || position.z != none.z) kind = 1;
    }
    for (unsigned int word : bits) {
        if (!word) {
            index += 32;
            continue;
        }
        for (; word; word >>= 1, ++index) {
            if (word & 1) {
                void* item = const_cast<MapDataBound*>(&bounds[index]);
                const MapDataBound* bound = static_cast<const MapDataBound*>(item);
                Eva::EmVector middle, moved;
                middle.v = _mm_setr_ps(bound->m_x, bound->m_y, bound->m_z, 0.0f);
                MovePoint(&moved, middle, m_unknown0e0);
                const float* low = bound->m_min;
                const float* high = bound->m_max;
                Eva::EmVector corners[8];
                corners[0].v = _mm_setr_ps(low[0], low[1], low[2], 0.0f);
                corners[7].v = _mm_setr_ps(high[0], high[1], high[2], 0.0f);
                corners[1].v = _mm_setr_ps(low[0], low[1], high[2], 0.0f);
                corners[2].v = _mm_setr_ps(low[0], high[1], low[2], 0.0f);
                corners[3].v = _mm_setr_ps(low[0], high[1], high[2], 0.0f);
                corners[4].v = _mm_setr_ps(high[0], low[1], low[2], 0.0f);
                corners[5].v = _mm_setr_ps(high[0], low[1], high[2], 0.0f);
                corners[6].v = _mm_setr_ps(high[0], high[1], low[2], 0.0f);
                switch (kind) {
                case 1:
                    for (int i = 0; i < 8; ++i) corners[i].v = _mm_add_ps(corners[i].v, m_unknown0e0.r[3]);
                    break;
                case 2:
                    for (int i = 0; i < 8; ++i) MovePoint(&corners[i], corners[i], m_unknown0e0);
                    break;
                }
                if (!sub_14033b3b0(corners, 8, moved, bound->m_radius, far_z)) {
                    MovePoint(&moved, middle, to_view);
                    if (lod == -1) {
                        const float distance = (moved.z - bound->m_radius) * rate;
                        for (int i = 0; i < num; ++i) {
                            if (distance < distances->at(i) * desc.GetMapLODMul()) {
                                draws[i].push_back(item);
                                break;
                            }
                        }
                    } else {
                        draws[lod].push_back(item);
                    }
                }
            }
        }
        index = (index + 31) & ~31;
    }
}

// Finds out what is drawn from the camera, and in which level of detail; all of it without a camera.
void MapObject::UpdateView(Eva::EmCamera* camera, float rate, int lod, int only_test, int clear) {
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    if ((m_flags & 0x1000) && !desc.grass_action) return;
    only_test = !(m_flags & 0x2000) ? only_test : 0;
    clear = !(m_flags & 0x2000) ? clear : 0;
    MapObjectModel* model = FindModel(m_shown_model);
    if (!model) return;
    model->Update(this);
    sub_14031efd0(model);
    if (!(m_flags & 0x40)) {
        model->UpdateLod(camera, rate, lod);
        if (model->IsUnknownB9a0()) return;
        if (only_test) {
            model->TestView();
        } else {
            model->ClearPass(clear);
        }
    } else if (!camera) {
        const int num = static_cast<int>(model->m_lod_distances.size());
        if (lod < 0) {
            lod = 0;
        } else if (lod >= num) {
            lod = num - 1;
        }
        m_draws390.clear();
        m_draws390.resize(num);
        const MapDataTree* tree = m_data->GetTree();
        const MapDataBound* bounds = tree->GetBounds();
        std::vector<void*>& draws = m_draws390[lod];
        const int bound_num = tree->m_bound_num;
        draws.resize(bound_num, nullptr);
        for (ptrdiff_t i = 0; i < bound_num; ++bounds, ++i) draws[i] = const_cast<MapDataBound*>(bounds);
    } else {
        CollectInstances(m_draws390, m_unknown168, camera, lod, rate);
    }
}

inline void SetElements(Eva::EmMatrix* m, float m00, float m01, float m02, float m03, float m10, float m11, float m12,
                        float m13, float m20, float m21, float m22, float m23, float m30, float m31, float m32,
                        float m33) {
    m->m[0][0] = m00;
    m->m[0][1] = m01;
    m->m[0][2] = m02;
    m->m[0][3] = m03;
    m->m[1][0] = m10;
    m->m[1][1] = m11;
    m->m[1][2] = m12;
    m->m[1][3] = m13;
    m->m[2][0] = m20;
    m->m[2][1] = m21;
    m->m[2][2] = m22;
    m->m[2][3] = m23;
    m->m[3][0] = m30;
    m->m[3][1] = m31;
    m->m[3][2] = m32;
    m->m[3][3] = m33;
}

// A copy of the object with a name of its own. Objects with instances are not copied.
MapObject* MapObject::Clone(const char* name, int arg) {
    if (m_flags & 0x40) return nullptr;
    const MapDataObject* data = m_data;
    MapObject* object = new (nullptr, -1, nullptr) MapObject();
    object->m_name = name;
    object->m_data = data;
    object->m_world = m_world;
    object->m_unknown020 = 0;
    object->m_unknown048 = data->m_draw_kind;
    object->m_shown_model = object->m_unknown04a = data->m_shown_model;
    object->m_flags = data->m_flags & 0x7f;
    const float(*rows)[3] = data->m_matrix;
    SetElements(&object->m_local, rows[0][0], rows[0][1], rows[0][2], 0.0f, rows[1][0], rows[1][1], rows[1][2], 0.0f,
                rows[2][0], rows[2][1], rows[2][2], 0.0f, rows[3][0], rows[3][1], rows[3][2], 1.0f);
    object->m_matrix = object->m_local;
    object->m_has_unknown228 = m_has_unknown228;
    if (m_has_unknown228) {
        object->m_unknown228 = sub_14033d830(m_unknown228);
    } else {
        object->m_unknown228 = const_cast<void*>(data->GetProperties());
    }
    const MapCollisionFile* file = static_cast<const MapCollisionFile*>(m_world->GetNode258(data->m_shape_group));
    object->m_source = reinterpret_cast<const MapObjectSource*>(file);
    if (file) {
        const ptrdiff_t num = file->m_node_num;
        object->m_part_num = static_cast<int>(num);
        MapNode* parts = new (nullptr, -1, nullptr) MapNode[num];
        object->m_parts = parts;
        object->m_unknown250 = 0;
        const MapNodeData* nodes = nullptr;
        if (data->m_bodies) {
            nodes = reinterpret_cast<const MapNodeData*>(reinterpret_cast<const char*>(data) + data->m_bodies);
        }
        for (int i = 0; i < static_cast<int>(num); ++i, ++nodes, ++parts) {
            parts->Initialize(reinterpret_cast<const MapNodeResource*>(file->GetNode(i)), nodes, object);
            if (parts->m_event) object->m_unknown250 |= parts->m_event->m_flags & 0xff7f000;
            if (parts->m_flags & 0x100000) object->m_flags |= 0x40000;
        }
        object->m_unknown250 = (static_cast<unsigned int>(object->m_unknown250) >> 12) & 0xff7f;
    }
    const int model_num = data->m_part_num;
    object->m_model_num = model_num;
    const MapDataPart* models = data->GetParts();
    if (models) {
        object->m_models = new (nullptr, -1, nullptr) MapObjectModel[model_num];
        for (int i = 0; i < model_num; ++i, ++models) {
            MapObjectModel* model = &object->m_models[i];
            model->Setup(m_world, models->GetModel());
            model->BindNodes(object, models->m_node_num);
            model->Update(object);
            model->m_unknown1b8 |= 0x1000;
            sub_14031efd0(model);
        }
        m_world->AddFlags(0x80000000);
    }
    object->m_in_draw_list390 = 1;
    if (m_update) {
        IMapUpdateCallbackFunctor* update = m_update->Clone();
        if (object->m_update != update) {
            if (object->m_update) {
                delete object->m_update;
                object->m_update = nullptr;
            }
            if (update) object->m_update = update;
        }
    }
    if (m_unknown218) {
        IMapDrawCallbackFunctor* draw = m_unknown218->Clone();
        if (object->m_unknown218 != draw) {
            if (object->m_unknown218) {
                delete object->m_unknown218;
                object->m_unknown218 = nullptr;
            }
            if (draw) object->m_unknown218 = draw;
        }
    }
    if (m_phantom_enter) object->SetPhantomEnterFunctor(m_phantom_enter->Clone());
    if (m_phantom_leave) object->SetPhantomLeaveFunctor(m_phantom_leave->Clone());
    object->m_unknown0e0 = m_unknown0e0;
    object->m_instances = m_instances;
    m_world->AddFlags(0x40000000);
    if (m_physics) sub_1403334b0(object, m_physics, arg);
    return object;
}

// The parts of names that set a flag. These two are only called from Create.
int SetShadowNoCulling(MapObject* object) {
    if (!object) return 0;
    std::string names[] = {"_ShadowNoCulling"};
    std::string name(object->m_name.c_str());
    object->m_flags &= ~0x8000;
    for (unsigned int i = 0; i < 1; ++i) {
        if (name.find(names[i]) != std::string::npos) {
            object->m_flags |= 0x8000;
            return 1;
        }
    }
    return 0;
}
int SetFlag4000ByName(MapObject* object) {
    if (!object) return 0;
    std::string names[] = {"H14_gokuPod", "NLBYpointSY", "NLBYpointShare_SY",
                           "NLBYpointMA", "NLBYpointShare_MA", "LCT00_obj_BFten02"};
    std::string name(object->m_name.c_str());
    object->m_flags &= ~0x4000;
    for (unsigned int i = 0; i < 6; ++i) {
        if (name.find(names[i]) != std::string::npos) {
            object->m_flags |= 0x4000;
            return 1;
        }
    }
    return 0;
}

const char kMapLetters[] = {'H', 'h', 'A', 'a', 'B', 'b'};

// Objects without flag 4, and those with a name that starts with one of the letters and an N.
inline int IsPlain(const MapObject* object) {
    if (!(object->m_flags & 4)) return 1;
    const char* name = object->m_name.c_str();
    const char second = name[1];
    if (second == 'N' || second == 'n') {
        for (unsigned int i = 0; i < 6; ++i) {
            if (name[0] == kMapLetters[i]) return 1;
        }
    }
    return 0;
}

// Makes the object `index` of a map from its record.
MapObject* MapObject::Create(MapWorld* world, const MapData* map, int index) {
    const MapDataObject* data = map->GetObjectAt(index);
    MapObject* object = new (nullptr, -1, nullptr) MapObject();
    if (data->m_name) object->m_name = reinterpret_cast<const char*>(data) + data->m_name;
    object->m_data = data;
    object->m_world = world;
    object->m_unknown048 = data->m_draw_kind;
    object->m_shown_model = object->m_unknown04a = data->m_shown_model;
    object->m_flags = data->m_flags & 0x7f;
    const float(*rows)[3] = data->m_matrix;
    SetElements(&object->m_local, rows[0][0], rows[0][1], rows[0][2], 0.0f, rows[1][0], rows[1][1], rows[1][2], 0.0f,
                rows[2][0], rows[2][1], rows[2][2], 0.0f, rows[3][0], rows[3][1], rows[3][2], 1.0f);
    object->m_matrix = object->m_local;
    object->m_unknown054 = static_cast<short>(index);
    object->m_has_unknown228 = 0;
    object->m_unknown228 = nullptr;
    const void* event = data->GetProperties();
    if (event) {
        object->m_has_unknown228 = 1;
        object->m_unknown228 = sub_14033d830(event);
        if (!object->m_unknown228) {
            object->m_has_unknown228 = 0;
            object->m_unknown228 = const_cast<void*>(event);
        }
    }
    const MapCollisionFile* file = static_cast<const MapCollisionFile*>(world->GetNode258(data->m_shape_group));
    object->m_source = reinterpret_cast<const MapObjectSource*>(file);
    if (file) {
        const ptrdiff_t num = file->m_node_num;
        object->m_part_num = static_cast<int>(num);
        MapNode* parts = new (nullptr, -1, nullptr) MapNode[num];
        object->m_parts = parts;
        object->m_unknown250 = 0;
        const MapNodeData* nodes = nullptr;
        if (data->m_bodies) {
            nodes = reinterpret_cast<const MapNodeData*>(reinterpret_cast<const char*>(data) + data->m_bodies);
        }
        for (int i = 0; i < static_cast<int>(num); ++i, ++nodes, ++parts) {
            parts->Initialize(reinterpret_cast<const MapNodeResource*>(file->GetNode(i)), nodes, object);
            if (parts->m_event) object->m_unknown250 |= parts->m_event->m_flags & 0xff7f000;
            if (parts->m_flags & 0x100000) object->m_flags |= 0x40000;
        }
        object->m_unknown250 = (static_cast<unsigned int>(object->m_unknown250) >> 12) & 0xff7f;
    }
    const int model_num = data->m_part_num;
    object->m_model_num = model_num;
    const MapDataPart* models = data->GetParts();
    if (models) {
        object->m_models = new (nullptr, -1, nullptr) MapObjectModel[model_num];
        for (int i = 0; i < model_num; ++i, ++models) {
            MapObjectModel* model = &object->m_models[i];
            model->Setup(world, models->GetModel());
            model->BindNodes(object, models->m_node_num);
            model->Update(object);
            model->m_unknown1b8 |= 0x1000;
            sub_14031efd0(model);
        }
    }
    if (IsPlain(object)) object->m_flags |= 0x80000;

    const MapDataTree* tree = data->GetTree();
    if (tree) {
        object->m_flags |= 0x40;
        const ptrdiff_t num = tree->m_num;
        object->m_instances.resize(num);
        const MapDataInstance* instances = tree->GetInstances();
        for (ptrdiff_t i = 0; i < num; ++i) {
            Eva::EmMatrix place;
            SetRotationXYZ(&place, instances[i].m_angles[0], instances[i].m_angles[1], instances[i].m_angles[2]);
            place.r[3] = _mm_setr_ps(instances[i].m_position[0], instances[i].m_position[1], instances[i].m_position[2], 1.0f);
            Eva::EmVector scale;
            scale.v = _mm_setr_ps(instances[i].m_scale[0], instances[i].m_scale[1], instances[i].m_scale[2], 0.0f);
            Eva::EmMatrix& out = object->m_instances[i];
            out = place;
            out.r[0] = _mm_mul_ps(_mm_set1_ps(scale.x), out.r[0]);
            out.r[1] = _mm_mul_ps(_mm_set1_ps(scale.y), out.r[1]);
            out.r[2] = _mm_mul_ps(_mm_set1_ps(scale.z), out.r[2]);
        }
    }
    {
        std::string name(object->m_name.c_str());
        object->m_flags &= ~0x2000;
        int found = 0;
        std::string names[] = {"palm", "FLBY01green"};
        for (unsigned int i = 0; i < 2; ++i) {
            if (name.find(names[i]) != std::string::npos) {
                found = 1;
                break;
            }
        }
        std::string last("bnNLBY02d");
        const size_t at = name.find(last);
        if (found || at != std::string::npos) object->m_flags |= 0x2000;
    }
    MapObjectModel* model = object->FindModel(object->m_shown_model);
    if (model) {
        Eva::EmMaterialContainer* materials = model->GetMaterials(0);
        if (materials) {
            std::string grass("GrassSimulation");
            const int num = materials->GetSize();
            object->m_flags |= 0x1000;
            for (int i = 0; i < num; ++i) {
                std::string technique(materials->GetMaterial(i)->GetTechName());
                if (technique.find(grass) == std::string::npos) {
                    object->m_flags &= ~0x1000;
                    break;
                }
            }
        }
    }
    SetShadowNoCulling(object);
    SetFlag4000ByName(object);
    return object;
}

// UpdateStep for each object of the chain.
void MapObject::OnStepJob(Job::HandlePrefix* job) {
    MapObject* object = this;
    float dt = m_world->m_dt;
    int moved = m_world->m_unknown07c;
    do {
        unsigned int timer_flags = m_world->m_timer_flags;
        if (static_cast<const MapEventData*>(object->m_unknown228)->m_flags & ((timer_flags & 0xff7f) << 12)) {
            sub_140326590(object->m_world, object->m_unknown228, timer_flags, object, nullptr, nullptr, -1);
        }
        if (object->m_unknown020) {
            if (object->m_parts) {
                MapUpdateResult result;
                result.value = 0xffffff;
                object->m_parts->Update(dt, timer_flags, result, 1);
            }
            if (object->m_models && object->m_models->m_physics) {
                Game::Common::CharaAttachPhysics* physics = object->m_models->m_physics;
                physics->UpdateNodes(1);
                if (dt > 0.0f) {
                    physics->Update(1.0f / dt, 1);
                } else {
                    physics->Carry(1);
                }
            }
        } else if ((object->m_unknown250 & timer_flags) && object->m_parts) {
            object->m_parts->SendEventAll(timer_flags, nullptr);
        }
        MapObjectModel* model = object->FindModel(object->m_shown_model);
        if (model) model->Update(object);
        if (moved) object->UpdateModelMatrix();
        object = object->m_next_update;
    } while (object);
    job->Detach();
}
void MapObject::UpdateSteps() {
    MapObject* object = this;
    float dt = m_world->m_dt;
    int moved = m_world->m_unknown07c;
    do {
        unsigned int timer_flags = m_world->m_timer_flags;
        if (static_cast<const MapEventData*>(object->m_unknown228)->m_flags & ((timer_flags & 0xff7f) << 12)) {
            sub_140326590(object->m_world, object->m_unknown228, timer_flags, object, nullptr, nullptr, -1);
        }
        if (object->m_unknown020) {
            if (object->m_parts) {
                MapUpdateResult result;
                result.value = 0xffffff;
                object->m_parts->Update(dt, timer_flags, result, 1);
            }
            if (object->m_models && object->m_models->m_physics) {
                Game::Common::CharaAttachPhysics* physics = object->m_models->m_physics;
                physics->UpdateNodes(1);
                if (dt > 0.0f) {
                    physics->Update(1.0f / dt, 1);
                } else {
                    physics->Carry(1);
                }
            }
        } else if ((object->m_unknown250 & timer_flags) && object->m_parts) {
            object->m_parts->SendEventAll(timer_flags, nullptr);
        }
        MapObjectModel* model = object->FindModel(object->m_shown_model);
        if (model) model->Update(object);
        if (moved) object->UpdateModelMatrix();
        object = object->m_next_update;
    } while (object);
}

// The buffer of a level of detail for the instances that are drawn in color.
inline GE::VertexBuffer* MapObject::UpdateDrawBuffer(Eva::EmDrawContext* context, unsigned int count, const void* data,
                                                     int index) {
    GE::VertexBuffer** slot = &m_draw_buffers[index];
    unsigned int old_count = 0;
    if (*slot) old_count = (*slot)->GetCreationDesc().size / sizeof(Eva::EmMatrix);
    if (old_count != count) {
        if (*slot) {
            sub_140342be0(m_world, context, *slot);
            *slot = nullptr;
        }
        GE::VertexBufferCreationDesc desc;
        desc.size = count * sizeof(Eva::EmMatrix);
        desc.stride = sizeof(Eva::EmMatrix);
        desc.usage = 0x10000;
        desc.data = nullptr;
        GE::CreateVertexBuffer(desc, slot, "InstanceBuffer");
    }
    if (data) {
        void* target = nullptr;
        (*slot)->Map(&target, 0);
        memcpy(target, data, count * sizeof(Eva::EmMatrix));
        (*slot)->Unmap();
    }
    return *slot;
}

// Draws the objects with the same model node and animation as instances in one call; `lod` is
// the level of detail, or that of the model for -1. Without memory each is drawn by itself.
// The list of the map has the number of the node after each object with instances.
void MapObject::DrawList(Eva::EmDrawContext* context, int flags, const MapDrawColor* color, int lod) {
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    if ((m_flags & 0x1000) && !desc.grass_action) return;
    MapWorld* world = m_world;
    Eva::EmDraw::GetInstance();
    context->GetGeDeviceContext();
    if (!m_in_draw_list390) return;
    MapObjectModel* model = FindModel(m_shown_model);
    if (!model) return;
    const int shadow = flags & 0x100;
    MapModelNode* node;
    if (shadow) {
        node = model->m_node;
    } else {
        if (!(m_flags & 0x40) && lod < 0) lod = model->m_node_index;
        if (model->m_nodes.size() <= static_cast<unsigned int>(lod)) return;
        node = model->m_nodes[lod];
    }
    if (!node) return;

    std::vector<MapObject*> single;
    std::vector<MapObject*>* list;
    if (model->GetUnknown190(0) > 0.0f) {
        single.push_back(this);
        list = &single;
    } else {
        list = world->FindDrawList390(node, m_models ? m_models[m_shown_model].m_channels[0].clip : 0, GetFrame(0), 0);
        if (!list) return;
    }
    const unsigned int num = static_cast<unsigned int>(list->size());
    int total = 0;
    std::vector<MapObject*> items;
    items.reserve(num * 2);
    for (unsigned int i = 0; i < num; ++i) {
        MapObject* object = (*list)[i];
        if ((object->m_flags & 0x10000) || (shadow && !(object->m_flags & 0x40000000)) ||
            (!(flags & 0x200) && !object->m_unknown020) || !object->IsKindInPass(flags)) {
            if (object->m_flags & 0x40) ++i;
            continue;
        }
        if (object->m_flags & 0x40) {
            ++i;
            const int index = static_cast<int>(reinterpret_cast<ptrdiff_t>((*list)[i]));
            if (index >= 0 && index < static_cast<int>(object->m_draws390.size())) {
                int instance_num = 0;
                for (auto end = object->m_draws390[index].end(), it = object->m_draws390[index].begin(); it != end; ++it) {
                    instance_num += static_cast<const MapDataBound*>(*it)->m_num;
                }
                if (instance_num > 0) {
                    items.push_back(object);
                    items.push_back(reinterpret_cast<MapObject*>(static_cast<ptrdiff_t>(index)));
                    total += instance_num;
                }
            }
        } else {
            items.push_back(object);
            ++total;
        }
    }
    if (total) {
        GE::VertexBuffer* buffer = nullptr;
        Eva::EmMatrix* matrices = nullptr;
        if (!m_world->m_unknown384) {
            buffer = node->GetDrawBuffer(total, nullptr, 0);
            if (buffer) buffer->Map(reinterpret_cast<void**>(&matrices), 0);
        } else {
            matrices = new (nullptr, -1, nullptr) Eva::EmMatrix[static_cast<unsigned int>(total)];
        }
        if (matrices) {
            Eva::EmMatrix* out = matrices;
            const unsigned int item_num = static_cast<unsigned int>(items.size());
            for (unsigned int i = 0; i < item_num; ++i) {
                MapObject* object = items[i];
                if (object->m_flags & 0x40) {
                    ++i;
                    const int index = static_cast<int>(reinterpret_cast<ptrdiff_t>(items[i]));
                    if (index >= 0 && index < static_cast<int>(object->m_draws390.size())) {
                        for (auto end = object->m_draws390[index].end(), it = object->m_draws390[index].begin(); it != end; ++it) {
                            const MapDataBound* bound = static_cast<const MapDataBound*>(*it);
                            const Eva::EmMatrix* instance = &object->m_instances[bound->m_first];
                            const int num = bound->m_num;
                            for (int j = 0; j < num; ++j) *out++ = *instance++;
                        }
                    }
                } else if (object->m_flags & 0x20) {
                    const MapNode* part = nullptr;
                    if (object->m_part_num > 0) part = object->m_parts;
                    *out++ = part->m_matrix;
                } else {
                    *out++ = object->m_matrix;
                }
            }
            if (!m_world->m_unknown384) {
                buffer->Unmap();
                Eva::InstancedRenderingParam param = {buffer, static_cast<unsigned int>(total), 0};
                MapModelInstances instances = {&param, lod};
                if (shadow) {
                    DrawModel(context, 0, &instances);
                } else {
                    DrawPass(context, flags, color, &instances);
                }
            } else if (m_world->m_unknown384 == 1) {
                if (shadow) {
                    UpdateInstanceBuffer(context, &buffer, total, matrices, lod);
                } else {
                    buffer = UpdateDrawBuffer(context, total, matrices, lod);
                }
                Eva::InstancedRenderingParam param = {buffer, static_cast<unsigned int>(total), 0};
                MapModelInstances instances = {&param, lod};
                if (shadow) {
                    Draw(context, 0, &instances);
                } else {
                    DrawPass(context, flags, color, &instances);
                }
                delete[] matrices;
            } else {
                GE::VertexBufferCreationDesc buffer_desc;
                buffer_desc.size = total * sizeof(Eva::EmMatrix);
                buffer_desc.stride = sizeof(Eva::EmMatrix);
                buffer_desc.usage = 0;
                buffer_desc.data = matrices;
                if (GE::CreateVertexBuffer(buffer_desc, &buffer, "Temp VertexBuffer") == 0) {
                    Eva::InstancedRenderingParam param = {buffer, static_cast<unsigned int>(total), 0};
                    MapModelInstances instances = {&param, lod};
                    if (shadow) {
                        Draw(context, 0, &instances);
                    } else {
                        DrawPass(context, flags, color, &instances);
                    }
                    delete[] matrices;
                    sub_140342be0(world, context, param.buffer);
                } else {
                    delete[] matrices;
                    matrices = nullptr;
                }
            }
        }
        if (!matrices) {
            const unsigned int object_num = static_cast<unsigned int>(list->size());
            if (shadow) {
                for (unsigned int i = 0; i < object_num; ++i) {
                    MapObject* object = (*list)[i];
                    if (static_cast<int>(reinterpret_cast<ptrdiff_t>(object)) > 2) object->Draw(context, 0, nullptr);
                }
            } else {
                for (unsigned int i = 0; i < object_num; ++i) {
                    MapObject* object = (*list)[i];
                    if (static_cast<int>(reinterpret_cast<ptrdiff_t>(object)) > 2) {
                        object->DrawPass(context, flags, color, nullptr);
                    }
                }
            }
        }
    }
}

// Room for a number of matrices on the stack, and on the heap for more. GUESS: names.
struct MapMatrixBuffer {
    enum { kNum = 0x80 };

    Eva::EmMatrix* Allocate(size_t num) {
        m_num = num;
        return num <= kNum ? m_matrices : new (nullptr, -1, nullptr) Eva::EmMatrix[num];
    }
    void Free(Eva::EmMatrix* matrices) {
        if (m_num > kNum) delete[] matrices;
    }

    size_t m_num;
    Eva::EmMatrix m_matrices[kNum];
};
static_assert(sizeof(MapMatrixBuffer) == 0x2010, "MapMatrixBuffer");

// The same for the objects that throw a shadow.
void MapObject::DrawShadowList(Eva::EmDrawContext* context, int custom, const MapDrawColor* color, int lod) {
    Game::Common::System::RenderSettingDesc desc;
    Game::Common::System::RenderSettings::GetDesc(desc);
    if ((m_flags & 0x1000) && !desc.grass_action) return;
    m_flags |= 0x40000000;
    MapWorld* world = m_world;
    Eva::EmDraw::GetInstance();
    context->GetGeDeviceContext();
    if (!m_in_draw_list3a0) return;
    MapObjectModel* model = FindModel(m_shown_model);
    if (!model) return;
    MapModelNode* node = model->m_node;
    if (lod >= 0 && !node) {
        if (model->m_nodes.size() <= static_cast<unsigned int>(lod)) return;
        node = model->m_nodes[lod];
    }
    if (!node) return;

    std::vector<MapObject*> single;
    std::vector<MapObject*>* list;
    if (model->GetUnknown190(0) > 0.0f) {
        single.push_back(this);
        list = &single;
    } else {
        list = world->FindDrawList3a0(node, m_models ? m_models[m_shown_model].m_channels[0].clip : 0, GetFrame(0), 0);
        if (!list) return;
    }
    const unsigned int num = static_cast<unsigned int>(list->size());
    int total = 0;
    std::vector<MapObject*> items;
    items.reserve(num * 2);
    for (unsigned int i = 0; i < num; ++i) {
        MapObject* object = (*list)[i];
        if (!object) break;
        if (object->m_flags & 0x40) {
            ++i;
            const int index = static_cast<int>(reinterpret_cast<ptrdiff_t>((*list)[i]));
            if (index >= 0 && index < static_cast<int>(object->m_draws3a0.size())) {
                int instance_num = 0;
                for (auto end = object->m_draws3a0[index].end(), it = object->m_draws3a0[index].begin(); it != end; ++it) {
                    instance_num += static_cast<const MapDataBound*>(*it)->m_num;
                }
                if (instance_num > 0) {
                    items.push_back(object);
                    items.push_back(reinterpret_cast<MapObject*>(static_cast<ptrdiff_t>(index)));
                    total += instance_num;
                }
            }
        } else {
            items.push_back(object);
            ++total;
        }
    }
    if (total) {
        MapMatrixBuffer room;
        memset(&room, 0, sizeof(room));
        GE::VertexBuffer* buffer = nullptr;
        Eva::EmMatrix* matrices = nullptr;
        if (!m_world->m_unknown384) {
            buffer = node->GetDrawBuffer(total, nullptr, 0);
            if (buffer) buffer->Map(reinterpret_cast<void**>(&matrices), 0);
        } else {
            matrices = room.Allocate(static_cast<unsigned int>(total));
        }
        context->SetFrustumCullingEnable(0, nullptr, nullptr);
        if (matrices) {
            Eva::EmMatrix* out = matrices;
            const unsigned int item_num = static_cast<unsigned int>(items.size());
            for (unsigned int i = 0; i < item_num; ++i) {
                MapObject* object = items[i];
                if (object->m_flags & 0x40) {
                    ++i;
                    const int index = static_cast<int>(reinterpret_cast<ptrdiff_t>(items[i]));
                    if (index >= 0 && index < static_cast<int>(object->m_draws3a0.size())) {
                        for (auto end = object->m_draws3a0[index].end(), it = object->m_draws3a0[index].begin(); it != end; ++it) {
                            const MapDataBound* bound = static_cast<const MapDataBound*>(*it);
                            const Eva::EmMatrix* instance = &object->m_instances[bound->m_first];
                            const int num = bound->m_num;
                            for (int j = 0; j < num; ++j) *out++ = *instance++;
                        }
                    }
                } else if (object->m_flags & 0x20) {
                    const MapNode* part = nullptr;
                    if (object->m_part_num > 0) part = object->m_parts;
                    *out++ = part->m_matrix;
                } else {
                    *out++ = object->m_matrix;
                }
            }
            if (!m_world->m_unknown384) {
                Eva::InstancedRenderingParam param = {buffer, static_cast<unsigned int>(total), 0};
                MapModelInstances instances = {&param, lod};
                buffer->Unmap();
                Draw(context, custom, &instances);
            } else if (m_world->m_unknown384 == 1) {
                UpdateInstanceBuffer(context, &buffer, total, matrices, lod);
                Eva::InstancedRenderingParam param = {buffer, static_cast<unsigned int>(total), 0};
                MapModelInstances instances = {&param, lod};
                Draw(context, custom, &instances);
                room.Free(matrices);
            } else {
                GE::VertexBuffer* temporary = nullptr;
                GE::VertexBufferCreationDesc buffer_desc;
                buffer_desc.size = total * sizeof(Eva::EmMatrix);
                buffer_desc.stride = sizeof(Eva::EmMatrix);
                buffer_desc.usage = 0;
                buffer_desc.data = matrices;
                if (GE::CreateVertexBuffer(buffer_desc, &temporary, "Temp VertexBuffer") == 0) {
                    Eva::InstancedRenderingParam param = {temporary, static_cast<unsigned int>(total), 0};
                    MapModelInstances instances = {&param, lod};
                    Draw(context, custom, &instances);
                    room.Free(matrices);
                    sub_140342be0(world, context, param.buffer);
                } else {
                    room.Free(matrices);
                    matrices = nullptr;
                }
            }
        }
        if (!matrices) {
            const unsigned int object_num = static_cast<unsigned int>(list->size());
            for (unsigned int i = 0; i < object_num; ++i) {
                MapObject* object = (*list)[i];
                if (object && static_cast<int>(reinterpret_cast<ptrdiff_t>(object)) > 2) object->Draw(context, 0, nullptr);
            }
        }
    }
}

}  // namespace XG
