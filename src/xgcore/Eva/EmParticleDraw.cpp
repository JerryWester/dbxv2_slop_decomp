// Draws the elements of particles as single triangles or as one strip, with the
// vertices in the command buffer (Eva/EmParticleEngine.h).
#include "Eva/EmParticleDraw.h"
#include <math.h>
#include "Eva/EmSprite.h"

namespace XG {
namespace Eva {

using namespace ParticleDraw;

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

// GUESS: the name.
static void PackColor(EmColor32* out, const EmFloat4& color) { out->Set(color.x, color.y, color.z, color.w); }

inline EmFloat4 addColor(const EmColor& color, const EmColor& offset, float alpha) {
    return EmFloat4(color.r + offset.r, color.g + offset.g, color.b + offset.b, (color.a + offset.a) * alpha);
}

template <class Vertex>
inline EmColor32& colorOf(Vertex& vertex) {
    return reinterpret_cast<EmColor32&>(vertex.color);
}

// The first color is that of the upper corners, the second one that of the lower ones.
template <class Vertex>
void EmParticleNode2::SetColors(Vertex* out, float alpha) const {
    EmColor32 color;
    PackColor(&color, addColor(m_color, m_offsets.color, alpha));
    colorOf(out[0]) = colorOf(out[1]) = colorOf(out[4]) = color;
    PackColor(&color, addColor(m_color2, m_offsets.color2, alpha));
    colorOf(out[2]) = colorOf(out[3]) = colorOf(out[5]) = color;
}

inline void normalize(EmVector& v) {
    const float length = sqrtf((v.y * v.y + v.x * v.x) + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
}

// Along the two sides that go down from the upper corners.
void EmParticleNode2::SetTangents(EmParticleVertexPNCTT* out, const EmVector* corners) const {
    EmVector sides[2];
    for (int i = 0; i < 2; ++i) {
        sides[i] = corners[i + 2] - corners[i];
        normalize(sides[i]);
    }
    out[0].tangent.Set(sides[0].x, sides[0].y, sides[0].z);
    out[1].tangent.Set(sides[1].x, sides[1].y, sides[1].z);
    out[2].tangent.Set(sides[0].x, sides[0].y, sides[0].z);
    out[3].tangent = out[2].tangent;
    out[4].tangent = out[1].tangent;
    out[5].tangent.Set(sides[1].x, sides[1].y, sides[1].z);
}

template void EmParticleNode2::SetColors<EmParticleVertexPC>(EmParticleVertexPC*, float) const;
template void EmParticleNode2::SetColors<EmParticleVertexPCT>(EmParticleVertexPCT*, float) const;
template void EmParticleNode2::SetColors<EmParticleVertexPNC>(EmParticleVertexPNC*, float) const;
template void EmParticleNode2::SetColors<EmParticleVertexPNCT>(EmParticleVertexPNCT*, float) const;
template void EmParticleNode2::SetColors<EmParticleVertexPNCTT>(EmParticleVertexPNCTT*, float) const;

template void EmParticleBatch::DrawElements<EmParticleVertexP>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPC>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPCT>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPNC>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPNCT>(EmParticleDrawContext*, short*);
template void EmParticleBatch::DrawElements<EmParticleVertexPNCTT>(EmParticleDrawContext*, short*);

}  // namespace Eva
}  // namespace XG
