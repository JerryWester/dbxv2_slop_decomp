#include <string.h>
#include "Eva/EmDrawImpl.h"
#include "Eva/EmParticleEngine.h"

// The emitters of the particle nodes of type 0 and of the elements, the types 0x200
// to 0x205. The ones of the types 0x100 to 0x104 are in EmParticleNode1.cpp.
// GUESS: every name in this file.
namespace XG {
namespace Eva {

namespace {

// The same helpers as in EmParticleNode1.cpp.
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

// Tells whether the emitter may make one more node.
inline bool hasRoom(const EmParticleEmitter* emitter, const EMP_NODE* data) {
    const unsigned short limit = data->max_nodes > 0 ? data->max_nodes : 0xffff;
    return limit > static_cast<unsigned int>(emitter->m_nodes.m_count);
}

}  // namespace

int EmParticleNullEmitter::CreateNode(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!m_pools) return 0;
    EmParticleNode* node = m_pools->CreateNode(context, source);
    if (!node) return 0;
    m_nodes.PushBack(node);
    m_flags |= FLAG_UNK10;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (it->m_unk38.bits > 0) continue;
        const EMP_NODE* data = it->m_data;
        if (!hasRoom(*it, data)) continue;
        EmParticleCreateContext create(*context);
        create.node = data;
        create.unk30 = node->m_position;
        if (!(m_data->node_flags & EMP_NODE::NODE_FLAG_NO_PLACE)) node->Place(&create);
        if (!it->CreateNode(&create, node)) return 0;
    }
    return 1;
}

void EmParticleNullEmitter::Update(const EmParticleUpdateContext* context) {
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_LOOP && m_flags & FLAG_STOPPED) {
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
            Emit(node, context);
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

void EmParticleNullEmitter::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    unsigned int shown = 0;
    if (IsVisible()) shown = config->m_flags & 2;
    if (!shown) return;
    EmGeDeviceContext& device = context->context->m_ge_device_context;
    setBlendState(device, 0, 0x1220122);
    setBlendState(device, 1, 0x1220122);
    disableAlphaTest(device);
    setZBufferState(device, 0, 0);
    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
        if (it->m_state == EmParticleNode::STATE_RUNNING) it->DebugDraw(context, config);
    }
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        it->DebugDraw(context, config);
    }
}

int EmParticleNullEmitter::Emit(EmParticleNode* node, const EmParticleUpdateContext* context) {
    EmParticleCreateContext create;
    static_cast<EmParticleUpdateContext&>(create) = *context;
    EmParticleFixed before = node->m_time;
    before -= context->speed;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (before >= it->m_unk38 || node->m_time < it->m_unk38) continue;
        const EMP_NODE* data = it->m_data;
        if (!hasRoom(*it, data)) continue;
        create.unk30 = node->m_position;
        create.unk40 = node->m_velocity;
        create.node = data;
        if (!(m_data->node_flags & EMP_NODE::NODE_FLAG_NO_PLACE)) node->Place(&create);
        if (!it->CreateNode(&create, node)) return 0;
    }
    return 1;
}

void EmParticleNullEmitter::EmitLast(EmParticleNode* node, const EmParticleUpdateContext* context) {
    EmParticleCreateContext create;
    static_cast<EmParticleUpdateContext&>(create) = *context;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        if (node->m_time.bits > it->m_unk38.bits) continue;
        const EMP_NODE* data = it->m_data;
        if (!hasRoom(*it, data)) continue;
        create.unk30 = node->m_position;
        create.unk40 = node->m_velocity;
        create.node = data;
        create.unk58 = it->m_unk38.bits - node->m_time.bits;
        if (!(m_data->node_flags & EMP_NODE::NODE_FLAG_NO_PLACE)) node->Place(&create);
        it->CreateNode(&create, node);
    }
}

int EmParticleElementEmitter::CreateNode(EmParticleCreateContext* context, EmParticleNode* source) {
    if (!m_pools) return 0;
    EmParticleNode* node = m_pools->CreateNode(context, source);
    if (!node) return 0;
    m_nodes.PushBack(node);
    m_flags |= FLAG_UNK10;
    return 1;
}

void EmParticleElementEmitter::Update(const EmParticleUpdateContext* context) {
    if (m_data->node_flags & EMP_NODE::NODE_FLAG_LOOP && m_flags & FLAG_STOPPED) {
        for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last();) {
            EmParticleNode* node = *it;
            EmitLast(node, context);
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
        if (node->m_state == EmParticleNode::STATE_FINISHED) {
            EmitLast(node, context);
            it = m_nodes.Erase(it);
            m_pools->DeleteNode(node);
        } else {
            ++it;
        }
    }
}

void EmParticleElementEmitter::DebugDraw(EmParticleDrawContext* context, const ParticleDebugConfig* config) {
    if (IsDebugShown(context, config)) vf11(context);
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        it->DebugDraw(context, config);
    }
}

void EmParticleElementEmitter::EmitLast(EmParticleNode* node, const EmParticleUpdateContext* context) {
    EmParticleCreateContext create;
    static_cast<EmParticleUpdateContext&>(create) = *context;
    for (EmList<EmParticleEmitter>::Iterator it = m_children.First(); it != m_children.Last(); ++it) {
        const EMP_NODE* data = it->m_data;
        if (!hasRoom(*it, data)) continue;
        create.unk30 = node->m_position;
        create.unk40 = node->m_velocity;
        create.node = data;
        create.unk58 = it->m_unk38.bits;
        it->CreateNode(&create, node);
    }
}

unsigned int EmParticleElementEmitter::IsDebugShown(const EmParticleDrawContext*,
                                                    const ParticleDebugConfig* config) const {
    unsigned int shown = 0;
    if (IsVisible()) {
        switch (m_data->flags) {
        case 0x200: shown = config->m_data[0] & 0x100; break;
        case 0x201: shown = config->m_data[0] & 0x200; break;
        case 0x202: shown = config->m_data[0] & 0x400; break;
        case 0x203: shown = config->m_data[0] & 0x800; break;
        case 0x204: shown = config->m_data[0] & 0x1000; break;
        case 0x205: shown = config->m_data[0] & 0x2000; break;
        }
    }
    return shown;
}

int EmParticleElementEmitter::GetElementCount() {
    int count = 0;
    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
        if (it->m_state != EmParticleNode::STATE_RUNNING) continue;
        count += static_cast<EmParticleNode2*>(*it)->GetVertexCount();
    }
    return count;
}

}  // namespace Eva
}  // namespace XG
