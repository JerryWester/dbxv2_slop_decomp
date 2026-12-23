// XG::MapNode: one collision body of a map object and its fragments.
#include "XG/MapNode.h"

#include "Game/Battle/FpfMath.h"
#include "XG/Heap.h"
#include "XG/MapHelper.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "XG/Monitor.h"

namespace XG {

using Eva::EmMatrix;
using Eva::EmVector;

void sub_140309230(EmMatrix* out, const EmMatrix* matrix);  // inverse of a rigid transform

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

inline EmMatrix Multiply(EmMatrix a, const EmMatrix& b) { return *Game::Battle::PostMultiplyMatrix(&a, &b); }
// PostMultiplyMatrix written out: the game has both forms.
// The order in which the rows of b are read decides the registers.
__forceinline EmMatrix MultiplyRows(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix t = a;
    const __m128 b2 = b.r[2];
    const __m128 b3 = b.r[3];
    const __m128 b1 = b.r[1];
    const __m128 b0 = b.r[0];
    for (int i = 0; i < 4; ++i) {
        __m128 x = _mm_set1_ps(t.m[i][0]);
        __m128 y = _mm_set1_ps(t.m[i][1]);
        __m128 z = _mm_set1_ps(t.m[i][2]);
        __m128 w = _mm_set1_ps(t.m[i][3]);
        t.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(z, b2), _mm_mul_ps(w, b3)),
                            _mm_add_ps(_mm_mul_ps(x, b0), _mm_mul_ps(y, b1)));
    }
    return t;
}
inline EmMatrix Invert(const EmMatrix& matrix) {
    EmMatrix result;
    sub_140309230(&result, &matrix);
    return result;
}
inline float GetLength(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
inline void SetMatrix43(EmMatrix* out, float m00, float m01, float m02, float m10, float m11, float m12, float m20,
                        float m21, float m22, float m30, float m31, float m32) {
    out->m[0][0] = m00;
    out->m[0][1] = m01;
    out->m[0][2] = m02;
    out->m[0][3] = 0.0f;
    out->m[1][0] = m10;
    out->m[1][1] = m11;
    out->m[1][2] = m12;
    out->m[1][3] = 0.0f;
    out->m[2][0] = m20;
    out->m[2][1] = m21;
    out->m[2][2] = m22;
    out->m[2][3] = 0.0f;
    out->m[3][0] = m30;
    out->m[3][1] = m31;
    out->m[3][2] = m32;
    out->m[3][3] = 1.0f;
}
inline EmVector Divide(const EmVector& q, float divisor) {
    EmVector result;
    _mm_store_ps(&result.x, _mm_div_ps(q.v, _mm_set1_ps(divisor)));
    return result;
}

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

void sub_1403082d0(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& position, const MapVector4& rotation,
                   float time);
void sub_140c9d270(MapPhysicsWorld* physics, MapBodyId body, const MapVector4& position, const MapVector4& rotation,
                   float time);
const MapNode::Attachment::Resource* sub_140311090(const MapNodeResource* resource, int index);
MapEventData* sub_14033d830(const void* data);

int sub_140312040(const EmMatrix* a, const EmMatrix* b, float tolerance);  // equal
void sub_140337450(MapObject* object, MapNode* node);
void sub_14033e420(void* event, const void* data);

extern const MapVector4 g_1414c6b90[3];  // the unit rotation

// The transform of a node for its bodies.
inline void SetTransform(MapTransform* out, const EmMatrix& matrix) {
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

// Stops listening to an event of a body.
static void RemoveSlot(MapPhysicsWorld* physics, int event, MapBodyId body, MapNode* node, MapContactSlot slot) {
    MonitorLock lock(physics->m_monitor);
    int result;
    sub_140329c90(sub_140c84270(physics, event, body), &result, node, slot);
}

void MapNode::CreateAttachments(void* arg1, void* arg2, void* arg3, void* arg4) {
    for (int i = 0; i < m_attachment_num; ++i) {
        m_attachments[i].Create(static_cast<MapShapeParts*>(arg1), static_cast<std::vector<Attachment*>*>(arg2),
                                static_cast<const MapNamedMaterials*>(arg3), static_cast<const MapMaterialTags*>(arg4));
    }
}

void MapNode::PlaceAttachments(void* arg1, void* arg2, const EmMatrix* matrix, void* arg4, void* arg5, void* arg6,
                               int arg7, int arg8) {
    if (arg8 == -1) {
        const MapNodeBreakData* data = static_cast<const MapNodeBreakData*>(m_data->GetBreakData());
        if (data) arg8 = data->m_unknown08;
    }
    for (int i = 0; i < m_attachment_num; ++i) {
        m_attachments[i].Place(arg1, arg2, matrix, static_cast<const MapNamedMaterials*>(arg4),
                               static_cast<const MapMaterialTags*>(arg5), arg6, arg7, arg8);
    }
    for (MapNode* child = m_child; child; child = child->m_next) {
        EmMatrix world = Multiply(child->m_to_parent, *matrix);
        child->PlaceAttachments(arg1, arg2, &world, arg4, arg5, arg6, arg7, arg8);
    }
}

void MapNode::QueryAttachments(void* arg1, const EmMatrix* matrix, void* arg3, void* arg4, int arg5) {
    if (arg5 == -1) {
        const MapNodeBreakData* data = static_cast<const MapNodeBreakData*>(m_data->GetBreakData());
        if (data) arg5 = data->m_unknown08;
    }
    for (int i = 0; i < m_attachment_num; ++i) {
        m_attachments[i].Query(static_cast<MapShapeParts*>(arg1), matrix, static_cast<const MapNamedMaterials*>(arg3),
                               static_cast<const MapMaterialTags*>(arg4), arg5);
    }
    for (MapNode* child = m_child; child; child = child->m_next) {
        EmMatrix world = Multiply(child->m_to_parent, *matrix);
        child->QueryAttachments(arg1, &world, arg3, arg4, arg5);
    }
}

// The scale of the object along the axes of the node goes to its shapes.
void MapNode::CreateScaledAttachments(void* arg1, void* arg2, void* arg3, const EmMatrix* matrix,
                                      const EmVector* scale, void* arg6) {
    EmMatrix world = Multiply(m_local, *matrix);
    EmMatrix scaling;
    scaling = Eva::EmMathConst::mIdentity;
    scaling.m[0][0] = scale->x;
    scaling.m[1][1] = scale->y;
    scaling.m[2][2] = scale->z;
    EmMatrix scaled = MultiplyRows(MultiplyRows(m_local, scaling), Invert(m_local));
    EmVector node_scale(GetLength(scaled.Row(0)), GetLength(scaled.Row(1)), GetLength(scaled.Row(2)), 1.0f);
    for (int i = 0; i < m_attachment_num; ++i) {
        m_attachments[i].CreateScaled(static_cast<MapShapeParts*>(arg1), static_cast<std::vector<Attachment*>*>(arg2),
                                      static_cast<const MapNamedMaterials*>(arg3), &world, &node_scale,
                                      static_cast<const MapMaterialTags*>(arg6));
    }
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

void MapNode::Initialize(const MapNodeResource* resource, const MapNodeData* data, MapObject* object) {
    m_object = object;
    m_name = &resource->m_name;
    m_data = data;
    m_flags &= ~0x100000;
    m_parent = nullptr;
    m_child = nullptr;
    m_next = nullptr;
    if (resource->m_parent != -1) m_parent = object->sub_140337380(resource->m_parent);
    if (resource->m_child != -1) m_child = object->sub_140337380(resource->m_child);
    if (resource->m_next != -1) m_next = object->sub_140337380(resource->m_next);

    const float* m = m_data->m_matrix;
    SetMatrix43(&m_to_parent, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8], m[9], m[10], m[11]);
    MapNode* parent = m_parent;
    if (parent) {
        const EmMatrix& base = parent->m_local;
        m_local = Multiply(m_to_parent, base);
        m_matrix = Multiply(m_to_parent, parent->m_matrix);
    } else {
        m_local = m_to_parent;
        m_matrix = Multiply(m_to_parent, m_object->m_matrix);
    }
    m_unknown190 = m_local;

    m_attachment_num = m_data->m_attachment_num;
    if (m_attachment_num > 0) {
        const MapNodeAttachmentData* attachment = m_data->GetAttachments();
        m_attachments = new (nullptr, -1, nullptr) Attachment[m_attachment_num];
        for (int i = 0; i < m_attachment_num; ++i, ++attachment) {
            m_attachments[i].Initialize(sub_140311090(GetResource(), i), attachment, this);
        }
        const MapNodeMoveData* move = m_data->GetMove();
        if (move && move->m_type != 0) m_flags |= 0x100000;
    } else if (parent && (parent->m_flags & 0x100000)) {
        m_flags |= 0x100000;
    }

    m_has_event = 0;
    m_event = nullptr;
    if (m_data->m_offset10) {
        const void* event = reinterpret_cast<const char*>(m_data) + m_data->m_offset10;
        m_has_event = 1;
        m_event = sub_14033d830(event);
        if (!m_event) {
            m_has_event = 0;
            m_event = static_cast<MapEventData*>(const_cast<void*>(event));
        }
    }
    m_unknown078 = 0;
    if (m_data->m_break_offset) m_unknown078 = m_data->m_unknown18;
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
    MapNode* node = FindBodyNode(physics, body, key, &index);
    MapNode* other = FindBodyNode(physics, other_body, other_key, nullptr);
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
    MapNode* other = FindBodyNode(m_object->m_world->m_physics, other_body,
                                   event.m_shape_keys[1 - input.m_body_index], nullptr);
    if (m_object->m_flags & 0x40) {
        node = FindBodyNode(m_object->m_world->m_physics, event.m_bodies[input.m_body_index],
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
    m_matrix = Multiply(m_local, *matrix);
    const EmMatrix& current = m_matrix;
    if (!sub_140312040(&current, &previous, 1.0f / 8388608.0f)) {
        MapTransform transform;
        SetTransform(&transform, current);
        if (deferred) {
            if (m_body.IsValid()) sub_140308c20(m_physics, m_body, transform.v);
            if (m_break_body.IsValid()) sub_140308c20(m_physics, m_break_body, transform.v);
        } else {
            if (m_body.IsValid()) sub_140c9c4f0(m_physics, m_body, transform.v, 0);
            if (m_break_body.IsValid()) sub_140c9c4f0(m_physics, m_break_body, transform.v, 0);
        }
    }
}

static inline MapVector4 GetTurn(const EmMatrix* matrix) {
    EmVector rotation;
    Game::Battle::SetRotationFromBasis(&rotation, matrix);
    const float squared = rotation.x * rotation.x + rotation.y * rotation.y + rotation.z * rotation.z +
                          rotation.w * rotation.w;
    if (squared == 0.0f) {
        rotation.v = Eva::EmMathConst::qIdentity.v;
    } else {
        rotation = Divide(rotation, sqrtf(squared));
    }
    MapVector4 result;
    result.v = _mm_setr_ps(rotation.x, rotation.y, rotation.z, rotation.w);
    return result;
}

void MapNode::MoveBodies(const EmMatrix* matrix, float time, int deferred) {
    if (time > 0.0f) {
        MapVector4 turn = GetTurn(matrix);
        {
            MapVector4 position;
            position.v = _mm_loadu_ps(matrix->m[3]);
            if (deferred) {
                if (m_body.IsValid() && !m_physics->IsFixed(m_body)) {
                    sub_1403082d0(m_physics, m_body, position, turn, time);
                }
                if (m_break_body.IsValid() && !m_physics->IsFixed(m_break_body)) {
                    sub_1403082d0(m_physics, m_break_body, position, turn, time);
                } else if (m_attachment_num == 0) {
                    SetMatrix(matrix, deferred);
                }
            } else {
                if (m_body.IsValid() && !m_physics->IsFixed(m_body)) {
                    sub_140c9d270(m_physics, m_body, position, turn, time);
                }
                if (m_break_body.IsValid() && !m_physics->IsFixed(m_break_body)) {
                    sub_140c9d270(m_physics, m_break_body, position, turn, time);
                } else if (m_attachment_num == 0) {
                    SetMatrix(matrix, 0);
                }
            }
        }
    } else {
        MapTransform transform;
        SetTransform(&transform, m_matrix);
        if (deferred) {
            if (m_body.IsValid() && !m_physics->IsFixed(m_body)) sub_140308c20(m_physics, m_body, transform.v);
            if (m_break_body.IsValid() && !m_physics->IsFixed(m_break_body)) {
                sub_140308c20(m_physics, m_break_body, transform.v);
            } else if (m_attachment_num == 0) {
                SetMatrix(matrix, deferred);
            }
        } else {
            if (m_body.IsValid() && !m_physics->IsFixed(m_body)) sub_140c9c4f0(m_physics, m_body, transform.v, 0);
            if (m_break_body.IsValid() && !m_physics->IsFixed(m_break_body)) {
                sub_140c9c4f0(m_physics, m_break_body, transform.v, 0);
            } else if (m_attachment_num == 0) {
                SetMatrix(matrix, 0);
            }
        }
    }
}

// Places the node in the world; its place in the parent and in the object follows.
void MapNode::SetMatrix(const EmMatrix* matrix, int deferred) {
    const EmMatrix& current = m_matrix;
    int equal = sub_140312040(&current, matrix, 1.0f / 8388608.0f);
    m_matrix = *matrix;
    if (equal) return;
    MapNode* parent = m_parent;
    if (parent) {
        m_to_parent = MultiplyRows(*matrix, Invert(parent->m_matrix));
        m_local = Multiply(m_to_parent, parent->m_local);
    } else {
        m_to_parent = MultiplyRows(*matrix, Invert(m_object->m_matrix));
        m_local = m_to_parent;
    }
    MapTransform transform;
    SetTransform(&transform, current);
    if (deferred) {
        if (m_body.IsValid()) sub_140308c20(m_physics, m_body, transform.v);
        if (m_break_body.IsValid()) sub_140308c20(m_physics, m_break_body, transform.v);
    } else {
        if (m_body.IsValid()) sub_140c9c4f0(m_physics, m_body, transform.v, 0);
        if (m_break_body.IsValid()) sub_140c9c4f0(m_physics, m_break_body, transform.v, 0);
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
