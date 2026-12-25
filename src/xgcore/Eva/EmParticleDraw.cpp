// Draws the elements of particles as single triangles or as one strip, with the
// vertices in the command buffer (Eva/EmParticleEngine.h).
#include "Eva/EmDrawContext.h"
#include "Eva/EmParticleEngine.h"
#include "Eva/EmVertexDeclaration.h"

namespace XG {
namespace Eva {

namespace {

enum { TRIANGLE_LIST = 4, TRIANGLE_STRIP = 5 };

// The largest size of a buffer in the command buffer, in words of 8 bytes.
const unsigned int MAX_BUFFER_WORDS = 0xffff;

// Bodies of GE::DeviceBase, inlined here by LTCG.
inline void* allocVertices(EmDrawContext* context, unsigned int count, unsigned int stride) {
    GE::CmdUnit* unit = context->m_ge_device_context.m_device.m_command_list;
    if (!unit) return nullptr;
    return unit->AllocateBuffer(count * stride, 16);
}

inline void drawDirect(EmDrawContext* context, unsigned int type, unsigned int count, const void* data,
                       unsigned int stride) {
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = 0x240006;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

inline void setInputLayout(GE::DeviceBase* device, GE::InputLayout* layout) {
    if (!layout) return;
    layout->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(2, 8);
    cmd[0] = 0x2a0002;
    cmd[1] = reinterpret_cast<unsigned long long>(layout);
}

inline void applyVertexDeclaration(EmDrawContext* context, unsigned int index) {
    const EmVsDeclContainer* container = EmVsDeclContainer::GetInstance();
    const EmVertexDeclaration* declaration = container->m_decls[index];
    setInputLayout(&context->m_ge_device_context.m_device, declaration->m_layout);
}

}  // namespace

template <class Vertex>
void EmParticleBatch::DrawElements(EmParticleDrawContext* context, short* material) {
    if (static_cast<unsigned int>(m_element_count) * sizeof(Vertex) / 8 >= MAX_BUFFER_WORDS) return;
    int type = TRIANGLE_LIST;
    EmDrawContext* draw_context = context->context;
    for (EmList<EmParticleBatch>::Iterator it = m_elements.First(); it != m_elements.Last(); ++it) {
        EmParticleElementEmitter* emitter = it->m_emitter;
        if (static_cast<unsigned int>(emitter->m_nodes.m_count) > 0) {
            if (!emitter->BeginMaterial(context, material, 1)) return;
            type = emitter->GetPrimitiveType();
            break;
        }
    }
    Vertex* vertices = static_cast<Vertex*>(allocVertices(draw_context, m_element_count, sizeof(Vertex)));
    Vertex* end = vertices;
    switch (type) {
    case TRIANGLE_LIST: {
        for (EmList<EmParticleBatch>::Iterator it = m_elements.First(); it != m_elements.Last(); ++it) {
            if (it->m_emitter->IsVisible()) end = it->m_emitter->SetTriangles(end, context);
        }
        const unsigned int count = static_cast<unsigned int>(end - vertices);
        if (count) {
            applyVertexDeclaration(context->context, Vertex::DECLARATION);
            drawDirect(draw_context, TRIANGLE_LIST, count / 3, vertices, sizeof(Vertex));
            context->stats->AddDraw(count / 3, count);
        }
        break;
    }
    case TRIANGLE_STRIP: {
        for (EmList<EmParticleBatch>::Iterator it = m_elements.First(); it != m_elements.Last(); ++it) {
            if (it->m_emitter->IsVisible()) end = it->m_emitter->SetStrip(end, vertices, context);
        }
        const unsigned int count = static_cast<unsigned int>(end - vertices);
        if (count) {
            applyVertexDeclaration(context->context, Vertex::DECLARATION);
            drawDirect(draw_context, TRIANGLE_STRIP, count - 2, vertices, sizeof(Vertex));
            context->stats->AddDraw(count - 2, count);
        }
        break;
    }
    }
}

template <class Vertex>
Vertex* EmParticleElementEmitter::SetTriangles(Vertex* out, const EmParticleDrawContext* context) {
    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
        EmParticleNode2* node = static_cast<EmParticleNode2*>(*it);
        if (node->m_state != EmParticleNode::STATE_RUNNING) continue;
        for (EmList<EmParticleInstance>::Iterator instance = node->m_instances.First();
             instance != node->m_instances.Last(); ++instance) {
            node->SetVertices(out, context, *instance);
            out += node->GetVertexCount();
        }
    }
    return out;
}

// The strips are joined by triangles without an area: the last vertex of each one
// and the first one of the next are there twice.
template <class Vertex>
Vertex* EmParticleElementEmitter::SetStrip(Vertex* out, const Vertex* first, const EmParticleDrawContext* context) {
    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
        EmParticleNode2* node = static_cast<EmParticleNode2*>(*it);
        if (node->m_state != EmParticleNode::STATE_RUNNING) continue;
        for (EmList<EmParticleInstance>::Iterator instance = node->m_instances.First();
             instance != node->m_instances.Last(); ++instance) {
            node->SetVertices(out, context, *instance);
            if (out != first) out[-1] = out[0];
            const unsigned int count = node->GetVertexCount();
            out[count - 2] = out[count - 3];
            out[count - 1] = out[count - 3];
            out += count;
        }
    }
    return out;
}

template void EmParticleBatch::DrawElements<EmParticleVertexP>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPC>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPCT>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPNC>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPNCT>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPNCTT>(EmParticleDrawContext*, short*);

}  // namespace Eva
}  // namespace XG
