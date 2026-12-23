// The vertices of the trace engine (Eva/EmTraceEngine.h). EMT_EMITTER::shape
// selects the attributes of a vertex; each combination is one instance of the
// templates below.
#include <math.h>
#include "XG/Heap.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Eva/EmTraceEngine.h"
#include "Eva/EmVertexDeclaration.h"

namespace XG {
namespace Eva {

namespace {

inline EmVector scale(EmVector v, float s) {
    EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(s));
    return r;
}

inline float length(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

inline void normalize(EmVector& v) {
    float l = length(v);
    if (l != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / l));
}

inline EmVector cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

// A point of the curve through two nodes: positions and tangents by the four factors.
inline EmVector interpolate(const EmVector& a, const EmVector& b, const EmVector& tangent_a, const EmVector& tangent_b,
                            const float* weights) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_load_ps(&a.x), _mm_set1_ps(weights[0])), _mm_mul_ps(_mm_load_ps(&b.x), _mm_set1_ps(weights[1]))), _mm_mul_ps(_mm_load_ps(&tangent_a.x), _mm_set1_ps(weights[2]))), _mm_mul_ps(_mm_load_ps(&tangent_b.x), _mm_set1_ps(weights[3]))));
    return r;
}

inline float positive(float x) { return x > 0.0f ? x : 0.0f; }

inline void store(unsigned char* out, const float& x, const float& y, const float& z) {
    float* p = reinterpret_cast<float*>(out);
    p[0] = x;
    p[1] = y;
    p[2] = z;
}

// Offsets of the attributes. The declarations are those of EmVsDeclContainer.
template <int SHAPE>
struct Vertex {
    enum {
        NORMAL = 0x0c,
        COLOR = NORMAL + (SHAPE & EMT_EMITTER::SHAPE_NORMAL ? 0x0c : 0),
        UV0 = COLOR + (SHAPE & EMT_EMITTER::SHAPE_COLOR ? 0x04 : 0),
        UV1 = UV0 + (SHAPE & EMT_EMITTER::SHAPE_UV0 ? 0x08 : 0),
        TANGENT = UV1 + (SHAPE & EMT_EMITTER::SHAPE_UV1 ? 0x08 : 0),
        SIZE = TANGENT + (SHAPE & EMT_EMITTER::SHAPE_TANGENT ? 0x0c : 0),
    };

    unsigned char bytes[SIZE];
};

template <int SHAPE> struct Declaration;
template <> struct Declaration<0x01> { enum { INDEX = 0 }; };
template <> struct Declaration<0x41> { enum { INDEX = 1 }; };
template <> struct Declaration<0x45> { enum { INDEX = 4 }; };
template <> struct Declaration<0x4d> { enum { INDEX = 10 }; };
template <> struct Declaration<0x43> { enum { INDEX = 12 }; };
template <> struct Declaration<0x47> { enum { INDEX = 15 }; };
template <> struct Declaration<0x4f> { enum { INDEX = 18 }; };
template <> struct Declaration<0xc7> { enum { INDEX = 21 }; };
template <> struct Declaration<0xcf> { enum { INDEX = 24 }; };

inline void applyVertexDeclaration(EmDrawContext* context, int index) {
    GE::InputLayout* layout = EmVsDeclContainer::GetInstance()->m_decls[index]->m_layout;
    if (!layout) return;
    layout->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = 0x2a0002;
    cmd[1] = reinterpret_cast<unsigned long long>(layout);
}

// Bodies of GE::DeviceBase, inlined here by LTCG.
inline void* allocBuffer(EmDrawContext* context, unsigned int size, unsigned int align) {
    GE::CmdUnit* unit = context->m_ge_device_context.m_device.m_command_list;
    if (!unit) return nullptr;
    return unit->AllocateBuffer(size, align);
}

const unsigned int kTriangleStrip = 5;

}  // namespace

// Fills the strip between the two edges of the nodes.
template <int SHAPE>
void EmTraceEngine::buildStrip(unsigned char* out, const EmTraceEmitter* emitter) {
    typedef Vertex<SHAPE> V;
    V* vertex = reinterpret_cast<V*>(out);
    if (emitter->m_count < 2) return;
    const int last = emitter->m_count - 1;
    const int divisions = emitter->m_data->divisions + 1;
    const float step = 1.0f / divisions;
    const float sign = emitter->m_flags & EmTraceEmitter::FLAG_MIRRORED ? -1.0f : 1.0f;
    for (int i = 0; i < last;) {
        const EmTraceNode* a = emitter->GetNode(i);
        const EmTraceNode* b = emitter->GetNode(++i);
        for (int j = 0; j < divisions; ++j) {
            const float t = j * step;
            const float s = 1.0f - t;
            const float* weights = emitter->m_data->GetWeights(j);
            for (int e = 0; e < 2; ++e) {
                float* position = reinterpret_cast<float*>(vertex->bytes);
                position[0] = a->edges[e].x * weights[0] + b->edges[e].x * weights[1] + a->tangents[e].x * weights[2] +
                              b->tangents[e].x * weights[3];
                position[1] = a->edges[e].y * weights[0] + b->edges[e].y * weights[1] + a->tangents[e].y * weights[2] +
                              b->tangents[e].y * weights[3];
                position[2] = a->edges[e].z * weights[0] + b->edges[e].z * weights[1] + a->tangents[e].z * weights[2] +
                              b->tangents[e].z * weights[3];
                if (SHAPE & EMT_EMITTER::SHAPE_NORMAL) {
                    float* normal = reinterpret_cast<float*>(vertex->bytes + V::NORMAL);
                    normal[0] = a->sides[e].x * s + b->sides[e].x * t;
                    normal[1] = a->sides[e].y * s + b->sides[e].y * t;
                    normal[2] = a->sides[e].z * s + b->sides[e].z * t;
                }
                if (SHAPE & EMT_EMITTER::SHAPE_COLOR) {
                    blendColor(reinterpret_cast<EmColor32*>(vertex->bytes + V::COLOR), a->colors[e], b->colors[e], s, t);
                }
                if (SHAPE & EMT_EMITTER::SHAPE_UV0) {
                    float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV0);
                    uv[0] = a->uvs[e].x;
                    uv[1] = a->uvs[e].y * s + b->uvs[e].y * t;
                }
                if (SHAPE & EMT_EMITTER::SHAPE_UV1) {
                    float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV1);
                    uv[0] = a->uvs[e].z;
                    uv[1] = a->uvs[e].w * s + b->uvs[e].w * t;
                }
                if (SHAPE & EMT_EMITTER::SHAPE_TANGENT) {
                    EmVector tangent = a->tangents[e] + scale(b->tangents[e] - a->tangents[e], t);
                    normalize(tangent);
                    store(vertex->bytes + V::TANGENT, tangent.x * sign, tangent.y * sign, tangent.z * sign);
                }
                ++vertex;
            }
        }
    }
    const EmTraceNode* node = emitter->GetNode(last);
    for (int e = 0; e < 2; ++e) {
        store(vertex->bytes, node->edges[e].x, node->edges[e].y, node->edges[e].z);
        if (SHAPE & EMT_EMITTER::SHAPE_NORMAL) {
            store(vertex->bytes + V::NORMAL, node->sides[e].x, node->sides[e].y, node->sides[e].z);
        }
        if (SHAPE & EMT_EMITTER::SHAPE_COLOR) {
            const EmVector& c = node->colors[e];
            EmColor32* color = reinterpret_cast<EmColor32*>(vertex->bytes + V::COLOR);
            const unsigned int r = static_cast<unsigned int>(c.x * 255.0f);
            const unsigned int g = static_cast<unsigned int>(c.y * 255.0f);
            const unsigned int b = static_cast<unsigned int>(c.z * 255.0f);
            const unsigned int a = static_cast<unsigned int>(c.w * 255.0f);
            color->SetR(r < 255 ? r : 255u);
            color->SetG(g < 255 ? g : 255u);
            color->SetB(b < 255 ? b : 255u);
            color->SetA(a < 255 ? a : 255u);
        }
        if (SHAPE & EMT_EMITTER::SHAPE_UV0) {
            float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV0);
            uv[0] = node->uvs[e].x;
            uv[1] = node->uvs[e].y;
        }
        if (SHAPE & EMT_EMITTER::SHAPE_UV1) {
            float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV1);
            uv[0] = node->uvs[e].z;
            uv[1] = node->uvs[e].w;
        }
        if (SHAPE & EMT_EMITTER::SHAPE_TANGENT) {
            store(vertex->bytes + V::TANGENT, node->tangents[e].x * sign, node->tangents[e].y * sign,
                  node->tangents[e].z * sign);
        }
        ++vertex;
    }
}

// Sweeps the outline of the emitter along the nodes.
template <int SHAPE>
void EmTraceEngine::buildCurvedStrip(unsigned char* out, const EmTraceEmitter* emitter) {
    typedef Vertex<SHAPE> V;
    V* vertex = reinterpret_cast<V*>(out);
    if (emitter->m_count < 2) return;
    const int last = emitter->m_count - 1;
    const int divisions = emitter->m_data->divisions + 1;
    const int points = emitter->m_data->node.sides + 1;
    const float step = 1.0f / divisions;
    const float point_step = 1.0f / emitter->m_data->node.sides;
    const int around = (emitter->m_flags & EmTraceEmitter::FLAG_UV_AROUND) != 0;
    const float sign = emitter->m_flags & EmTraceEmitter::FLAG_MIRRORED ? -1.0f : 1.0f;
    EmTraceSection section;
    for (int i = 0; i < last;) {
        const EmTraceNode* a = emitter->GetNode(i);
        const EmTraceNode* b = emitter->GetNode(++i);
        section.position = a->position - a->tangents[0];
        for (int j = 0; j < divisions; ++j) {
            const float t = j * step;
            const float s = 1.0f - t;
            EmVector uvs[2];
            EmVector colors[2];
            for (int e = 0; e < 2; ++e) {
                if (SHAPE & (EMT_EMITTER::SHAPE_UV0 | EMT_EMITTER::SHAPE_UV1)) {
                    uvs[e].x = a->uvs[e].x;
                    uvs[e].y = a->uvs[e].y * s + b->uvs[e].y * t;
                    uvs[e].z = a->uvs[e].z;
                    uvs[e].w = a->uvs[e].w * s + b->uvs[e].w * t;
                }
                if (SHAPE & EMT_EMITTER::SHAPE_COLOR) {
                    const float color_s = positive(s);
                    const float color_t = positive(t);
                    const EmVector from = a->colors[e];
                    const EmVector to = b->colors[e];
                    colors[e] = EmVector(from.x * color_s + to.x * color_t, from.y * color_s + to.y * color_t,
                                         from.z * color_s + to.z * color_t, from.w * color_s + to.w * color_t);
                }
            }
            calcSection(&section, a, b, emitter->m_data->GetWeights(j));
            for (int k = 0; k < points; ++k) {
                const float* point = emitter->m_data->GetPoint(k);
                // How far the point is across the strip and along the outline.
                const float across[2] = {(1.0f - point[1]) * 0.5f, k * point_step};
                const EmVector position =
                    section.position + scale(section.up, point[1]) + scale(section.side, point[0]);
                store(vertex->bytes, position.x, position.y, position.z);
                if (SHAPE & EMT_EMITTER::SHAPE_NORMAL) {
                    EmVector normal = position - section.position;
                    normalize(normal);
                    store(vertex->bytes + V::NORMAL, normal.x, normal.y, normal.z);
                }
                if (SHAPE & EMT_EMITTER::SHAPE_COLOR) {
                    blendColor(reinterpret_cast<EmColor32*>(vertex->bytes + V::COLOR), colors[0], colors[1],
                               1.0f - across[0], across[0]);
                }
                const float u = across[around];
                if (SHAPE & EMT_EMITTER::SHAPE_UV0) {
                    float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV0);
                    uv[0] = uvs[0].x * (1.0f - u) + uvs[1].x * u;
                    uv[1] = uvs[0].y;
                }
                if (SHAPE & EMT_EMITTER::SHAPE_UV1) {
                    float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV1);
                    uv[0] = uvs[0].z * (1.0f - u) + uvs[1].z * u;
                    uv[1] = uvs[0].w;
                }
                if (SHAPE & EMT_EMITTER::SHAPE_TANGENT) {
                    store(vertex->bytes + V::TANGENT, section.direction.x * sign, section.direction.y * sign,
                          section.direction.z * sign);
                }
                ++vertex;
            }
        }
    }
    const EmTraceNode* node = emitter->GetNode(last);
    calcSection(&section, node);
    for (int k = 0; k < points; ++k) {
        const float* point = emitter->m_data->GetPoint(k);
        const float across[2] = {(1.0f - point[1]) * 0.5f, k * point_step};
        const EmVector position = section.position + scale(section.up, point[1]) + scale(section.side, point[0]);
        store(vertex->bytes, position.x, position.y, position.z);
        if (SHAPE & EMT_EMITTER::SHAPE_NORMAL) {
            EmVector normal = position - node->position;
            normalize(normal);
            store(vertex->bytes + V::NORMAL, normal.x, normal.y, normal.z);
        }
        if (SHAPE & EMT_EMITTER::SHAPE_COLOR) {
            blendColor(reinterpret_cast<EmColor32*>(vertex->bytes + V::COLOR), node->colors[0], node->colors[1],
                       1.0f - across[0], across[0]);
        }
        const float u = across[around];
        if (SHAPE & EMT_EMITTER::SHAPE_UV0) {
            float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV0);
            uv[0] = node->uvs[0].x * (1.0f - u) + node->uvs[1].x * u;
            uv[1] = node->uvs[0].y;
        }
        if (SHAPE & EMT_EMITTER::SHAPE_UV1) {
            float* uv = reinterpret_cast<float*>(vertex->bytes + V::UV1);
            uv[0] = node->uvs[0].z * (1.0f - u) + node->uvs[1].z * u;
            uv[1] = node->uvs[0].w;
        }
        if (SHAPE & EMT_EMITTER::SHAPE_TANGENT) {
            store(vertex->bytes + V::TANGENT, section.direction.x * sign, section.direction.y * sign,
                  section.direction.z * sign);
        }
        ++vertex;
    }
}

// One triangle strip per outline: pairs of a point and the same point of the next section.
void EmTraceEngine::buildCurvedIndices(unsigned short* index, const EmTraceEmitter* emitter) {
    const unsigned short segments = emitter->m_count - 1;
    const unsigned short divisions = emitter->m_data->divisions + 1;
    const unsigned short points = emitter->m_data->node.sides + 1;
    for (unsigned short i = 0; i < segments; ++i) {
        for (unsigned short j = 0; j < divisions; ++j) {
            const unsigned short base = (i * divisions + j) * points;
            for (unsigned short k = 0; k < points; ++k) {
                const unsigned short first = k % points + base;
                *index++ = first;
                *index++ = first + points;
            }
        }
    }
}

void EmTraceEngine::blendColor(EmColor32* out, const EmVector& a, const EmVector& b, float weight_a,
                               float weight_b) {
    const unsigned int alpha = static_cast<unsigned int>((a.w * weight_a + b.w * weight_b) * 255.0f);
    const unsigned int blue = static_cast<unsigned int>((a.z * weight_a + b.z * weight_b) * 255.0f);
    const unsigned int green = static_cast<unsigned int>((a.y * weight_a + b.y * weight_b) * 255.0f);
    const unsigned int red = static_cast<unsigned int>((a.x * weight_a + b.x * weight_b) * 255.0f);
    out->SetR(red < 255 ? red : 255u);
    out->SetG(green < 255 ? green : 255u);
    out->SetB(blue < 255 ? blue : 255u);
    out->SetA(alpha < 255 ? alpha : 255u);
}

// The section at a node.
void EmTraceEngine::calcSection(EmTraceSection* out, const EmTraceNode* node) {
    out->direction = node->tangents[0];
    normalize(out->direction);
    out->up = EmVector(-node->direction.x, -node->direction.y, -node->direction.z, -node->direction.w);
    out->side = cross(out->direction, out->up);
    out->position = node->position;
    out->up = scale(out->up, node->params.x);
    out->side = scale(out->side, node->params.x);
}

// A section between two nodes; out has the one before it.
void EmTraceEngine::calcSection(EmTraceSection* out, const EmTraceNode* a, const EmTraceNode* b, const float* weights) {
    const EmVector previous = out->position;
    out->position = interpolate(a->position, b->position, a->tangents[0], b->tangents[0], weights);
    out->direction = out->position - previous;
    normalize(out->direction);
    const EmVector up = interpolate(a->edges[0], b->edges[0], a->tangents[0], b->tangents[0], weights) - out->position;
    out->up = up;
    const float width = length(up);
    normalize(out->up);
    out->side = cross(out->direction, out->up);
    out->up = scale(out->up, width);
    out->side = scale(out->side, width);
}

template <int SHAPE>
void EmTraceEngine::drawStrip(EmDrawContext* context, EmTraceEmitter* emitter) {
    const unsigned int count = ((emitter->m_count - 1) * emitter->m_data->divisions + emitter->m_count) * 2;
    void* vertices = allocBuffer(context, count * Vertex<SHAPE>::SIZE, 8);
    buildStrip<SHAPE>(static_cast<unsigned char*>(vertices), emitter);
    applyVertexDeclaration(context, Declaration<SHAPE>::INDEX);
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = 0x240006;  // GE::DeviceBase::DrawDirect
    cmd[1] = kTriangleStrip;
    cmd[2] = count - 2;
    cmd[3] = 0;
    cmd[4] = Vertex<SHAPE>::SIZE;
    cmd[5] = reinterpret_cast<unsigned long long>(vertices);
}

template <int SHAPE>
void EmTraceEngine::drawCurvedStrip(EmDrawContext* context, EmTraceEmitter* emitter) {
    const int sections = (emitter->m_count - 1) * emitter->m_data->divisions + emitter->m_count;
    const int points = emitter->m_data->node.sides + 1;
    const unsigned int vertex_count = points * sections;
    const unsigned int index_count = (sections * 2 - 2) * points;
    void* vertices = allocBuffer(context, vertex_count * Vertex<SHAPE>::SIZE, 16);
    buildCurvedStrip<SHAPE>(static_cast<unsigned char*>(vertices), emitter);
    void* indices = allocBuffer(context, index_count * sizeof(unsigned short), 16);
    buildCurvedIndices(static_cast<unsigned short*>(indices), emitter);
    applyVertexDeclaration(context, Declaration<SHAPE>::INDEX);
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(8, 8);
    cmd[0] = 0x250008;  // GE::DeviceBase::DrawIndexedDirect
    cmd[1] = kTriangleStrip;
    cmd[2] = index_count - 2;
    cmd[3] = 0;
    cmd[4] = Vertex<SHAPE>::SIZE;
    cmd[5] = vertex_count;
    cmd[6] = reinterpret_cast<unsigned long long>(indices);
    cmd[7] = reinterpret_cast<unsigned long long>(vertices);
}

#define TRACE_SHAPE(SHAPE)                                                                    \
    template void EmTraceEngine::drawStrip<SHAPE>(EmDrawContext*, EmTraceEmitter*);           \
    template void EmTraceEngine::drawCurvedStrip<SHAPE>(EmDrawContext*, EmTraceEmitter*);

TRACE_SHAPE(0x01)  // DebugDrawTrace
TRACE_SHAPE(0x41)
TRACE_SHAPE(0x45)
TRACE_SHAPE(0x4d)
TRACE_SHAPE(0x43)
TRACE_SHAPE(0x47)
TRACE_SHAPE(0x4f)
TRACE_SHAPE(0xc7)
TRACE_SHAPE(0xcf)

}  // namespace Eva
}  // namespace XG
