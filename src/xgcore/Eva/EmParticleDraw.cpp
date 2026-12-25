// Draws the elements of particles as single triangles or as one strip, with the
// vertices in the command buffer (Eva/EmParticleEngine.h).
#include "Eva/EmParticleDraw.h"
#include <math.h>
#include "Eva/EmMatrixMath.h"
#include "Eva/EmParticleNodeMath.h"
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

// Two triangles from the corners upper left, upper right, lower left and lower right.
template <class Vertex>
inline void setPositions(Vertex* out, const EmVector* corners) {
    out[0].position.x = corners[0].x;
    out[0].position.y = corners[0].y;
    out[0].position.z = corners[0].z;
    out[1].position.x = corners[1].x;
    out[1].position.y = corners[1].y;
    out[1].position.z = corners[1].z;
    out[2].position.x = corners[2].x;
    out[2].position.y = corners[2].y;
    out[2].position.z = corners[2].z;
    out[3].position = out[2].position;
    out[4].position = out[1].position;
    out[5].position.x = corners[3].x;
    out[5].position.y = corners[3].y;
    out[5].position.z = corners[3].z;
}

template <class Vertex>
inline void setNormals(Vertex* out, const EmVector* normals) {
    out[0].normal.x = normals[0].x;
    out[0].normal.y = normals[0].y;
    out[0].normal.z = normals[0].z;
    out[1].normal.x = normals[1].x;
    out[1].normal.y = normals[1].y;
    out[1].normal.z = normals[1].z;
    out[2].normal.x = normals[2].x;
    out[2].normal.y = normals[2].y;
    out[2].normal.z = normals[2].z;
    out[3].normal = out[2].normal;
    out[4].normal = out[1].normal;
    out[5].normal.x = normals[3].x;
    out[5].normal.y = normals[3].y;
    out[5].normal.z = normals[3].z;
}

template <class Vertex>
inline void setCoords(Vertex* out, const EmParticleTexture* texture) {
    out[0].coord = texture->m_corners[0];
    out[1].coord = texture->m_corners[1];
    out[2].coord = texture->m_corners[2];
    out[3].coord = texture->m_corners[2];
    out[4].coord = texture->m_corners[1];
    out[5].coord = texture->m_corners[3];
}

inline void store(EmVector* out, const EmVector& v) { _mm_store_ps(&out->x, _mm_load_ps(&v.x)); }

// Keeps the first operand in the register of the result.
inline EmVector times(EmVector a, const EmVector& b) {
    a.v = _mm_mul_ps(a.v, b.v);
    return a;
}

// upper and lower are half as wide as the two edges, y is half the height.
inline void setCorners(EmVector* corners, const EmVector& position, const EmVector& upper, const EmVector& lower,
                       const EmVector& y) {
    corners[0] = vadd(vsub(position, upper), y);
    corners[1] = vadd(vadd(position, upper), y);
    corners[2] = vsub(vsub(position, lower), y);
    EmVector last = position;
    move(&last, lower);
    corners[3] = vsub(last, y);
}

// Halfway to one common direction, which makes the light softer.
inline void bendNormals(EmVector* normals, const EmVector& direction) {
    store(&normals[0], times(splat(0.5f), vadd(normals[0], direction)));
    store(&normals[1], times(splat(0.5f), vadd(normals[1], direction)));
    store(&normals[2], times(splat(0.5f), vadd(normals[2], direction)));
    store(&normals[3], times(splat(0.5f), vadd(normals[3], direction)));
}

inline EmVector transformPoint(const EmVector& v, const EmMatrix& m) {
    return EmVector(v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + v.w * m.m[3][0],
                    v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + v.w * m.m[3][1],
                    v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + v.w * m.m[3][2],
                    v.x * m.m[0][3] + v.y * m.m[1][3] + v.z * m.m[2][3] + v.w * m.m[3][3]);
}

// With the depth shift of the data.
static void getPosition(const EmParticleNode2* node, EmVector* out, const EmParticleDrawContext* context,
                        const EmParticleInstance* instance) {
    const EMP_NODE* data = node->m_data;
    const EmVector position = scale(node->m_position, instance->m_unk80->m_scale);
    out->v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(position.x), instance->m_matrix.r[0]),
                                   _mm_mul_ps(_mm_set1_ps(position.y), instance->m_matrix.r[1])),
                        _mm_mul_ps(_mm_set1_ps(position.z), instance->m_matrix.r[2]));
    const EmVector place = vadd(instance->m_position, *out);
    store(out, place);
    EmVector offset = vsub(instance->m_matrix.Row(3), context->view.Row(3));
    const float length = sqrtf(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
    if (length != 0.0f) offset.v = _mm_mul_ps(offset.v, _mm_set1_ps(1.0f / length));
    store(out, vadd(place, times(offset, splat(data->depth_shift))));
}

// The directions to the right and up, turned by the angle and with the scale of the particle: here in the plane
// of the view, below upright and turned to the viewer.
static void getViewAxes(const EmParticleNode200* node, EmVector* x, EmVector* y, const EmVector*,
                        const EmParticleDrawContext* context, const EmParticleInstance* instance) {
    const EmVector factor = splat(instance->m_unk80->m_scale);
    store(x, times(factor, vadd(scale(context->view.Row(0), node->m_cosine),
                               scale(context->view.Row(1), node->m_sine))));
    store(y, times(factor, vadd(scale(context->view.Row(0), -node->m_sine),
                               scale(context->view.Row(1), node->m_cosine))));
}

static void getUprightAxes(const EmParticleNode200* node, EmVector* x, EmVector* y, const EmVector* position,
                           const EmParticleDrawContext*, const EmParticleInstance* instance) {
    EmVector direction = vsub(instance->m_matrix.Row(3), *position);
    normalize(direction);
    EmVector right = cross(EmMathConst::vY, direction);
    normalize(right);
    const EmVector up = cross(direction, right);
    const EmVector factor = splat(instance->m_unk80->m_scale);
    store(x, times(factor, vadd(scale(right, node->m_cosine), scale(up, node->m_sine))));
    store(y, times(factor, vadd(scale(right, -node->m_sine), scale(up, node->m_cosine))));
}

inline void getAxes(const EmParticleNode200* node, EmVector* x, EmVector* y, const EmVector* position,
                    const EmParticleDrawContext* context, const EmParticleInstance* instance) {
    typedef void (*Function)(const EmParticleNode200*, EmVector*, EmVector*, const EmVector*,
                             const EmParticleDrawContext*, const EmParticleInstance*);
    const Function functions[] = {getViewAxes, getUprightAxes};
    functions[node->m_unk1d4](node, x, y, position, context, instance);
}

static void getCorners(const EmParticleNode200* node, EmVector* corners, EmVector* normals, const EmVector* position,
                       const EmParticleDrawContext* context, const EmParticleInstance* instance) {
    EmVector y, x;
    getAxes(node, &x, &y, position, context, instance);
    const EmVector upper = scale(x, node->m_offsets.size.x + node->m_size.x);
    const EmVector lower = scale(x, node->m_offsets.size.z + node->m_size.z);
    const EmVector side = scale(y, node->m_offsets.size.y + node->m_size.y);
    setCorners(corners, *position, upper, lower, side);
    normals[0] = vadd(-upper, side);
    normals[1] = vadd(upper, side);
    normals[2] = vsub(-lower, side);
    normals[3] = vsub(lower, side);
    bendNormals(normals, -context->view.Row(2));
}

// From the position along the velocity, as wide as the viewer sees it.
static void getCorners(const EmParticleNode201* node, EmVector* corners, const EmVector* position,
                       const EmParticleDrawContext* context, const EmParticleInstance* instance) {
    EmVector direction = vadd(rotate(node->m_velocity, instance->m_matrix), instance->m_velocity);
    normalize(direction);
    const EmVector factor = splat(instance->m_unk80->m_scale);
    const EmVector half = scale(direction, node->m_offsets.size.y + node->m_size.y);
    const EmVector top = vadd(*position, times(factor, times(splat(2.0f), half)));
    EmVector side = cross(direction, context->view.Row(2));
    normalize(side);
    const EmVector lower = times(factor, scale(side, node->m_offsets.size.z + node->m_size.z));
    const EmVector upper = times(factor, scale(side, node->m_offsets.size.x + node->m_size.x));
    corners[0] = vsub(top, upper);
    corners[1] = vadd(top, upper);
    corners[2] = vsub(*position, lower);
    corners[3] = vadd(*position, lower);
}

static void getCorners(const EmParticleNode201* node, EmVector* corners, EmVector* normals, const EmVector* position,
                       const EmParticleDrawContext* context, const EmParticleInstance* instance) {
    EmVector direction = vadd(rotate(node->m_velocity, instance->m_matrix), instance->m_velocity);
    normalize(direction);
    const EmVector factor = splat(instance->m_unk80->m_scale);
    const EmVector half = scale(direction, node->m_offsets.size.y + node->m_size.y);
    const EmVector top = vadd(*position, times(factor, times(splat(2.0f), half)));
    const EmVector bottom = *position;
    EmVector side = cross(direction, context->view.Row(2));
    normalize(side);
    const EmVector lower = times(factor, scale(side, node->m_offsets.size.z + node->m_size.z));
    const EmVector upper = times(factor, scale(side, node->m_offsets.size.x + node->m_size.x));
    corners[0] = vsub(top, upper);
    corners[1] = vadd(top, upper);
    corners[2] = vsub(bottom, lower);
    corners[3] = vadd(bottom, lower);
    const EmVector center = vmul(vadd(top, bottom), splat(0.5f));
    normals[0] = vsub(corners[0], center);
    normals[1] = vsub(corners[1], center);
    normals[2] = vsub(corners[2], center);
    normals[3] = vsub(corners[3], center);
    bendNormals(normals, -context->view.Row(2));
}

static void getCorners(const EmParticleNodeAxisVertices<0x202>* node, EmVector* corners, const EmVector* position,
                       const EmParticleDrawContext*, const EmParticleInstance* instance) {
    const float factor = instance->m_unk80->m_scale;
    float upper = node->m_offsets.size.x + node->m_size.x;
    float side = node->m_offsets.size.y + node->m_size.y;
    float lower = node->m_offsets.size.z + node->m_size.z;
    upper *= factor;
    side *= factor;
    lower *= factor;
    EmVector places[4];
    places[0].Set(-upper, side, 0.0f, 1.0f);
    places[1].Set(upper, side, 0.0f, 1.0f);
    places[2].Set(-lower, -side, 0.0f, 1.0f);
    places[3].Set(lower, -side, 0.0f, 1.0f);
    EmMatrix matrix = node->m_matrix;
    const EmMatrix& turned = matrix *= instance->m_matrix;
    const __m128 row0 = turned.r[0], row1 = turned.r[1], row2 = turned.r[2];
    for (int i = 0; i < 4; ++i) {
        __m128 place = _mm_mul_ps(_mm_set1_ps(places[i].y), row1);
        place = _mm_add_ps(place, _mm_mul_ps(_mm_set1_ps(places[i].x), row0));
        place = _mm_add_ps(place, _mm_mul_ps(_mm_set1_ps(places[i].z), row2));
        places[i].v = place;
        corners[i].v = _mm_add_ps(place, position->v);
    }
}

static void getCorners(const EmParticleNodeAxisVertices<0x202>* node, EmVector* corners, EmVector* normals,
                       const EmVector* position, const EmParticleDrawContext*,
                       const EmParticleInstance* instance) {
    const float factor = instance->m_unk80->m_scale;
    float upper = node->m_offsets.size.x + node->m_size.x;
    float side = node->m_offsets.size.y + node->m_size.y;
    float lower = node->m_offsets.size.z + node->m_size.z;
    upper *= factor;
    side *= factor;
    lower *= factor;
    EmVector places[4];
    places[0].Set(-upper, side, 0.0f, 1.0f);
    places[1].Set(upper, side, 0.0f, 1.0f);
    places[2].Set(-lower, -side, 0.0f, 1.0f);
    places[3].Set(lower, -side, 0.0f, 1.0f);
    EmMatrix matrix = node->m_matrix;
    const EmMatrix& turned = matrix *= instance->m_matrix;
    const __m128 row0 = turned.r[0], row1 = turned.r[1], row2 = turned.r[2];
    for (int i = 0; i < 4; ++i) {
        __m128 place = _mm_mul_ps(_mm_set1_ps(places[i].y), row1);
        place = _mm_add_ps(place, _mm_mul_ps(_mm_set1_ps(places[i].x), row0));
        place = _mm_add_ps(place, _mm_mul_ps(_mm_set1_ps(places[i].z), row2));
        places[i].v = place;
        corners[i].v = _mm_add_ps(position->v, place);
    }
    const EmVector facing = transformPoint(EmVector(0.0f, 0.0f, -1.0f, 1.0f), node->m_matrix);
    normals[0] = places[0];
    normals[1] = places[1];
    normals[2] = places[2];
    normals[3] = places[3];
    bendNormals(normals, facing);
}

// Four vectors with a constructor: an array gets a security cookie, which the
// game does not have in SetVertices of the types 0x200 and 0x201. GUESS: name and members.
struct EmCorners {
    EmCorners() {}
    EmVector* Get() { return &upper_left; }
    EmVector upper_left, upper_right, lower_left, lower_right;
};

void EmParticleNode200::SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector y, x;
    getAxes(this, &x, &y, &position, context, instance);
    EmCorners corners;
    const EmVector center = position;
    const EmVector upper = scale(x, m_offsets.size.x + m_size.x);
    const EmVector lower = scale(x, m_offsets.size.z + m_size.z);
    const EmVector side = scale(y, m_offsets.size.y + m_size.y);
    setCorners(corners.Get(), center, upper, lower, side);
    setPositions(out, corners.Get());
}

void EmParticleNode200::SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector y, x;
    getAxes(this, &x, &y, &position, context, instance);
    EmCorners corners;
    const EmVector center = position;
    const EmVector upper = scale(x, m_offsets.size.x + m_size.x);
    const EmVector lower = scale(x, m_offsets.size.z + m_size.z);
    const EmVector side = scale(y, m_offsets.size.y + m_size.y);
    setCorners(corners.Get(), center, upper, lower, side);
    setPositions(out, corners.Get());
    SetColors(out, instance->m_unk80->m_unk88);
}

void EmParticleNode200::SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector y, x;
    getAxes(this, &x, &y, &position, context, instance);
    EmCorners corners;
    const EmVector center = position;
    const EmVector upper = scale(x, m_offsets.size.x + m_size.x);
    const EmVector lower = scale(x, m_offsets.size.z + m_size.z);
    const EmVector side = scale(y, m_offsets.size.y + m_size.y);
    setCorners(corners.Get(), center, upper, lower, side);
    setPositions(out, corners.Get());
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNode200::SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners, normals;
    getCorners(this, corners.Get(), normals.Get(), &position, context, instance);
    setPositions(out, corners.Get());
    setNormals(out, normals.Get());
    SetColors(out, instance->m_unk80->m_unk88);
}

void EmParticleNode200::SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners, normals;
    getCorners(this, corners.Get(), normals.Get(), &position, context, instance);
    setPositions(out, corners.Get());
    setNormals(out, normals.Get());
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNode200::SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4];
    EmCorners normals;
    getCorners(this, corners, normals.Get(), &position, context, instance);
    setPositions(out, corners);
    setNormals(out, normals.Get());
    SetTangents(out, corners);
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNode201::SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners;
    getCorners(this, corners.Get(), &position, context, instance);
    setPositions(out, corners.Get());
}

void EmParticleNode201::SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners;
    getCorners(this, corners.Get(), &position, context, instance);
    setPositions(out, corners.Get());
    SetColors(out, instance->m_unk80->m_unk88);
}

void EmParticleNode201::SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners;
    getCorners(this, corners.Get(), &position, context, instance);
    setPositions(out, corners.Get());
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNode201::SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners, normals;
    getCorners(this, corners.Get(), normals.Get(), &position, context, instance);
    setPositions(out, corners.Get());
    setNormals(out, normals.Get());
    SetColors(out, instance->m_unk80->m_unk88);
}

void EmParticleNode201::SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmCorners corners, normals;
    getCorners(this, corners.Get(), normals.Get(), &position, context, instance);
    setPositions(out, corners.Get());
    setNormals(out, normals.Get());
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNode201::SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4];
    EmCorners normals;
    getCorners(this, corners, normals.Get(), &position, context, instance);
    setPositions(out, corners);
    setNormals(out, normals.Get());
    SetTangents(out, corners);
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNodeAxisVertices<0x202>::SetVertices(EmParticleVertexP* out, const EmParticleDrawContext* context,
                                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4];
    getCorners(this, corners, &position, context, instance);
    setPositions(out, corners);
}

void EmParticleNodeAxisVertices<0x202>::SetVertices(EmParticleVertexPC* out, const EmParticleDrawContext* context,
                                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4];
    getCorners(this, corners, &position, context, instance);
    setPositions(out, corners);
    SetColors(out, instance->m_unk80->m_unk88);
}

void EmParticleNodeAxisVertices<0x202>::SetVertices(EmParticleVertexPCT* out, const EmParticleDrawContext* context,
                                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4];
    getCorners(this, corners, &position, context, instance);
    setPositions(out, corners);
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNodeAxisVertices<0x202>::SetVertices(EmParticleVertexPNC* out, const EmParticleDrawContext* context,
                                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4], normals[4];
    getCorners(this, corners, normals, &position, context, instance);
    setPositions(out, corners);
    setNormals(out, normals);
    SetColors(out, instance->m_unk80->m_unk88);
}

void EmParticleNodeAxisVertices<0x202>::SetVertices(EmParticleVertexPNCT* out, const EmParticleDrawContext* context,
                                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4], normals[4];
    getCorners(this, corners, normals, &position, context, instance);
    setPositions(out, corners);
    setNormals(out, normals);
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
}

void EmParticleNodeAxisVertices<0x202>::SetVertices(EmParticleVertexPNCTT* out, const EmParticleDrawContext* context,
                                                     const EmParticleInstance* instance) {
    EmVector position;
    getPosition(this, &position, context, instance);
    EmVector corners[4], normals[4];
    getCorners(this, corners, normals, &position, context, instance);
    setPositions(out, corners);
    setNormals(out, normals);
    SetTangents(out, corners);
    SetColors(out, instance->m_unk80->m_unk88);
    setCoords(out, *m_textures.First());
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
