// XG::MapNode: one collision body of a map object and its fragments.
#include "XG/MapNode.h"

#include "Game/Battle/FpfMath.h"
#include "XG/Heap.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "XG/Monitor.h"

namespace XG {

using Eva::EmMatrix;
using Eva::EmVector;

namespace {

inline float SquaredLength(const EmVector& v) { float x = v.x, y = v.y, z = v.z; return x * x + y * y + z * z; }

inline MapVector4 ToPhysics(const EmVector* v) {
    MapVector4 result;
    result.v = _mm_setr_ps(v->x, v->y, v->z, 0.0f);
    return result;
}

union MapTransform {
    MapVector4 v[4];
    float m[4][4];
};

typedef void (MapNode::*MapContactSlot)(const MapPhysicsInput& input, const MapContactEvent& event);

}  // namespace

// Bodies that are not part of this unit; the names carry the address. The
// first group queues a command for the next step of the Havok world, the second
// one acts at once.
void sub_140307ef0(MapPhysicsWorld* physics, MapBodyId body);
void sub_1403083b0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& impulse, const MapVector4& position);
void sub_1403087c0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& velocity);
void sub_140308870(MapPhysicsWorld* physics, MapBodyId body, int value);
void sub_1403088b0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& linear, const MapVector4& angular);
void sub_1403089a0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& value);
void sub_140308a40(MapPhysicsWorld* physics, MapBodyId body, int type);
void sub_140308c20(MapPhysicsWorld* physics, MapBodyId body, const MapVector4* transform);

void sub_140c80c50(MapPhysicsWorld* physics, const MapBodyId* body, int arg3, int arg4, int arg5);
void sub_140c9c4f0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4* transform, int arg4);
void sub_140c9c940(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& velocity);
void sub_140c9ca70(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& velocity);
void sub_140c9d0d0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& impulse, const MapVector4& position);
void sub_140c9d770(MapPhysicsWorld* physics, MapBodyId body, int type, int arg4);
void sub_140c9e590(MapPhysicsWorld* physics, MapBodyId body, int value, int arg4);

void* sub_140c84270(MapPhysicsWorld* physics, int event, MapBodyId body);  // the signal of a body
void sub_140329c00(void* signal, MapNode* node, MapContactSlot slot, const char* name);
int* sub_140329c90(void* signal, int* result, MapNode* node, MapContactSlot slot);
const void* sub_140d177a0(const void* manifold);
const unsigned int* sub_140d17800(const void* arg);  // two shape keys

MapNode* sub_14030f7f0(MapPhysicsWorld* physics, unsigned int body, unsigned int shape_key, int* index);
int sub_140312040(const EmMatrix* a, const EmMatrix* b, float tolerance);  // equal
void sub_140337450(MapObject* object, MapNode* node);
void sub_14033e420(void* event, const void* data);

extern const MapVector4 g_1414c6b90[3];  // the unit rotation

// Stops listening to an event of a body.
static void RemoveSlot(MapPhysicsWorld* physics, int event, MapBodyId body, MapNode* node, MapContactSlot slot) {
    MonitorLock lock(physics->m_monitor);
    int result;
    sub_140329c90(sub_140c84270(physics, event, body), &result, node, slot);
}

void MapNode::Wake(int notify, int deferred) {
    if (m_awake) {
        if (m_break_awake) {
            if (deferred) {
                sub_1403086f0(m_physics, m_break_body, 1);
            } else {
                sub_140c815a0(m_physics, &m_break_body, 1, 0);
            }
            m_break_awake = 0;
        }
        if (m_body.IsValid() && m_body_awake) {
            if (!(m_object->m_flags & 0x10)) {
                if (deferred) {
                    sub_1403086f0(m_physics, m_body, 1);
                } else {
                    sub_140c815a0(m_physics, &m_body, 1, 0);
                }
            }
            m_body_awake = 0;
        }
    }
    m_awake = 1;
    if (m_flags & 0x40000) return;
    if (m_breakable) {
        m_break_time = m_data->m_break_time;
        if (deferred) {
            sub_1403082a0(m_physics, m_break_body);
        } else {
            sub_140c80c50(m_physics, &m_break_body, 1, 2, 0);
        }
        m_break_awake = 1;
        if (m_break_time <= 0.0f) m_break_time = 0.0f;
    } else if (m_body.IsValid()) {
        if (!(m_object->m_flags & 0x10)) {
            if (deferred) {
                sub_1403082a0(m_physics, m_body);
            } else {
                sub_140c80c50(m_physics, &m_body, 1, 2, 0);
            }
        }
        m_body_awake = 1;
    }
    if (m_event && notify && !(m_flags & 0x80000)) {
        sub_140326590(m_object->m_world, m_event, 4, m_object, this, nullptr, -1);
    }
    if (notify) m_flags |= 0x80000;
}

void MapNode::WakeAll(int notify, int deferred) {
    Wake(notify, deferred);
    MapNode* child = m_child;
    if (m_breakable) {
        for (; child; child = child->m_next) {
            child->Sleep(notify, 0, deferred);
            if (child->m_child) child->m_child->SleepAll(notify, 0, deferred);
        }
    } else if (child) {
        child->WakeAll(notify, deferred);
    }
    if (m_next) m_next->WakeAll(notify, deferred);
}

void MapNode::ApplyImpulse(const EmVector* impulse, const EmVector* position, int deferred) {
    if (m_breakable) {
        if (m_break_body.IsValid()) {
            if (deferred) {
                sub_1403083b0(m_physics, m_break_body, ToPhysics(impulse), ToPhysics(position));
            } else {
                sub_140c9d0d0(m_physics, m_break_body, ToPhysics(impulse), ToPhysics(position));
            }
        }
    } else if (m_body.IsValid()) {
        if (deferred) {
            sub_1403083b0(m_physics, m_body, ToPhysics(impulse), ToPhysics(position));
        } else {
            sub_140c9d0d0(m_physics, m_body, ToPhysics(impulse), ToPhysics(position));
        }
    }
}

void MapNode::ApplyImpulseAll(const EmVector* impulse, const EmVector* position, int deferred, int siblings) {
    if (m_breakable) {
        if (m_break_body.IsValid()) {
            if (deferred) {
                sub_1403083b0(m_physics, m_break_body, ToPhysics(impulse), ToPhysics(position));
            } else {
                sub_140c9d0d0(m_physics, m_break_body, ToPhysics(impulse), ToPhysics(position));
            }
        }
    } else if (m_body.IsValid()) {
        if (deferred) {
            sub_1403083b0(m_physics, m_body, ToPhysics(impulse), ToPhysics(position));
        } else {
            sub_140c9d0d0(m_physics, m_body, ToPhysics(impulse), ToPhysics(position));
        }
    }
    if (m_child) m_child->ApplyImpulseAll(impulse, position, deferred, 1);
    if (siblings && m_next) m_next->ApplyImpulseAll(impulse, position, deferred, 1);
}

// Breaks the node into its fragments, or frees its own body.
void MapNode::Break(int deferred, const EmVector* arg2, const EmVector* arg3) {
    if (!m_breakable) return;
    if (!deferred) m_physics->m_monitor.Lock();
    if (m_child) {
        if (SquaredLength(*arg2) != 0.0f) {
            m_child->ApplyImpulseAll(arg2, arg3, deferred, 0);
        }
        m_child->WakeAll(0, deferred);
    }
    if (m_break_awake) {
        if (deferred) {
            sub_1403086f0(m_physics, m_break_body, 1);
        } else {
            sub_140307ef0(m_physics, m_break_body);
        }
        m_break_awake = 0;
    }
    m_breakable = 0;
    m_break_time = 0.0f;
    if (m_event && (m_event->m_flags & 0x20000)) {
        sub_140326590(m_object->m_world, m_event, 0x20, m_object, this, nullptr, -1);
    }
    int broken = 0;
    if (m_break_parts_callback && m_break_parts_callback->Invoke(this)) {
        if (m_break_off_callback) m_break_off_callback->Invoke(this);
        if (m_break_time == 0.0f) {
            broken = 1;
            m_flags |= 0x50000;
            if (m_child) {
                m_child->SetFlag10000Unbroken(1);
                m_child->RemoveUnbroken(1);
            }
        }
    }
    if (!broken && m_body.IsValid() && !m_body_awake) {
        if (deferred) {
            if (SquaredLength(*arg2) > 0.0f) {
                sub_1403083b0(m_physics, m_body, ToPhysics(arg3), ToPhysics(arg2));
            }
            sub_1403082a0(m_physics, m_body);
        } else {
            if (SquaredLength(*arg2) > 0.0f) {
                sub_140c9d0d0(m_physics, m_body, ToPhysics(arg3), ToPhysics(arg2));
            }
            sub_140c80c50(m_physics, &m_body, 1, 2, 0);
        }
        m_body_awake = 1;
    }
    if (!deferred) m_physics->m_monitor.Unlock();
    m_object->m_shown_model = 0;
}

void MapNode::ReleaseBreakBody(int deferred) {
    m_breakable = 0;
    m_break_awake = 0;
    if (m_break_body.IsValid()) {
        if (deferred) {
            sub_140308560(m_physics, m_break_body, 1);
        } else {
            sub_140303920(m_physics, m_break_body);
        }
        m_break_body = MapBodyId();
    }
    if (m_break_shape) {
        if (m_break_shape->IsRegistered()) {
            if (deferred) {
                sub_140308e40(m_physics, m_break_shape);
            } else {
                sub_14030ae00(m_physics->m_shapes, m_break_shape);
            }
        }
        sub_140ab7e60(m_break_shape);
        m_break_shape = nullptr;
    }
}

// Takes the node, its fragments and its siblings out of the Havok world.
void MapNode::ReleasePhysics(int deferred) {
    if (m_attachment_num > 0) {
        m_body_awake = 0;
        if (m_body.IsValid()) {
            if (deferred) {
                sub_140308560(m_physics, m_body, 1);
            } else {
                sub_140303920(m_physics, m_body);
            }
            m_body = MapBodyId();
        }
        if (m_shape) {
            if (m_shape->IsRegistered()) {
                if (deferred) {
                    sub_140308e40(m_physics, m_shape);
                } else {
                    sub_14030ae00(m_physics->m_shapes, m_shape);
                }
            }
            sub_140ab7e60(m_shape);
            m_shape = nullptr;
        }
    }
    if (m_has_event) sub_14033e420(m_event, m_data->GetUnknown10());
    if (m_child) m_child->ReleasePhysics(deferred);
    m_flags &= ~0xc0000;
    m_breakable = 0;
    m_break_awake = 0;
    if (m_break_body.IsValid()) {
        if (deferred) {
            sub_140308560(m_physics, m_break_body, 1);
        } else {
            sub_140303920(m_physics, m_break_body);
        }
        m_break_body = MapBodyId();
    }
    if (m_break_shape) {
        if (m_break_shape->IsRegistered()) {
            if (deferred) {
                sub_140308e40(m_physics, m_break_shape);
            } else {
                sub_14030ae00(m_physics->m_shapes, m_break_shape);
            }
        }
        sub_140ab7e60(m_break_shape);
        m_break_shape = nullptr;
    }
    m_physics = nullptr;
    if (m_next) m_next->ReleasePhysics(deferred);
}

void MapNode::SendEventAll(int kind, void* user) {
    if (m_event && (m_event->m_flags & kind & 0xff7f000)) {
        sub_140326590(m_object->m_world, m_event, kind, m_object, this, user, -1);
    }
    if (m_child) m_child->SendEventAll(kind, user);
    if (m_next) m_next->SendEventAll(kind, user);
}

void MapNode::Forward7450() { sub_140337450(m_object, this); }

MapNode::Attachment* MapNode::GetAttachment(int index) const {
    if (index < 0 || index >= m_attachment_num) return nullptr;
    return &m_attachments[index];
}

int MapNode::IsMoving() const {
    if (m_breakable && m_break_body.IsValid()) return m_physics->GetMotionType(m_break_body) != 0;
    return m_flags & 0x100000;
}

// A contact between a body of this object and another one.
void MapNode::OnContact(const MapPhysicsInput& input, const MapContactEvent& event) {
    unsigned int body, other_body, key, other_key;
    switch (event.m_type) {
    case 1:
        body = event.m_bodies[input.m_body_index];
        other_body = event.m_bodies[1 - input.m_body_index];
        other_key = event.m_shape_keys[1 - input.m_body_index];
        key = event.m_shape_keys[input.m_body_index];
        break;
    case 2: {
        unsigned int side = input.m_body_index;
        body = event.m_bodies[side];
        other_body = event.m_bodies[1 - side];
        const unsigned int* keys = sub_140d17800(sub_140d177a0(event.m_manifold));
        if (side) {
            key = keys[1];
            other_key = sub_140d17800(sub_140d177a0(event.m_manifold))[0];
        } else {
            key = keys[0];
            other_key = sub_140d17800(sub_140d177a0(event.m_manifold))[1];
        }
        break;
    }
    default:
        return;
    }
    MapPhysicsWorld* physics = m_object->m_world->m_physics;
    int index = -1;
    MapNode* node = sub_14030f7f0(physics, body, key, &index);
    MapNode* other = sub_14030f7f0(physics, other_body, other_key, nullptr);
    if (m_contact_point_callback) {
        m_contact_point_callback->Invoke(node, other, const_cast<MapPhysicsInput*>(&input),
                                         const_cast<MapContactEvent*>(&event), index);
    }
    MapEventData* data = node->m_event;
    if (data && (data->m_flags & 0x10000)) {
        sub_140326590(m_object->m_world, data, 0x10, m_object, node, other, index);
    }
    data = static_cast<MapEventData*>(m_object->GetUnknown7490());
    if (data && (data->m_flags & 0x10000)) {
        sub_140326590(m_object->m_world, data, 0x10, m_object, node, other, index);
    }
}

// Another body enters or leaves the space of this object.
void MapNode::OnPhantom(const MapPhysicsInput& input, const MapPhantomEvent& event) {
    unsigned int other_body = event.m_bodies[1 - input.m_body_index];
    int index = -1;
    MapNode* node = this;
    MapNode* other = sub_14030f7f0(m_object->m_world->m_physics, other_body,
                                   event.m_shape_keys[1 - input.m_body_index], nullptr);
    if (m_object->m_flags & 0x40) {
        node = sub_14030f7f0(m_object->m_world->m_physics, event.m_bodies[input.m_body_index],
                             event.m_shape_keys[input.m_body_index], &index);
    }
    void* user = input.m_world->GetUserData(other_body);
    switch (event.m_status) {
    case 0:
        if (m_object->m_phantom_enter) m_object->m_phantom_enter->Invoke(m_object, 1, user, index);
        break;
    case 1:
        if (m_object->m_phantom_leave) m_object->m_phantom_leave->Invoke(m_object, 2, user, index);
        break;
    }
    MapEventData* data = node->m_event;
    for (int i = 0; i < 2; ++i) {
        if (data) {
            switch (event.m_status) {
            case 0:
                if (data->m_flags & 0x1000) {
                    sub_140326590(m_object->m_world, data, 1, m_object, node, other, index);
                }
                break;
            case 1:
                if (data->m_flags & 0x2000) {
                    sub_140326590(m_object->m_world, data, 2, m_object, node, other, index);
                }
                break;
            }
        }
        data = static_cast<MapEventData*>(m_object->GetUnknown7490());
    }
}

void MapNode::CreatePhysicsAll(MapPhysicsWorld* physics) {
    MapNode* node = this;
    do {
        node->CreatePhysics(physics);
        node = node->m_next;
    } while (node);
}

void MapNode::Sleep(int woken, int slept, int deferred) {
    if (m_awake) {
        if (m_event && slept && IsPresent() && (m_flags & 0x80000)) {
            sub_140326590(m_object->m_world, m_event, 8, m_object, this, nullptr, -1);
        }
        if (m_break_awake) {
            if (deferred) {
                sub_1403086f0(m_physics, m_break_body, 1);
            } else {
                sub_140c815a0(m_physics, &m_break_body, 1, 0);
            }
            m_break_awake = 0;
        }
        if (m_body.IsValid() && m_body_awake) {
            if (!(m_object->m_flags & 0x10)) {
                if (deferred) {
                    sub_1403086f0(m_physics, m_body, 1);
                } else {
                    sub_140c815a0(m_physics, &m_body, 1, 0);
                }
            }
            m_body_awake = 0;
        }
        m_awake = 0;
    } else if (m_event && IsPresent()) {
        if (woken && !(m_flags & 0x80000)) {
            sub_140326590(m_object->m_world, m_event, 4, m_object, this, nullptr, -1);
        }
        if (slept && (m_flags & 0x80000)) {
            sub_140326590(m_object->m_world, m_event, 8, m_object, this, nullptr, -1);
        }
    }
    if (woken) {
        m_flags |= 0x80000;
    } else if (slept) {
        m_flags &= ~0x80000;
    }
}

void MapNode::SleepAll(int woken, int slept, int deferred) {
    if (m_awake) {
        if (m_event && slept && IsPresent() && (m_flags & 0x80000)) {
            sub_140326590(m_object->m_world, m_event, 8, m_object, this, nullptr, -1);
        }
        if (m_break_awake) {
            if (deferred) {
                sub_1403086f0(m_physics, m_break_body, 1);
            } else {
                sub_140c815a0(m_physics, &m_break_body, 1, 0);
            }
            m_break_awake = 0;
        }
        if (m_body.IsValid() && m_body_awake) {
            if (!(m_object->m_flags & 0x10)) {
                if (deferred) {
                    sub_1403086f0(m_physics, m_body, 1);
                } else {
                    sub_140c815a0(m_physics, &m_body, 1, 0);
                }
            }
            m_body_awake = 0;
        }
        m_awake = 0;
    } else if (m_event && IsPresent()) {
        if (woken && !(m_flags & 0x80000)) {
            sub_140326590(m_object->m_world, m_event, 4, m_object, this, nullptr, -1);
        }
        if (slept && (m_flags & 0x80000)) {
            sub_140326590(m_object->m_world, m_event, 8, m_object, this, nullptr, -1);
        }
    }
    if (woken) {
        m_flags |= 0x80000;
    } else if (slept) {
        m_flags &= ~0x80000;
    }
    if (m_child) m_child->SleepAll(woken, slept, deferred);
    if (m_next) m_next->SleepAll(woken, slept, deferred);
}

// A limit with the top bit set only lowers the limit that is there.
void MapNode::SetLimit(int limit, int siblings) {
    m_flags |= 0x20000000;
    if (limit < 0) {
        unsigned int value = limit & 0x7fffffff;
        if (m_limit > value) m_limit = value;
    } else {
        m_limit = limit;
    }
    if (m_child) m_child->SetLimit(limit, 1);
    if (m_next && siblings) m_next->SetLimit(limit, 1);
}

void MapNode::SetFlag20000000(int siblings) {
    m_flags |= 0x20000000;
    if (m_child) m_child->SetFlag20000000(1);
    if (m_next && siblings) m_next->SetFlag20000000(1);
}

void MapNode::SetVelocity(const EmVector* velocity, int deferred) {
    MapVector4 v = {velocity->v};
    if (deferred) {
        if (m_body.IsValid()) sub_1403087c0(m_physics, m_body, v);
        if (m_break_body.IsValid()) sub_1403087c0(m_physics, m_break_body, v);
    } else {
        if (m_body.IsValid()) sub_140c9ca70(m_physics, m_body, v);
        if (m_break_body.IsValid()) sub_140c9ca70(m_physics, m_break_body, v);
    }
}

// Places the node and moves its bodies when that changed anything.
void MapNode::Transform(const EmMatrix* matrix, int deferred) {
    EmMatrix previous = m_matrix;
    EmMatrix& current = m_matrix;
    {
        EmMatrix local = m_local;
        current = *Game::Battle::PostMultiplyMatrix(&local, matrix);
    }
    if (!sub_140312040(&current, &previous, 1.0f / 8388608.0f)) {
        MapTransform transform;
        transform.v[0].v = g_1414c6b90[0].v;
        transform.v[1].v = g_1414c6b90[1].v;
        transform.v[2].v = g_1414c6b90[2].v;
        transform.m[0][0] = current.m[0][0];
        transform.m[0][1] = current.m[0][1];
        transform.m[0][2] = current.m[0][2];
        transform.m[1][0] = current.m[1][0];
        transform.m[1][1] = current.m[1][1];
        transform.m[1][2] = current.m[1][2];
        transform.m[2][0] = current.m[2][0];
        transform.m[2][1] = current.m[2][1];
        transform.m[2][2] = current.m[2][2];
        transform.v[3].v = _mm_setr_ps(current.m[3][0], current.m[3][1], current.m[3][2], 0.0f);
        if (deferred) {
            if (m_body.IsValid()) sub_140308c20(m_physics, m_body, transform.v);
            if (m_break_body.IsValid()) sub_140308c20(m_physics, m_break_body, transform.v);
        } else {
            if (m_body.IsValid()) sub_140c9c4f0(m_physics, m_body, transform.v, 0);
            if (m_break_body.IsValid()) sub_140c9c4f0(m_physics, m_break_body, transform.v, 0);
        }
    }
}

void MapNode::SetContactPointCallback(MapContactPointCallbackFunctor<void>::Callback callback) {
    if (!(m_event && (m_event->m_flags & 0x10000))) {
        if (m_contact_point_callback) {
            if (!callback) {
                if (m_break_body.IsValid()) RemoveSlot(m_physics, 2, m_break_body, this, &MapNode::OnContact);
                if (m_body.IsValid()) RemoveSlot(m_physics, 2, m_body, this, &MapNode::OnContact);
            }
        } else if (callback) {
            if (m_break_body.IsValid()) {
                MapPhysicsWorld* physics = m_physics;
                MapBodyId body = m_break_body;
                MonitorLock lock(physics->m_monitor);
                sub_140329c00(sub_140c84270(physics, 2, body), this, &MapNode::OnContact, "MapNode");
            }
            if (m_body.IsValid()) {
                MapPhysicsWorld* physics = m_physics;
                MapBodyId body = m_body;
                MonitorLock lock(physics->m_monitor);
                sub_140329c00(sub_140c84270(physics, 2, body), this, &MapNode::OnContact, "MapNode");
            }
        }
    }
    if (m_contact_point_callback) {
        delete m_contact_point_callback;
        m_contact_point_callback = nullptr;
    }
    if (callback) {
        m_contact_point_callback = new (nullptr, -1, nullptr) MapContactPointCallbackFunctor<void>(callback);
    }
}

void MapNode::SetFlag40000(int siblings) {
    m_flags |= 0x40000;
    if (m_child) m_child->SetFlag40000(1);
    if (m_next && siblings) m_next->SetFlag40000(1);
}

void MapNode::SetUnknownE730(int value, int deferred) {
    if (deferred) {
        if (m_body.IsValid()) sub_140308870(m_physics, m_body, value);
        if (m_break_body.IsValid()) sub_140308870(m_physics, m_break_body, value);
    } else {
        if (m_body.IsValid()) sub_140c9e590(m_physics, m_body, value, 0);
        if (m_break_body.IsValid()) sub_140c9e590(m_physics, m_break_body, value, 0);
    }
}

void MapNode::SetFlag10000(int siblings) {
    m_flags |= 0x10000;
    if (m_child) m_child->SetFlag10000(1);
    if (m_next && siblings) m_next->SetFlag10000(1);
}

void MapNode::SetVelocities(const EmVector* linear, const EmVector* angular, int deferred) {
    if (deferred) {
        if (m_body.IsValid()) {
            sub_1403088b0(m_physics, m_body, ToPhysics(linear), ToPhysics(angular));
        }
        if (m_break_body.IsValid()) {
            sub_1403088b0(m_physics, m_break_body, ToPhysics(linear), ToPhysics(angular));
        }
    } else {
        if (m_body.IsValid()) {
            sub_140c9c940(m_physics, m_body, ToPhysics(linear));
            sub_140c9ca70(m_physics, m_body, ToPhysics(angular));
        }
        if (m_break_body.IsValid()) {
            sub_140c9c940(m_physics, m_break_body, ToPhysics(linear));
            sub_140c9ca70(m_physics, m_break_body, ToPhysics(angular));
        }
    }
}

void MapNode::SetUnknownEe70(const EmVector* value, int deferred) {
    MapVector4 v = {value->v};
    if (deferred) {
        if (m_body.IsValid()) sub_1403089a0(m_physics, m_body, v);
        if (m_break_body.IsValid()) sub_1403089a0(m_physics, m_break_body, v);
    } else {
        if (m_body.IsValid()) sub_140c9c940(m_physics, m_body, v);
        if (m_break_body.IsValid()) sub_140c9ca70(m_physics, m_break_body, v);
    }
}

void MapNode::SetMotionType(int type, int deferred) {
    if (deferred) {
        if (m_body.IsValid()) sub_140308a40(m_physics, m_body, type);
        if (m_break_body.IsValid()) sub_140308a40(m_physics, m_break_body, type);
    } else {
        if (m_body.IsValid() && m_physics->GetMotionType(m_body) != type) {
            sub_140c9d770(m_physics, m_body, type, 0);
        }
        if (m_break_body.IsValid() && m_physics->GetMotionType(m_break_body) != type) {
            sub_140c9d770(m_physics, m_break_body, type, 0);
        }
    }
}

// 0x14032f5f0: a matrix of the engine from a transform of the Havok world.
void SetMatrixFromPhysics(EmMatrix* matrix, const float (*transform)[4]) {
    float m32 = transform[3][2], m31 = transform[3][1], m30 = transform[3][0];
    float m22 = transform[2][2], m21 = transform[2][1], m20 = transform[2][0];
    float m12 = transform[1][2], m11 = transform[1][1], m10 = transform[1][0];
    float m02 = transform[0][2], m01 = transform[0][1], m00 = transform[0][0];
    matrix->m[0][0] = m00;
    matrix->m[0][1] = m01;
    matrix->m[0][2] = m02;
    matrix->m[0][3] = 0.0f;
    matrix->m[1][0] = m10;
    matrix->m[1][1] = m11;
    matrix->m[1][2] = m12;
    matrix->m[1][3] = 0.0f;
    matrix->m[2][0] = m20;
    matrix->m[2][1] = m21;
    matrix->m[2][2] = m22;
    matrix->m[2][3] = 0.0f;
    matrix->m[3][0] = m30;
    matrix->m[3][1] = m31;
    matrix->m[3][2] = m32;
    matrix->m[3][3] = 1.0f;
}

void MapNode::Update(float dt, int arg2, MapUpdateResult arg3, int arg4) {
    MapNode* node = this;
    do {
        MapUpdateResult result = node->UpdateOne(dt, arg2, arg3, arg4);
        if (node->m_child) node->m_child->Update(dt, arg2, result, arg4);
        node->m_flags &= ~0x200000;
        node = node->m_next;
    } while (node);
}

}  // namespace XG
