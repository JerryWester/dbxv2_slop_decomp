// Draws a batch of particles: the choice by the kind of vertices, the emitters that
// are drawn one instance after the other, meshes, and the beginning of a material
// (Eva/EmParticleEngine.h).
#include <string.h>
#include "Eva/EmModel.h"
#include "Eva/EmParticleDraw.h"

namespace XG {
namespace Eva {

using namespace ParticleDraw;

namespace {

// The flags of the vertex declarations, what a vertex holds.
enum {
    FORMAT_P = 0x01,
    FORMAT_PC = 0x41,
    FORMAT_PNC = 0x43,
    FORMAT_PCT = 0x45,
    FORMAT_PNCT = 0x47,
    FORMAT_PNCTT = 0xc7,
};

enum { NODE_TYPE_203 = 0x203, NODE_TYPE_MESH = 0x204 };

// GUESS: name. The technique for elements without a material.
const int DEFAULT_TECHNIQUE = 50;

}  // namespace

// Draws every emitter of a batch on its own.
#define DRAW_APART(Vertex)                                                                                  \
    switch (m_elements.First()->m_emitter->m_data->flags) {                                                 \
    case NODE_TYPE_203:                                                                                     \
        for (EmList<EmParticleBatch>::Iterator it = m_elements.First(); it != m_elements.Last(); ++it) {    \
            if (it->m_emitter->IsVisible()) it->m_emitter->DrawInstances<Vertex>(context, material);        \
        }                                                                                                   \
        break;                                                                                              \
    case NODE_TYPE_MESH:                                                                                    \
        for (EmList<EmParticleBatch>::Iterator it = m_elements.First(); it != m_elements.Last(); ++it) {    \
            if (it->m_emitter->IsVisible() && it->m_element_count) it->m_emitter->DrawMesh(context, material); \
        }                                                                                                   \
        break;                                                                                              \
    }

void EmParticleBatch::Draw(EmParticleDrawContext* context, short* material) {
    EmParticleElementEmitter* emitter = m_elements.First()->m_emitter;
    const EMP_NODE* data = emitter->m_data;
    if (emitter->IsApart()) {
        switch (data->vertex_format) {
        case FORMAT_P: DRAW_APART(EmParticleVertexP) break;
        case FORMAT_PC: DRAW_APART(EmParticleVertexPC) break;
        case FORMAT_PCT: DRAW_APART(EmParticleVertexPCT) break;
        case FORMAT_PNC: DRAW_APART(EmParticleVertexPNC) break;
        case FORMAT_PNCT: DRAW_APART(EmParticleVertexPNCT) break;
        case FORMAT_PNCTT: DRAW_APART(EmParticleVertexPNCTT) break;
        }
    } else {
        switch (data->vertex_format) {
        case FORMAT_P: DrawElements<EmParticleVertexP>(context, material); break;
        case FORMAT_PC: DrawElements<EmParticleVertexPC>(context, material); break;
        case FORMAT_PCT: DrawElements<EmParticleVertexPCT>(context, material); break;
        case FORMAT_PNC: DrawElements<EmParticleVertexPNC>(context, material); break;
        case FORMAT_PNCT: DrawElements<EmParticleVertexPNCT>(context, material); break;
        case FORMAT_PNCTT: DrawElements<EmParticleVertexPNCTT>(context, material); break;
        }
    }
}

template <class Vertex>
void EmParticleElementEmitter::DrawInstances(EmParticleDrawContext* context, short* material) {
    EmDrawContext* draw_context = context->context;
    EmShaderContext* shader = &draw_context->m_shader_context;
    const unsigned int count = GetElementCount();
    if (!count) return;
    const EmMatrix world = shader->m_world;
    if (m_nodes.m_count) {
        const unsigned int instance_count = m_nodes.First()->m_instances.m_count;
        for (unsigned int i = 0; i < instance_count; ++i) {
            EmParticleDrawContext instance_context;
            BeginInstance(&instance_context, context, i);
            if (!BeginMaterial(&instance_context, material, 0)) continue;
            Vertex* vertices = static_cast<Vertex*>(allocVertices(draw_context, count, sizeof(Vertex)));
            Vertex* end = vertices;
            for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
                EmParticleNode2* node = static_cast<EmParticleNode2*>(*it);
                const unsigned int vertex_count = node->GetVertexCount();
                if (vertex_count < 4) continue;
                node->SetVertices(end, &instance_context, node->GetInstance(i));
                if (end != vertices) end[-1] = end[0];
                end[vertex_count - 2] = end[vertex_count - 3];
                end[vertex_count - 1] = end[vertex_count - 3];
                end += vertex_count;
            }
            applyVertexDeclaration(context->context, Vertex::DECLARATION);
            drawDirect(draw_context, TRIANGLE_STRIP, count - 2, vertices, sizeof(Vertex));
            context->stats->AddDraw(count - 2, count);
            EmMaterialContainer* materials = instance_context.context->m_state.m_material_container;
            if ((instance_context.context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && materials &&
                *material >= 0 && *material < materials->GetSize()) {
                materials->GetMaterial(*material)->EndContext(instance_context.context);
                *material = -1;
            }
        }
    }
    setWorldMatrix(shader, world);
    applyMatrixWVP(shader);
}

void EmParticleElementEmitter::DrawMesh(EmParticleDrawContext* context, short* material) {
    EmDrawContext* draw_context = context->context;
    EmShaderContext* shader = &draw_context->m_shader_context;
    const EmVsDeclContainer* declarations = EmVsDeclContainer::GetInstance();
    const EmMatrix world = shader->m_world;
    const EMG_HEADER* model = m_data->GetModel();
    const EMG_MESH_GROUP* group = model->GetMeshGroup(0);
    const char* base = reinterpret_cast<const char*>(group);
    const EMG_MESH* mesh = reinterpret_cast<const EMG_MESH*>(
        base + *reinterpret_cast<const unsigned int*>(base + group->mesh_offset));
    if (!BeginMaterial(context, material, 1)) return;

    void* vertices = allocBuffer(draw_context, group->vertex_size, group->vertex_count);
    memcpy(vertices, group->GetVertices(), group->vertex_size * group->vertex_count);
    void* indices = allocBuffer(draw_context, sizeof(unsigned short), mesh->index_count);
    memcpy(indices, mesh->indices, sizeof(unsigned short) * mesh->index_count);

    for (EmList<EmParticleNode>::Iterator it = m_nodes.First(); it != m_nodes.Last(); ++it) {
        EmParticleNode204* node = static_cast<EmParticleNode204*>(*it);
        if (node->m_state != EmParticleNode::STATE_RUNNING) continue;
        for (EmList<EmParticleInstance>::Iterator instance = node->m_instances.First();
             instance != node->m_instances.Last(); ++instance) {
            const EmMatrix saved = shader->m_world;
            node->ApplyMatrix(context, *instance);
            const EmVertexDeclaration* declaration =
                declarations->m_decls[declarations->GetIndex(group->vertex_format)];
            setInputLayout(&context->context->m_ge_device_context.m_device, declaration->m_layout);
            switch (group->primitive_type) {
            case 0:
                drawIndexed(draw_context, TRIANGLE_LIST, mesh->index_count / 3u, group->vertex_count,
                            group->vertex_size, indices, vertices);
                context->stats->AddDraw(mesh->index_count / 3u, group->vertex_count);
                break;
            case 1:
                drawIndexed(draw_context, TRIANGLE_STRIP, mesh->index_count - 2, group->vertex_count,
                            group->vertex_size, indices, vertices);
                context->stats->AddDraw(mesh->index_count - 2, group->vertex_count);
                break;
            }
            setWorldMatrix(shader, saved);
            applyMatrixWVP(shader);
        }
    }
    setWorldMatrix(shader, world);
}

int EmParticleElementEmitter::BeginMaterial(EmParticleDrawContext* context, short* material, int keep) {
    const EMP_NODE* data = m_data;
    EmMaterialContainer* old_materials = context->context->m_state.m_material_container;
    EmMaterialContainer* materials = old_materials;
    const bool replaced = old_materials != m_materials;
    if (replaced) {
        context->context->m_state.m_material_container = m_materials;
        materials = m_materials;
    }
    const int changed = !keep || data->material != *material || replaced;
    const int enabled = (context->context->m_state.m_flags & EmDrawContext::FLAG_MATERIAL) && materials;
    const int valid = materials && data->material >= 0 && data->material < materials->GetSize();
    if (enabled && valid) {
        if (changed) {
            EmMaterial* next = materials->GetMaterial(data->material);
            if (next) {
                if (*material >= 0 && *material < materials->GetSize())
                    materials->GetMaterial(*material)->EndContext(context->context);
                EmVector position = EmMathConst::vW;
                int sorted = 0;
                if (static_cast<unsigned int>(m_nodes.m_count) > 0 && !next->m_context_param.m_alpha_blend_type) {
                    // Sorted by the place of the particle, moved to the eye or away from it.
                    const EmParticleInstance* instance = *m_nodes.First()->m_instances.First();
                    const EmParticle* particle = static_cast<const EmParticle*>(instance->m_unk80);
                    const __m128 offset = _mm_set1_ps((data->depth_offset - 100) * 0.01f);
                    position.v = _mm_sub_ps(particle->m_matrix.r[3], _mm_mul_ps(context->view.r[2], offset));
                    sorted = 1;
                }
                if (next->BeginContext(context->context, sorted ? &position : nullptr, nullptr, -1, nullptr) & 2)
                    return 0;
                next->ApplyMaterial(context->context, 3);
                *material = data->material;
            }
        }
        ApplyTextures(context);
    } else {
        applyMatrixWVP(&context->context->m_shader_context);
        EmDrawContext* draw_context = context->context;
        EmTechniqueContainer::GetInstance()->m_techniques[DEFAULT_TECHNIQUE]->ApplyTechnique(draw_context);
        applyVertexDeclaration(context->context, EmParticleVertexPC::DECLARATION);
    }
    return 1;
}

}  // namespace Eva
}  // namespace XG
