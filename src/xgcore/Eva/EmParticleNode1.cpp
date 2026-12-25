#include "Eva/EmDrawImpl.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmModel.h"
#include "Eva/EmParticleDraw.h"
#include "Eva/EmParticleNodeMath.h"

// The particle nodes that start other nodes, the types 0x100 to 0x104, and their
// emitters. Each type is a shape: a cone, a sphere, the outline of a circle or a
// rectangle, the area of one, a model.
// GUESS: every name in this file.
namespace XG {
namespace Eva {

void QuatToMatrix(EmMatrix* out, const EmQuat* rotation);
// The rotation that turns from into to. sub_1800460a0
void QuatFromTo(EmQuat* out, const EmVector* from, const EmVector* to);

namespace {

const float kTurn = 3.14159265f * 2.0f;

// The shapes of the types 0x102 and 0x103.
enum { SHAPE_CIRCLE = 0, SHAPE_RECTANGLE = 1 };

// Vertices that have a normal behind the position.
enum { FORMAT_PNC = 0x43, FORMAT_PNCT = 0x47 };

inline void setBlendState(EmGeDeviceContext& context, unsigned int index, unsigned int blend) {
    unsigned long long* cmd = context.m_device.m_command_list->Allocate(3, 8);
    cmd[0] = 0x1c0003;
    cmd[1] = index;
    cmd[2] = blend;
    context.m_blend[index].value = blend;
}

inline void disableAlphaTest(EmGeDeviceContext& context) {
    GE::Vector4 reference = {0.0f, 0.0f, 0.0f, 0.0f};
    unsigned long long* cmd = context.m_device.m_command_list->Allocate(6, 16);
    cmd[0] = 0x330006;
    cmd[1] = 15;
    memcpy(&cmd[4], &reference, sizeof(reference));
    context.m_alpha_test_enable = 0;
}

inline void setZBufferState(EmGeDeviceContext& context, int enable, int write) {
    pushCommand(context.m_device, 0x10, enable);
    pushCommand(context.m_device, 0x11, write);
    context.m_zbuffer_enable = enable;
    context.m_zwrite_enable = write;
}

// EmDrawUtil::SetShader, SetVertexDeclaration and ApplyMatrix for lines in the
// world, inlined here by LTCG.
#define BEGIN_LINES(context)                                                                                 \
    {                                                                                                        \
        EmDrawContext* target = (context);                                                                   \
        target->m_shader_context.ApplyFixProjXEnable();                                                      \
        EmTechniqueContainer::GetInstance()->m_techniques[50]->ApplyTechnique(target);                       \
        ParticleDraw::applyVertexDeclaration(context, 1);                                                    \
        EmShaderContext* shader = &(context)->m_shader_context;                                              \
        EmMatrix world = shader->m_world;                                                                    \
        ParticleDraw::setWorldMatrix(shader, world);                                                         \
        ParticleDraw::applyMatrixWVP(shader);                                                                \
        ParticleDraw::setWorldMatrix(shader, world);                                                         \
    }

// From the space of a node to the one of an instance.
inline EmVector transform(const EmVector& v, const EmParticleInstance& instance) {
    EmVector r;
    r.v = _mm_add_ps(rotate(v, instance.m_matrix).v, instance.m_position.v);
    r.w = 1.0f;
    return r;
}

inline void normalize(EmVector* v) {
    float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length != 0.0f) v->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v->v);
}

inline float atLeast(float value, float least) { return value > least ? value : least; }

}  // namespace

void EmParticleRandom::GetVector(EmVector* out, const EMP_FLOAT4* range) const {
    out->Set(GetFlt() * range->x, GetFlt() * range->y, GetFlt() * range->z, 0.0f);
}

void EmParticleRandom::GetDirection(EmVector* out) const {
    out->Set(GetFlt() - 0.5f, GetFlt() - 0.5f, GetFlt() - 0.5f, 0.0f);
    normalize(out);
}

void EmParticleRandom::GetDirection(EmVector* out, float angle) const {
    float least = cosf(angle);
    float y = GetFlt() * (1.0f - least) + least;
    float radius = sqrtf(1.0f - y * y);
    float turn = GetFlt() * kTurn;
    float x = cosf(turn) * radius;
    float z = sinf(turn) * radius;
    out->Set(x, y, z, 0.0f);
    normalize(out);
}

void EvaluateAnimation(float* values, const EMP_ANIMATION* data, EmParticleFixed time) {
    if (!data) return;
    for (int i = 0; i < data->track_count; ++i) {
        const EMP_TRACK* track = data->GetTrack(i);
        EmParticleFixed now = time;
        if (track->flags & EMP_TRACK::FLAG_LOOP) {
            unsigned short last = track->duration > 1 ? track->duration - 1 : 1;
            if (now.bits > static_cast<short>(last) << 16) {
                short turns = now.ToShort() / last;
                now.bits -= static_cast<short>(turns * static_cast<short>(last)) << 16;
            }
        }
        const short* keys = track->GetKeys();
        unsigned short frame = now.ToShort();
        int index = track->GetKey(frame);
        int next = track->GetNextKey(index);
        EmParticleFixed start = EmParticleFixed::FromInt(keys[index]);
        EmParticleFixed end = EmParticleFixed::FromInt(keys[next]);
        const float* key_values = track->GetValues();
        int component = track->component;
        switch (track->interpolation & EMP_TRACK::INTERPOLATION_MASK) {
        case EMP_TRACK::INTERPOLATION_NONE:
            values[track->parameter * 4 + component] = key_values[index];
            break;
        case EMP_TRACK::INTERPOLATION_10:
        case EMP_TRACK::INTERPOLATION_20: {
            end -= start;
            float part;
            if (end.bits != 0) {
                now -= start;
                part = now.ToFloat() / end.ToFloat();
            } else {
                part = 0.0f;
            }
            values[track->parameter * 4 + component] = (1.0f - part) * key_values[index] + part * key_values[next];
            break;
        }
        }
    }
}

__forceinline void EmParticleNode1::setMatrixAlongVelocity() {
    EmVector direction = m_velocity;
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length != 0.0f) multiply(&direction, 1.0f / length);
    EmQuat rotation;
    QuatFromTo(&rotation, &EmMathConst::vY, &direction);
    QuatToMatrix(&m_matrix, &rotation);
}

int EmParticleNode1::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    if (data->interval <= 0) {
        // The first one starts at once.
        m_emit_time -= m_data->amount + context->random.GetInt(data->amount_random);
        m_emit_time += 1.0f;
    }
    m_local_position.Set(data->position.x, data->position.y, data->position.z, 1.0f);
    context->random.GetVector(&m_offsets.position, &data->position_range);
    m_position = vadd(m_offsets.position, vadd(context->unk30, m_local_position));
    m_position.w = 1.0f;
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_ALONG_VELOCITY) {
        setMatrixAlongVelocity();
    } else {
        m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
        context->random.GetVector(&m_offsets.rotation, &data->rotation_range);
        setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    }
    m_emit.x = data->emit[0].value;
    m_offsets.size.x = data->emit[0].range;
    m_emit.y = data->emit[1].value;
    m_offsets.size.y = data->emit[1].range;
    return 1;
}

void EmParticleNode1::Update(const EmParticleUpdateContext* context) {
    if (!Advance(context)) return;
    EmVector previous = m_local_position;
    Animate(&m_local_position.x, context);
    move(&m_position, vadd(vsub(m_local_position, previous), scale(m_velocity, context->step)));
    m_position.w = 1.0f;
    for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it) {
        EmVector step(context->step, context->step, context->step, context->step);
        move(&it->m_position, vmul(step, it->m_velocity));
        it->m_position.w = 1.0f;
    }
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_ALONG_VELOCITY) {
        setMatrixAlongVelocity();
    } else {
        setRotation(&m_matrix, m_rotation, m_offsets.rotation);
    }
}

void EmParticleNode1::vf04(const EmParticleUpdateContext* context) {
    if (!Advance(context)) return;
    EmVector previous = m_local_position;
    Animate(&m_local_position.x, context);
    move(&m_position, vadd(vsub(m_local_position, previous), scale(m_velocity, context->step)));
    m_position.w = 1.0f;
}

// Back to the first values. The random parts of position and rotation stay.
void EmParticleNode1::Reset(const EmParticleUpdateContext* context) {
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
    m_rotation.Set(data->rotation.x, data->rotation.y, data->rotation.z, 1.0f);
    m_emit.x = data->emit[0].value;
    m_offsets.size.x = data->emit[0].range;
    m_emit.y = data->emit[1].value;
    m_offsets.size.y = data->emit[1].range;
    Update(context);
}

int EmParticleNodeEmitter::Initialize(EmParticleEmitterContext* context, unsigned int* samplers_index) {
    if (!EmParticleEmitter::Initialize(context, samplers_index)) return 0;
    {
        EmParticleEmitterContext child(*context);
        child.flags |= EmParticleEmitterContext::FLAG_CHILD;
        EmParticleNodeIterator children(m_data);
        while (const EMP_NODE* node = children.EmParticleNodeIterator::Next()) {
            child.node = node;
            EmParticleEmitter* emitter = m_pools->CreateEmitter(&child, samplers_index);
            if (!emitter) return 0;
            m_children.PushBack(emitter);
        }
    }
    if (!(context->flags & EmParticleEmitterContext::FLAG_CHILD)) {
        EmParticleCreateContext first(*context);
        first.unk58 = m_unk38.bits;
        if (!CreateNode(&first, nullptr)) return 0;
        m_nodes.First()->m_instances.First()->m_unk80 = context->particle;
    }
    return 1;
}

int EmParticleNodeEmitter::CreateNode(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!m_pools) return 0;
    EmParticleNode* node = m_pools->CreateNode(context, source);
    if (!node) return 0;
    m_nodes.PushBack(node);
    m_flags |= FLAG_UNK10;
    if (node->m_state == EmParticleNode::STATE_RUNNING) Emit(node, context);
    return 1;
}

void EmParticleNodeEmitter::Update(const EmParticleUpdateContext* context) {
    if (m_flags & FLAG_STOPPED) {
        for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last();) {
            EmParticleNode* node = *it;
            it = m_nodes.Erase(it);
            m_pools->DeleteNode(node);
        }
    }
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_POSITION_ONLY) {
        for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) it->vf04(context);
    } else {
        for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) it->Update(context);
    }
    EmParticleEmitter::Update(context);
    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last();) {
        EmParticleNode* node = *it;
        switch (node->m_state) {
        case EmParticleNode::STATE_WAITING:
            ++it;
            break;
        case EmParticleNode::STATE_RUNNING:
            if (!Emit(node, context)) Stop();
            ++it;
            break;
        case EmParticleNode::STATE_FINISHED:
            EmitLast(node, context);
            it = m_nodes.Erase(it);
            m_pools->DeleteNode(node);
            break;
        }
    }
}

void EmParticleNodeEmitter::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    if (config->m_flags & 4 && IsVisible()) {
        unsigned int shown = 0;
        switch (m_data->flags) {
        case 0x100: shown = config->m_data[0] & 2; break;
        case 0x101: shown = config->m_data[0] & 4; break;
        case 0x102: shown = config->m_data[0] & 8; break;
        case 0x103: shown = config->m_data[0] & 0x10; break;
        case 0x104: shown = config->m_data[0] & 0x20; break;
        }
        if (shown) {
            EmGeDeviceContext& device = context->context->m_ge_device_context;
            setBlendState(device, 0, 0x1220122);
            setBlendState(device, 1, 0x1220122);
            disableAlphaTest(device);
            setZBufferState(device, 0, 0);
            for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
                if (it->m_state == EmParticleNode::STATE_RUNNING) it->DebugDraw(context, config);
            }
        }
    }
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        it->DebugDraw(context, config);
    }
}

int EmParticleNodeEmitter::Emit(EmParticleNode* node, const EmParticleUpdateContext* context) {
    int count = node->Emit(context);
    if (!count) return 1;
    EmParticleCreateContext create;
    static_cast<EmParticleUpdateContext&>(create) = *context;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        create.node = it->m_data;
        if (node->m_time < it->m_unk38) continue;
        unsigned int limit = create.node->max_nodes > 0 ? create.node->max_nodes : 0xffff;
        if (limit <= static_cast<unsigned int>(it->m_nodes.m_count)) continue;
        unsigned int amount = static_cast<unsigned int>(count) < limit - it->m_nodes.m_count
                                  ? count : limit - it->m_nodes.m_count;
        for (unsigned int i = 0; i < amount; ++i) {
            node->Place(&create);
            if (!it->CreateNode(&create, node)) return 0;
        }
    }
    return 1;
}

void EmParticleNodeEmitter::EmitLast(EmParticleNode* node, const EmParticleUpdateContext* context) {
    unsigned short count = m_data->amount + context->random.GetInt(m_data->amount_random);
    if (!count) return;
    EmParticleCreateContext create;
    static_cast<EmParticleUpdateContext&>(create) = *context;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (it->m_flags & FLAG_UNK10 && node->m_time.bits > it->m_unk38.bits) continue;
        unsigned short limit = 0xffff;
        if (it->m_data->max_nodes > 0) limit = it->m_data->max_nodes;
        create.node = it->m_data;
        int wait = it->m_unk38.bits - node->m_time.bits;
        create.unk58 = wait < 0 ? 0 : wait;
        unsigned short amount = count < limit ? count : limit;
        for (int i = 0; i < amount; ++i) {
            node->Place(&create);
            it->CreateNode(&create, node);
        }
    }
}

int EmParticleNode1Of<0x100>::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode1::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_emit.z = data->emit[2].value;
    m_offsets.size.z = context->random.GetFlt() * data->emit[2].range;
    return 1;
}

void EmParticleNode1Of<0x100>::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    m_emit.z = data->emit[2].value;
    m_offsets.size.z = context->random.GetFlt() * data->emit[2].range;
    EmParticleNode1::Reset(context);
}

void EmParticleNode1Of<0x100>::Place(EmParticleCreateContext* out) {
    EmVector direction;
    out->random.GetDirection(&direction, (m_offsets.size.z + m_emit.z) * kRadians);
    EmVector along = rotate(direction, m_matrix);
    EmVector offset = scale(along, out->random.GetFlt() * m_offsets.size.x + m_emit.x);
    EmVector velocity = scale(along, out->random.GetFlt() * m_offsets.size.y + m_emit.y);
    out->unk30 = vadd(m_position, offset);
    out->unk40 = velocity;
}

void EmParticleNode1Of<0x100>::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    BEGIN_LINES(context->context)
    unsigned int color = config->m_data[2];
    EmVector direction = vmul(splat(1.0f), m_matrix.Row(1));
    float angle = 1.0f;
    if (m_emit.z >= 1.0f) angle = m_emit.z < 179.0f ? m_emit.z : 179.0f;
    float tangent = tanf(angle * kRadians);
    for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it) {
        float size = it->m_unk80->m_scale;
        float length = atLeast(m_emit.x, 0.1f) * size;
        if (tangent < 0.0f) length = -length;
        EmVector center = transform(scale(m_position, size), **it);
        EmVector along = scale(rotate(direction, it->m_matrix), length);
        along.w = 1.0f;
        EmDrawUtil::DrawConeBase(context->context, center, along, 0.0f, length * tangent, color);
    }
}

void EmParticleNode1Of<0x101>::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    BEGIN_LINES(context->context)
    for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it) {
        float size = it->m_unk80->m_scale;
        EmVector center = transform(scale(m_position, size), **it);
        EmDrawUtil::DrawSphereBase(context->context, center, atLeast(m_emit.x, 0.1f) * size, config->m_data[3], 16);
    }
}

void EmParticleNode1Of<0x101>::Place(EmParticleCreateContext* out) {
    EmVector direction;
    out->random.GetDirection(&direction);
    EmVector offset = scale(direction, out->random.GetFlt() * m_offsets.size.x + m_emit.x);
    EmVector velocity = scale(direction, out->random.GetFlt() * m_offsets.size.y + m_emit.y);
    out->unk30 = vadd(m_position, offset);
    out->unk40 = velocity;
}

int EmParticleNode102::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode1::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_emit.z = data->emit[2].value;
    m_offsets.size.z = data->emit[2].range;
    m_shape.x = data->emit[3].value;
    m_offsets.color.r = context->random.GetFlt() * data->emit[3].range;
    m_shape.y = data->emit[4].value;
    m_offsets.color.g = context->random.GetFlt() * data->emit[4].range;
    m_unk1c0 = 0.0f;
    return 1;
}

void EmParticleNode102::Place(EmParticleCreateContext* out) {
    EmVector point;
    switch (m_data->emit_shape) {
    case SHAPE_CIRCLE: placeOnCircle(&point, out); break;
    case SHAPE_RECTANGLE: placeOnRectangle(&point, out); break;
    }
    // Away from the middle, turned from y by the angle.
    EmVector up = EmMathConst::vY;
    EmVector axis = cross(up, point);
    float length = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (length != 0.0f) axis = scale(axis, 1.0f / length);
    float angle = (out->random.GetFlt() * m_offsets.size.z + m_emit.z) * kRadians * 0.5f;
    float sine = sinf(angle);
    EmQuat turn;
    turn.v = _mm_setr_ps(axis.x * sine, axis.y * sine, axis.z * sine, cosf(angle));
    EmMatrix rotation;
    QuatToMatrix(&rotation, &turn);
    EmVector direction = rotate(rotate(up, rotation), m_matrix);
    point = rotate(point, m_matrix);
    point = vadd(point, scale(direction, out->random.GetFlt() * m_offsets.size.x + m_emit.x));
    direction = scale(direction, out->random.GetFlt() * m_offsets.size.y + m_emit.y);
    out->unk30 = vadd(point, m_position);
    out->unk40 = direction;
}

// The shape where the nodes are after one frame. GUESS.
#define DRAW_SHAPE(context, color)                                                                           \
    switch (m_data->emit_shape) {                                                                            \
    case SHAPE_CIRCLE:                                                                                       \
        for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it) {\
            const EmMatrix matrix = EmMatrix(m_matrix) *= it->m_matrix;                                      \
            float size = it->m_unk80->m_scale;                                                               \
            float angle = m_emit.z * kRadians;                                                               \
            float radius = atLeast(sinf(angle) * m_emit.x + (m_shape.x + m_offsets.color.r), 0.01f) * size;  \
            float height = cosf(angle) * m_emit.x * size;                                                    \
            EmVector axis_a = rotate(EmVector(radius, 0.0f, 0.0f, 0.0f), matrix);                            \
            EmVector axis_b = rotate(EmVector(0.0f, 0.0f, radius, 0.0f), matrix);                            \
            EmVector offset = rotate(EmVector(0.0f, height, 0.0f, 0.0f), matrix);                            \
            EmVector center = transform(scale(m_position, size), **it);                                      \
            center = vadd(center, offset);                                                                   \
            EmDrawUtil::DrawRingBase((context)->context, center, axis_a, axis_b, color, 16);                 \
        }                                                                                                    \
        break;                                                                                               \
    case SHAPE_RECTANGLE:                                                                                    \
        for (EmList<EmParticleInstance>::Iterator it = m_instances.First(); it != m_instances.Last(); ++it) {\
            const EmMatrix matrix = EmMatrix(m_matrix) *= it->m_matrix;                                      \
            float size = it->m_unk80->m_scale;                                                               \
            float angle = m_emit.z * kRadians;                                                               \
            float wider = sinf(angle) * m_emit.x;                                                            \
            float width = atLeast(m_shape.x + m_offsets.color.r + wider, 0.01f) * size;                      \
            float depth = atLeast(m_shape.y + m_offsets.color.g + wider, 0.01f) * size;                      \
            float height = cosf(angle) * m_emit.x * size;                                                    \
            EmVector axis_a = rotate(EmVector(width, 0.0f, 0.0f, 0.0f), matrix);                             \
            EmVector axis_b = rotate(EmVector(0.0f, 0.0f, depth, 0.0f), matrix);                             \
            EmVector offset = rotate(EmVector(0.0f, height, 0.0f, 0.0f), matrix);                            \
            EmVector center = transform(scale(m_position, size), **it);                                      \
            center = vadd(center, offset);                                                                   \
            EmDrawUtil::DrawPlaneGridBase((context)->context, axis_a, axis_b, center, 2, 2, color);          \
        }                                                                                                    \
        break;                                                                                               \
    }

void EmParticleNode102::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    BEGIN_LINES(context->context)
    unsigned int color = config->m_data[4];
    DRAW_SHAPE(context, color)
}

void EmParticleNode102::placeOnCircle(EmVector* out, const EmParticleCreateContext* context) {
    float angle = context->random.GetFlt() * kTurn;
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_OUTLINE) {
        advance();
        angle = m_unk1c0 * kTurn;
    }
    float radius = m_shape.x + m_offsets.color.r;
    out->Set(sinf(angle) * radius, 0.0f, -(cosf(angle) * radius), 1.0f);
}

void EmParticleNode102::placeOnRectangle(EmVector* out, const EmParticleCreateContext* context) {
    float width = m_shape.x + m_offsets.color.r;
    float height = m_shape.y + m_offsets.color.g;
    float x;
    float z;
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_OUTLINE) {
        advance();
        float part = m_unk1c0;
        float width4 = width * 4.0f;
        float outline = width4 + height * 4.0f;
        float inverse = 1.0f / outline;
        float distance = part * outline;
        x = part < (width * 2.0f + height) * inverse ? distance : width4 - distance + height * 2.0f;
        x = x < 0.0f ? 0.0f : (width * 2.0f < x ? width * 2.0f : x);
        x -= width;
        z = part < inverse * width + 0.5f ? distance - width * 2.0f : outline - distance;
        z = z < 0.0f ? 0.0f : (height * 2.0f < z ? height * 2.0f : z);
        z -= height;
    } else {
        int random = context->random.source->GetInt();
        float side = random < 0 ? -1.0f : 1.0f;
        if (random & 1) {
            x = side * width;
            z = context->random.GetFlt() * (height * 2.0f) - height;
        } else {
            x = context->random.GetFlt() * (width * 2.0f) - width;
            z = side * height;
        }
    }
    out->Set(x, 0.0f, z, 1.0f);
}

void EmParticleNode102::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    m_emit.z = data->emit[2].value;
    m_offsets.size.z = data->emit[2].range;
    m_shape.x = data->emit[3].value;
    m_shape.y = data->emit[4].value;
    EmParticleNode1::Reset(context);
}

int EmParticleNode1Of<0x103>::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode1::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    m_emit.z = data->emit[2].value;
    m_offsets.size.z = data->emit[2].range;
    m_shape.x = data->emit[3].value;
    m_offsets.color.r = context->random.GetFlt() * data->emit[3].range;
    m_shape.y = data->emit[4].value;
    m_offsets.color.g = context->random.GetFlt() * data->emit[4].range;
    return 1;
}

void EmParticleNode1Of<0x103>::Place(EmParticleCreateContext* out) {
    EmVector point = EmMathConst::vW;
    switch (m_data->emit_shape) {
    case SHAPE_CIRCLE: {
        float radius = (m_shape.x + m_offsets.color.r) * out->random.GetFlt();
        float angle = out->random.GetFlt() * kTurn;
        point.Set(sinf(angle) * radius, 0.0f, cosf(angle) * radius, 1.0f);
        break;
    }
    case SHAPE_RECTANGLE: {
        float width = m_shape.x + m_offsets.color.r;
        float height = m_shape.y + m_offsets.color.g;
        float x = out->random.GetFlt() * (width * 2.0f) - width;
        float z = out->random.GetFlt() * (height * 2.0f) - height;
        point.Set(x, 0.0f, z, 1.0f);
        break;
    }
    }
    // Away from the middle, turned from y by the angle.
    EmVector up = EmMathConst::vY;
    EmVector axis = cross(up, point);
    float length = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (length != 0.0f) axis = scale(axis, 1.0f / length);
    float angle = (out->random.GetFlt() * m_offsets.size.z + m_emit.z) * kRadians * 0.5f;
    float sine = sinf(angle);
    EmQuat turn;
    turn.v = _mm_setr_ps(axis.x * sine, axis.y * sine, axis.z * sine, cosf(angle));
    EmMatrix rotation;
    QuatToMatrix(&rotation, &turn);
    EmVector direction = rotate(rotate(up, rotation), m_matrix);
    point = rotate(point, m_matrix);
    point = vadd(point, scale(direction, out->random.GetFlt() * m_offsets.size.x + m_emit.x));
    direction = scale(direction, out->random.GetFlt() * m_offsets.size.y + m_emit.y);
    out->unk30 = vadd(point, m_position);
    out->unk40 = direction;
}

void EmParticleNode1Of<0x103>::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    BEGIN_LINES(context->context)
    unsigned int color = config->m_data[5];
    DRAW_SHAPE(context, color)
}

void EmParticleNode1Of<0x103>::Reset(const EmParticleUpdateContext* context) {
    const EMP_NODE* data = m_data;
    m_emit.z = data->emit[2].value;
    m_offsets.size.z = data->emit[2].range;
    m_shape.x = data->emit[3].value;
    m_offsets.color.r = context->random.GetFlt() * data->emit[3].range;
    m_shape.y = data->emit[4].value;
    m_offsets.color.g = context->random.GetFlt() * data->emit[4].range;
    EmParticleNode1::Reset(context);
}

int EmParticleNode1Of<0x104>::Initialize(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!EmParticleNode1::Initialize(context, source)) return 0;
    const EMP_NODE* data = m_data;
    if (!data->GetEmitModel()) return 0;
    m_shape.x = data->emit[2].value;
    m_offsets.color.r = context->random.GetFlt() * data->emit[2].range;
    return 1;
}

void EmParticleNode1Of<0x104>::Place(EmParticleCreateContext* out) {
    const EMP_NODE* data = m_data;
    const EMG_HEADER* model = data->GetEmitModel();
    const EMG_MESH_GROUP* group = model->GetMeshGroup(out->random.GetIndex(model->mesh_group_count));
    EmVector position = EmMathConst::vW;
    EmVector normal = EmMathConst::vY;
    unsigned short index = out->random.GetIndex(group->vertex_count);
    switch (group->vertex_format) {
    case FORMAT_PNC:
    case FORMAT_PNCT: {
        const float* vertex = reinterpret_cast<const float*>(reinterpret_cast<const char*>(group) +
                                                             index * group->vertex_size + group->vertex_offset);
        position.Set(vertex[0], vertex[1], vertex[2], 1.0f);
        normal.Set(vertex[3], vertex[4], vertex[5], 0.0f);
        break;
    }
    }
    position = scale(position, m_shape.x + m_offsets.color.r);
    position = rotate(position, m_matrix);
    normal = rotate(normal, m_matrix);
    position = vadd(position, scale(normal, out->random.GetFlt() * m_offsets.size.x + m_emit.x));
    normal = scale(normal, out->random.GetFlt() * m_offsets.size.y + m_emit.y);
    if (data->node_flags & EMP_NODE::NODE_FLAG_INWARD) normal = -normal;
    out->unk30 = vadd(position, m_position);
    out->unk40 = normal;
}

void EmParticleNode1Of<0x104>::Reset(const EmParticleUpdateContext* context) {
    m_shape.x = m_data->emit[2].value;
    EmParticleNode1::Reset(context);
}

}  // namespace Eva
}  // namespace XG
