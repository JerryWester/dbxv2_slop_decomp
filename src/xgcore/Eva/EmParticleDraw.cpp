// Draws the elements of particles as single triangles or as one strip, with the
// vertices in the command buffer (Eva/EmParticleEngine.h).
#include "Eva/EmParticleDraw.h"
#include <math.h>
#include "Eva/EmMatrixMath.h"
#include "Eva/EmSampler.h"
#include "Eva/EmSprite.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace Eva {

using namespace ParticleDraw;

void EmMatrixInverse(EmMatrix* out, const EmMatrix* in);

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

void EmParticleElementEmitter::ApplyTextures(const EmParticleDrawContext* context) {
    EmDrawContext* draw_context = context->context;
    if (!draw_context) return;
    const EMP_NODE* data = m_data;
    const EmTextureContainer* textures = draw_context->m_state.m_texture_container;
    if (!textures) return;
    const unsigned int first = m_unk28;
    for (int i = 0; i < data->texture_count; ++i) {
        const EmParticleSamplers* samplers = context->samplers->m_items[first + i];
        if (!samplers) continue;
        const EMP_TEXTURE* layer = data->GetTexture(i);
        if (!layer) continue;
        const unsigned int index = layer->texture;
        if (index < textures->m_textures.m_count) {
            const EmTexture* texture = textures->m_textures[index];
            if (texture) texture->SetTexture(draw_context, i);
        }
        if (EmSamplerMemoryPool::m_pInstance) {
            const unsigned int sampler = samplers->m_sampler;
            if (sampler != 0xffffffff)
                EmSamplerMemoryPool::m_pInstance->SetSampler(draw_context, static_cast<GE::ShaderStage>(4), i, sampler);
        }
    }
}

// The view is relative to the instance then, but the scale is only in the world matrix.
void EmParticleElementEmitter::BeginInstance(EmParticleDrawContext* out, const EmParticleDrawContext* context,
                                             unsigned int instance) {
    *out = *context;
    if (!m_nodes.m_count) return;
    const EmParticleInstance* place = m_nodes.First()->GetInstance(instance);
    const EmParticle* particle = place->m_unk80;
    if (!particle->m_jump) return;
    EmShaderContext* shader = &context->context->m_shader_context;
    const __m128 factor = _mm_set1_ps(particle->m_scale);
    EmMatrix world = place->m_matrix;
    world.r[0] = _mm_mul_ps(world.r[0], factor);
    world.r[1] = _mm_mul_ps(world.r[1], factor);
    world.r[2] = _mm_mul_ps(world.r[2], factor);
    setWorldMatrix(shader, world);
    EmMatrix view = shader->m_view;
    EmMatrix matrix = place->m_matrix;
    view = *MultiplyMatrix(&matrix, &view);
    EmMatrixInverse(&out->view, &view);
}

inline EmVector addColor(const EmColor& color, const EmColor& offset) {
    EmVector sum;
    sum.v = color.v;
    sum.x += offset.r;
    sum.y += offset.g;
    sum.z += offset.b;
    sum.w += offset.a;
    return sum;
}

inline void setShaderConstant(EmDrawContext* context, unsigned int index, const float* value) {
    context->m_ge_device_context.m_device.SetVertexShaderConstantFloat(index, value, 1);
}

inline EmVector transform(const EmVector& point, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.x), m.r[0]),
                                           _mm_mul_ps(_mm_set1_ps(point.y), m.r[1])),
                                _mm_mul_ps(_mm_set1_ps(point.z), m.r[2])), m.r[3]);
    return r;
}

inline __m128 multiplyRow(const EmVector& row, const EmMatrix& m) {
    const __m128 xy = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(row.x), m.r[0]));
    const __m128 zw = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.w), m.r[3]), _mm_mul_ps(_mm_set1_ps(row.z), m.r[2]));
    return _mm_add_ps(zw, xy);
}

template <>
void EmParticleNodeAxis<0x204>::ApplyMatrix(EmParticleDrawContext* context, EmParticleInstance* instance) {
    EmDrawContext* draw_context = context->context;
    EmShaderContext* shader = &draw_context->m_shader_context;
    const __m128 factor = _mm_set1_ps(instance->m_unk80->m_scale);
    EmVector size;
    size.v = _mm_mul_ps((EmVector(2.0f, 2.0f, 2.0f, 2.0f) * (m_size + m_offsets.size)).v, factor);
    EmMatrix matrix = m_matrix;
    matrix.r[0] = _mm_mul_ps(matrix.r[0], _mm_set1_ps(size.x));
    matrix.r[1] = _mm_mul_ps(matrix.r[1], _mm_set1_ps(size.y));
    matrix.r[2] = _mm_mul_ps(matrix.r[2], _mm_set1_ps(size.z));
    EmVector position;
    position.v = _mm_mul_ps(m_position.v, factor);
    position.Set(position.x, position.y, position.z, 1.0f);
    EmMatrix parent = instance->m_matrix;
    parent.r[3] = transform(position, instance->m_matrix).v;
    EmMatrix world;
    world.r[0] = multiplyRow(matrix.Row(0), parent);
    world.r[1] = multiplyRow(matrix.Row(1), parent);
    world.r[2] = multiplyRow(matrix.Row(2), parent);
    world.r[3] = multiplyRow(matrix.Row(3), parent);
    world.r[3] = _mm_add_ps(world.r[3], _mm_sub_ps(instance->m_position.v, instance->m_matrix.r[3]));
    setWorldMatrix(shader, world);
    applyMatrixWVP(shader);

    EmVector value;
    value = addColor(m_color, m_offsets.color);
    setShaderConstant(draw_context, 0x4e, &value.x);
    value = addColor(m_color2, m_offsets.color2);
    setShaderConstant(draw_context, 0x4f, &value.x);

    // The sizes of two texture parts are in one register.
    value = EmMathConst::vOne;
    int i = 0;
    for (EmList<EmParticleTexture>::Iterator it = m_textures.First(); it != m_textures.Last(); ++it, ++i) {
        EmVector rect;
        rect.v = it->m_rect.v;
        const unsigned int place = (i & 1) * 2;
        (&value.x)[place] = rect.z - rect.x;
        (&value.x)[place + 1] = rect.w - rect.y;
        setShaderConstant(draw_context, 0x29 + static_cast<unsigned int>(i) / 2, &value.x);
        setShaderConstant(draw_context, 0x4a + i, &rect.x);
    }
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
