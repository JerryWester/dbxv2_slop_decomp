#include "Eva/EmParticleNodeMath.h"

// State of the particle nodes that start other nodes, the types 0x100 to 0x104.
// GUESS: every name in this file.
namespace XG {
namespace Eva {

void QuatToMatrix(EmMatrix* out, const EmQuat* rotation);
// The rotation that turns from into to. sub_1800460a0
void QuatFromTo(EmQuat* out, const EmVector* from, const EmVector* to);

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

}  // namespace Eva
}  // namespace XG
