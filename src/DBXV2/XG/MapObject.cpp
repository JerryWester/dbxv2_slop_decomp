// The Clone functions allocate inside a terminate region.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "Job/Helper.h"

#include "Game/Battle/FpfMath.h"
#include "Game/Common/Chara.h"

namespace XG {

// Bodies that are not part of this unit; the names carry the address.
void* sub_1403030c0(MapPhysicsWorld* world, int kind);
void sub_140319420(MapObjectModel* model, int deferred);
void sub_14031cc90(MapObjectModel* model, MapObject* object);
void sub_14031ea90(MapObjectModel* model, int channel, int arg1, int arg2);
void sub_140c80c50(MapPhysicsWorld* physics, const MapBodyId* body, int arg3, int arg4, int arg5);
void sub_140326690(MapWorld* world, void* arg1, int arg2, MapObject* object, void* arg3, void* arg4, int arg5, int arg6);
void sub_1403334b0(MapObject* object, MapPhysicsWorld* world, int arg);
void sub_1403338f0(MapObject* object, MapPhysicsWorld* world);
void sub_140333ae0(MapObject* object, int arg);
void sub_14033e420(void* arg1, const void* arg2);
void sub_140303920(MapPhysicsWorld* physics, MapBodyId body);
void sub_140308560(MapPhysicsWorld* physics, MapBodyId body, int arg3);
void sub_140319f40(MapObjectModel* model, int deferred);
void sub_140ab7e60(void* object);  // drops a reference
// Moves the animations on. The result says what has ended.
int sub_1403205e0(MapObjectModel* model, MapObject* object, float dt, int arg);
void sub_140320c10(MapObjectModel* model, float dt, int arg3, int arg4);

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

// 0x140326520: the phantom callback of an object the game gave none.
void DefaultPhantomCallback(MapObject* object, int arg2, void* arg3, int arg4) {
    MapWorld* world = object->m_world;
    sub_140326590(world, object->GetUnknown7490(), arg2, object, nullptr, arg3, arg4);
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
        for (int i = 0; i < m_model_num; ++i) sub_140319420(GetModel(i), deferred);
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
            sub_140333ae0(this, 0);
            if (m_parts) {
                m_parts->CreatePhysicsAll(nullptr);
            }
            sub_1403338f0(this, m_physics);
        }
        for (int i = 0; i < m_model_num; ++i) {
            sub_14031cc90(GetModel(i), this);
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
    for (int i = 0; i < m_model_num; ++i) sub_140319f40(GetModel(i), deferred);
    if (m_physics) {
        if (m_flags & 0x40) {
            MapBodyId body = m_body;
            unsigned int index = body.value & 0xffffff;
            if (index != 0xffffff && index < m_physics->m_body_num) {
                const MapPhysicsBody* record = &m_physics->m_bodies[index];
                if ((record->m_flags & 3) && record->m_id == body.value) {
                    if (deferred) {
                        sub_140308560(m_physics, body, 1);
                    } else {
                        sub_140303920(m_physics, body);
                    }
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

}  // namespace XG
