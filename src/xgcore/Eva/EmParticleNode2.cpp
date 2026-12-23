#include "Eva/EmParticleEngine.h"
#include "Eva/EmTrace.h"
#include <math.h>

// State of the particle nodes with a texture, the types 0x200 to 0x205. Drawing
// them (slots 10 to 15) and the type 0x203 are not here. GUESS: every name in
// this file.
namespace XG {
namespace Eva {

void Normalize3(EmVector* v);  // sub_18000fab0
void MatrixRotationAxis(EmMatrix* out, const EmVector* axis, float s, float c);

namespace {

const float kRadians = 3.14159265f / 180.0f;
const float kTurn = 3.14159265f * 2.0f;

// With loads and stores of their own; the operators of EmMath.h give another order.
inline EmVector vadd(const EmVector& a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}
inline EmVector vsub(const EmVector& a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_sub_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}
inline EmVector vmul(const EmVector& a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_load_ps(&a.x), _mm_load_ps(&b.x)));
    return r;
}
inline EmVector scale(const EmVector& v, float factor) {
    return vmul(v, EmVector(factor, factor, factor, factor));
}
inline void move(EmVector* v, const EmVector& offset) {
    _mm_store_ps(&v->x, _mm_add_ps(_mm_load_ps(&v->x), _mm_load_ps(&offset.x)));
}

inline float notNegative(float value) { return value > 0.0f ? value : 0.0f; }

inline void setColor(EmColor* out, float r, float g, float b, float a) {
    out->r = notNegative(r);
    out->g = notNegative(g);
    out->b = notNegative(b);
    out->a = notNegative(a);
}
inline void setColor(EmColor* out, const EMP_FLOAT4& color) { setColor(out, color.x, color.y, color.z, color.w); }

__forceinline void setRotation(EmMatrix* out, const EmVector& rotation, const EmVector& offset) {
    EmVector degrees = rotation + offset;
    EmVector radians = vmul(EmVector(kRadians, kRadians, kRadians, kRadians), degrees);
    MatrixFromEuler(out, radians.x, radians.y, radians.z);
}

__forceinline void turn(EmMatrix* matrix, const EmVector* axis, float angle) {
    float radians = angle * kRadians;
    EmMatrix rotation;
    MatrixRotationAxis(&rotation, axis, sinf(radians), cosf(radians));
    *matrix = EmMatrix(rotation) *= *matrix;
}

inline bool operator!=(const EmVector& a, const EmVector& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

}  // namespace

unsigned int EmParticleNode::AddInstance(EmParticleInstance* instance) {
    unsigned int index = m_instances.m_count;
    if (instance) m_instances.PushBack(instance);
    return index;
}

unsigned int EmParticleNode2::GetVertexCount() const { return 6; }

void EmParticleRandom::GetColor(EmColor* out, const EMP_FLOAT4* range) const {
    setColor(out, GetFlt() * range->x, GetFlt() * range->y, GetFlt() * range->z, GetFlt() * range->w);
}

int EmParticleNode2::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_local_position.Set(data->position.x, data->position.y, data->position.z, 1.0f);
    context->random.GetVector(&m_offsets.position, &data->position_range);
    m_position = vadd(m_offsets.position, vadd(context->unk30, m_local_position));
    m_position.w = 1.0f;
    m_size.x = data->size_x;
    if (data->node_flags & EMP_NODE::NODE_FLAG_SIZES) {
        m_size.y = data->size_y;
        m_size.z = data->size_z;
    } else {
        m_size.y = m_size.x;
        m_size.z = m_size.x;
    }
    m_offsets.size.x = data->unkbc;
    if (data->node_flags & EMP_NODE::NODE_FLAG_SIZE_RANGES) {
        m_offsets.size.y = data->size_y_range;
        m_offsets.size.z = data->unkc4;
    } else {
        m_offsets.size.y = m_offsets.size.x;
        m_offsets.size.z = m_offsets.size.x;
    }
    EmVector amount;
    switch (data->node_flags & EMP_NODE::NODE_FLAG_SAME_MASK) {
    case EMP_NODE::NODE_FLAG_SAME_X | EMP_NODE::NODE_FLAG_SAME_Y | EMP_NODE::NODE_FLAG_SAME_Z:
        amount.z = amount.x = amount.y = context->random.GetFlt();
        break;
    case EMP_NODE::NODE_FLAG_SAME_Y | EMP_NODE::NODE_FLAG_SAME_Z:
        amount.y = amount.z = context->random.GetFlt();
        amount.x = context->random.GetFlt();
        break;
    case EMP_NODE::NODE_FLAG_SAME_X | EMP_NODE::NODE_FLAG_SAME_Z:
        amount.y = amount.x = context->random.GetFlt();
        amount.z = context->random.GetFlt();
        break;
    case EMP_NODE::NODE_FLAG_SAME_X | EMP_NODE::NODE_FLAG_SAME_Y:
        amount.x = amount.z = context->random.GetFlt();
        amount.y = context->random.GetFlt();
        break;
    case 0:
        amount.x = context->random.GetFlt();
        amount.y = context->random.GetFlt();
        amount.z = context->random.GetFlt();
        break;
    }
    m_offsets.size.v = _mm_mul_ps(m_offsets.size.v, amount.v);
    setColor(&m_color, data->color);
    m_color2 = m_color;
    context->random.GetColor(&m_offsets.color, &data->color_range);
    m_offsets.color2 = m_offsets.color;
    if (data->node_flags & EMP_NODE::NODE_FLAG_COLOR2) setColor(&m_color2, data->color2);
    return 1;
}

// The values at the time of the node.
__forceinline void EmParticleNode2::animate(const EmParticleUpdateContext* context) {
    EmParticleFixed time = m_time * m_life_step * EmParticleFixed::FromInt(100);
    for (EmList<EmParticleAnimation>::Iterator it = m_animations.First(); it != m_animations.Last(); ++it) {
        EvaluateAnimation(it->m_values[0], it->m_data, time);
        it->Apply(this, context);
    }
    EvaluateAnimation(&m_local_position.x, &m_data->animation, time);
}

void EmParticleNode2::Update(const EmParticleUpdateContext* context) {
    if (!Advance(context)) return;
    EmVector previous = m_local_position;
    animate(context);
    if (!(m_data->node_flags & EMP_NODE::NODE_FLAG_SIZES)) m_size.y = m_size.z = m_size.x;
    if (!(m_data->node_flags & EMP_NODE::NODE_FLAG_COLOR2)) m_color2 = m_color;
    EmVector offset = vadd(vsub(m_local_position, previous), scale(m_velocity, context->step));
    move(&m_position, offset);
    m_position.w = 1.0f;
    for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it) {
        EmVector step(context->step, context->step, context->step, context->step);
        move(&it->m_position, vmul(step, it->m_velocity));
        it->m_position.w = 1.0f;
    }
    UpdateTextures(context);
}

void EmParticleNode2::vf04(const EmParticleUpdateContext* context) {
    if (!Advance(context)) return;
    EmVector previous = m_local_position;
    animate(context);
    m_size.y = m_size.z = m_size.x;
    m_color2 = m_color;
    EmVector offset = vadd(vsub(m_local_position, previous), scale(m_velocity, context->step));
    move(&m_position, offset);
    m_position.w = 1.0f;
    UpdateTextures(context);
}

// Back to the first values. The random parts stay.
void EmParticleNode2::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    for (unsigned short i = 0; i < data->animation.track_count; ++i) {
        if (data->animation.GetTrack(i)->parameter == 0) {
            EmVector previous = m_local_position;
            m_local_position.Set(data->position.x, data->position.y, data->position.z, 1.0f);
            move(&m_position, vsub(m_local_position, previous));
            m_position.w = 1.0f;
            break;
        }
    }
    m_size.x = m_size.y = m_size.z = data->size_x;
    if (data->node_flags & EMP_NODE::NODE_FLAG_SIZES) {
        m_size.y = data->size_y;
        m_size.z = data->size_z;
    }
    setColor(&m_color, data->color);
    m_color2 = m_color;
    if (data->node_flags & EMP_NODE::NODE_FLAG_COLOR2) setColor(&m_color2, data->color2);
    Update(context);
}

// The angle and its speed; the speed without its random part is in the node.
__forceinline void EmParticleSpin::Initialize(const EMP_NODE* data, const EmParticleRandom& random, EmVector* rotation) {
    angle = data->angle + random.GetFlt() * data->angle_range;
    rotation->w = data->angle_speed;
    speed_offset = random.GetFlt() * data->angle_speed_range;
    reverse = 0;
    if ((data->node_flags & EMP_NODE::NODE_FLAG_BOTH_WAYS) && (random.source->GetInt() & 1)) {
        angle = -angle;
        reverse = 1;
    }
}

__forceinline void EmParticleSpin::ResetSpeed(const EMP_NODE* data, const EmParticleRandom& random, EmVector* rotation) {
    rotation->w = data->angle_speed;
    speed_offset = random.GetFlt() * data->angle_speed_range;
    reverse = 0;
    if ((data->node_flags & EMP_NODE::NODE_FLAG_BOTH_WAYS) && (random.source->GetInt() & 1)) reverse = 1;
}

__forceinline void EmParticleSpin::Update(const EmParticleFixed& step, const EmVector& rotation) {
    angle += reverse ? step.ToFloat() * (-rotation.w - speed_offset) : step.ToFloat() * (speed_offset + rotation.w);
}

int EmParticleNode200::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode2::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_spin.Initialize(data, context->random, &m_rotation);
    float radians = m_spin.angle * kRadians;
    m_sine = sinf(radians);
    m_cosine = cosf(radians);
    m_unk1d4 = (data->node_flags & EMP_NODE::NODE_FLAG_24) != 0;
    return 1;
}

void EmParticleNode200::Update(const EmParticleUpdateContext* context) {
    EmParticleNode2::Update(context);
    if (m_state != STATE_RUNNING) return;
    m_spin.Update(context->speed, m_rotation);
    float radians = m_spin.angle * kRadians;
    m_sine = sinf(radians);
    m_cosine = cosf(radians);
}

void EmParticleNode200::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    m_spin.ResetSpeed(data, context->random, &m_rotation);
    m_unk1d4 = (data->node_flags & EMP_NODE::NODE_FLAG_24) != 0;
    EmParticleNode2::Reset(context);
}

namespace {

__forceinline void normalize(EmVector* v) {
    float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length != 0.0f) {
        EmVector factor(1.0f / length, 1.0f / length, 1.0f / length, 1.0f / length);
        _mm_store_ps(&v->x, _mm_mul_ps(_mm_load_ps(&factor.x), _mm_load_ps(&v->x)));
    }
}

__forceinline void setRandomAxis(EmVector* axis, const EmParticleRandom& random) {
    float z = random.GetFlt();
    float y = random.GetFlt();
    float x = random.GetFlt();
    axis->Set(x * kTurn, y * kTurn, z * kTurn, 0.0f);
}

}  // namespace

template <>
int EmParticleNodeAxis<0x202>::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode2::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
    context->random.GetVector(&m_offsets.rotation, &data->rotation_range);
    setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    m_spin.Initialize(data, context->random, &m_rotation);
    m_axis.Set(data->axis.x, data->axis.y, data->axis.z, 0.0f);
    if (data->node_flags & EMP_NODE::NODE_FLAG_RANDOM_AXIS) {
        setRandomAxis(&m_axis, context->random);
        normalize(&m_axis);
    }
    if (m_axis != EmMathConst::vZero) turn(&m_matrix, &m_axis, m_spin.angle);
    return 1;
}

template <>
int EmParticleNodeAxis<0x204>::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode2::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    if (!data->GetMesh()) return 0;
    m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
    context->random.GetVector(&m_offsets.rotation, &data->rotation_range);
    setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    m_spin.Initialize(data, context->random, &m_rotation);
    m_axis.Set(data->axis.x, data->axis.y, data->axis.z, 0.0f);
    if (data->node_flags & EMP_NODE::NODE_FLAG_RANDOM_AXIS) {
        setRandomAxis(&m_axis, context->random);
        Normalize3(&m_axis);
    }
    if (m_axis != EmMathConst::vZero) turn(&m_matrix, &m_axis, m_spin.angle);
    return 1;
}

template <int Type>
void EmParticleNodeAxis<Type>::Update(const EmParticleUpdateContext* context) {
    EmParticleNode2::Update(context);
    if (m_state != STATE_RUNNING) return;
    setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    m_spin.Update(context->speed, m_rotation);
    if (m_axis != EmMathConst::vZero) turn(&m_matrix, &m_axis, m_spin.angle);
}

template <int Type>
void EmParticleNodeAxis<Type>::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
    m_spin.ResetSpeed(data, context->random, &m_rotation);
    if (data->node_flags & EMP_NODE::NODE_FLAG_RANDOM_AXIS) {
        setRandomAxis(&m_axis, context->random);
        normalize(&m_axis);
    }
    EmParticleNode2::Reset(context);
}

template <>
unsigned int EmParticleNodeAxis<0x204>::GetVertexCount() const {
    unsigned int count = 0;
    const EMP_MESH* mesh = m_data->GetMesh();
    for (unsigned short i = 0; i < mesh->part_count; ++i) count += mesh->GetPart(i)->vertex_count;
    return count;
}

template void EmParticleNodeAxis<0x202>::Update(const EmParticleUpdateContext* context);
template void EmParticleNodeAxis<0x202>::Reset(const EmParticleUpdateContext* context);

int EmParticleNode205::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode2::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
    context->random.GetVector(&m_offsets.rotation, &data->rotation_range);
    setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    m_spin.Initialize(data, context->random, &m_rotation);
    turn(&m_matrix, &EmMathConst::vZ, m_spin.angle);
    return 1;
}

void EmParticleNode205::Update(const EmParticleUpdateContext* context) {
    EmParticleNode2::Update(context);
    if (m_state != STATE_RUNNING) return;
    setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    m_spin.Update(context->speed, m_rotation);
    turn(&m_matrix, &EmMathConst::vZ, m_spin.angle);
}

void EmParticleNode205::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
    m_spin.ResetSpeed(data, context->random, &m_rotation);
    EmParticleNode2::Reset(context);
}

unsigned int EmParticleNode205::GetVertexCount() const { return m_data->segment_count * 2 + 4; }

}  // namespace Eva
}  // namespace XG
