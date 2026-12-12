#include "Eva/EmDrawUtil.h"
#include <math.h>
#include <string.h>
#include "Eva/EmMaterial.h"

namespace XG {
namespace Eva {

EmMatrix* MultiplyMatrix(EmMatrix* dst, const EmMatrix* src);  // sub_18000f8e0, see Eva/EmSpriteWork.h

namespace {

enum {
    CMD_DRAW_DIRECT = 0x24,
    CMD_DRAW_INDEXED_DIRECT = 0x25,
    CMD_INPUT_LAYOUT = 0x2a,
};

enum {
    PRIM_LINE_LIST = 2,
    PRIM_LINE_STRIP = 3,
    PRIM_TRIANGLE_STRIP = 5,
};

struct VertexPC {
    float x, y, z;
    unsigned int color;
};

struct VertexPT {
    float x, y, z;
    float u, v;
};

struct VertexPCT {
    float x, y, z;
    unsigned int color;
    float u, v;
};

// Technique and vertex declaration of each EmDUtilVertexType.
const int s_technique[] = {5, 50, 52, 56};
const int s_vertex_decl[] = {0, 1, 2, 4};

const unsigned short s_pyramid_index[16] = {0, 1, 0, 2, 0, 3, 0, 4, 1, 2, 2, 3, 3, 4, 4, 1};
const unsigned short s_cube_index[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
const unsigned short s_bone_index[24] = {0, 2, 0, 3, 0, 4, 0, 5, 1, 2, 1, 3, 1, 4, 1, 5, 2, 3, 3, 4, 4, 5, 5, 2};

// GE::DeviceBase and EmShaderContext bodies, inlined here by LTCG.
inline void* allocBuffer(GE::DeviceBase* device, unsigned int size) {
    GE::CmdUnit* unit = device->m_command_list;
    if (!unit) return 0;
    return unit->AllocateBuffer(size, 16);
}

inline void drawDirect(GE::DeviceBase* device, unsigned int type, unsigned int count, const void* data,
                       unsigned int stride) {
    unsigned long long* cmd = device->m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_DRAW_DIRECT << 16) | 6;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

inline void drawIndexedDirect(GE::DeviceBase* device, unsigned int type, unsigned int count,
                              const unsigned short* indices, const void* vertices, unsigned int vertex_count,
                              unsigned int stride) {
    unsigned long long* cmd = device->m_command_list->Allocate(8, 8);
    cmd[0] = (CMD_DRAW_INDEXED_DIRECT << 16) | 8;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = vertex_count;
    cmd[6] = reinterpret_cast<unsigned long long>(indices);
    cmd[7] = reinterpret_cast<unsigned long long>(vertices);
}

inline void setInputLayout(EmDrawContext* context, GE::InputLayout* layout) {
    if (!layout) return;
    layout->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_INPUT_LAYOUT << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(layout);
}

// Bodies of EmTechniqueContainer::ApplyTechnique and EmVsDeclContainer::
// ApplyVertexDeclaration. instance selects an instanced variant of the
// declaration, -1 the plain one.
inline void applyTechnique(EmTechniqueContainer* container, EmDrawContext* context, int index) {
    container->m_techniques[index]->ApplyTechnique(context);
}

inline void applyVertexDeclaration(EmVsDeclContainer* container, EmDrawContext* context, int index, int instance) {
    const EmVertexDeclaration* declaration = container->m_decls[static_cast<unsigned int>(index)];
    GE::InputLayout* layout;
    if (instance == -1) {
        layout = declaration->m_layout;
    } else {
        if (instance < 0 || static_cast<unsigned long long>(instance) >= declaration->m_instanced.size()) return;
        layout = declaration->m_instanced[instance];
    }
    setInputLayout(context, layout);
}

inline void setWorldMatrix(EmShaderContext& shader, const EmMatrix& m) {
    shader.m_matrix_dirty |= EmShaderContext::DIRTY_WORLD_VIEW | EmShaderContext::DIRTY_WVP;
    shader.m_world = m;
}

inline void addTo(EmVector& p, const EmVector& v) { p.v = _mm_add_ps(p.v, v.v); }

// By reference: with value parameters the factor 2 folds into an addition.
inline float lerp(const float& a, const float& b, const float& t) { return a + (b - a) * t; }

inline EmVector scale(const EmVector& v, float s) {
    EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(s));
    return r;
}

inline float length(const EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }

inline void normalize(EmVector& v) {
    float len = length(v);
    if (len != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
}

// A vector perpendicular to the unit vector n.
inline EmVector perpendicular(const EmVector& n) {
    EmVector p;
    if (n.y == 0.0f && n.z == 0.0f) {
        p.y = 1.0f;
        p.z = 0.0f;
    } else {
        p.z = -n.y;
        p.y = n.z;
    }
    p.x = 0.0f;
    p.w = 0.0f;
    return p;
}

inline EmVector cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline void setVertex(VertexPC& v, float x, float y, float z, unsigned int color) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.color = color;
}

inline void setVertex(VertexPC& v, const EmVector& p, unsigned int color) { setVertex(v, p.x, p.y, p.z, color); }

inline void setVertex(VertexPT& v, float x, float y, float z, float tu, float tv) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.u = tu;
    v.v = tv;
}

inline void setVertex(VertexPCT& v, float x, float y, float z, unsigned int color, float tu, float tv) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.color = color;
    v.u = tu;
    v.v = tv;
}

}  // namespace

void EmDrawUtil::SetScreenSize(EmDrawContext* context, unsigned int width, unsigned int height) {
    context->m_shader_context.SetScreenSize2D(width, height);
}

void EmDrawUtil::GetScreenSize(EmDrawContext* context, unsigned int& width, unsigned int& height) {
    width = context->m_shader_context.m_screen_width;
    height = context->m_shader_context.m_screen_height;
}

void EmDrawUtil::SetShader(EmDrawContext* context, EmDUtilVertexType type) {
    context->m_shader_context.ApplyFixProjXEnable();
    applyTechnique(EmTechniqueContainer::GetInstance(), context, s_technique[type]);
}

void EmDrawUtil::SetVertexDeclaration(EmDrawContext* context, EmDUtilVertexType type) {
    applyVertexDeclaration(EmVsDeclContainer::GetInstance(), context, s_vertex_decl[type], -1);
}

__declspec(noinline) void EmDrawUtil::ApplyMatrix(EmDrawContext* context, int use_world, const EmMatrix* matrix) {
    EmShaderContext& shader = context->m_shader_context;
    EmMatrix world = shader.m_world;
    EmMatrix base = use_world ? world : EmMathConst::mIdentity;
    EmMatrix m;
    EmMatrix result;
    if (matrix) {
        m = *matrix;
        result = *MultiplyMatrix(&m, &base);
    } else {
        result = base;
    }
    setWorldMatrix(shader, result);
    shader.GetWVPTranspose(m);
    shader.m_device->SetVertexShaderConstantFloat(0, m.m[0], 4);
    setWorldMatrix(shader, world);
}

void EmDrawUtil::ApplyMatrix2D(EmDrawContext* context) {
    EmShaderContext& shader = context->m_shader_context;
    EmMatrix m = shader.m_matrix_2d;
    shader.m_device->SetVertexShaderConstantFloat(0, m.m[0], 4);
}

// 3D ----------------------------------------------------------------------------

void EmDrawUtil::DrawAxes(EmDrawContext* context, const EmMatrix& matrix, float length) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, &matrix);
    DrawAxesBase(context, length);
}

void EmDrawUtil::DrawAxesBase(EmDrawContext* context, float length) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 6 * sizeof(VertexPC)));
    setVertex(v[0], 0.0f, 0.0f, 0.0f, 0xffff0000);
    setVertex(v[1], length, 0.0f, 0.0f, 0xffff0000);
    setVertex(v[2], 0.0f, 0.0f, 0.0f, 0xff00ff00);
    setVertex(v[3], 0.0f, length, 0.0f, 0xff00ff00);
    setVertex(v[4], 0.0f, 0.0f, 0.0f, 0xff0000ff);
    setVertex(v[5], 0.0f, 0.0f, length, 0xff0000ff);
    drawDirect(device, PRIM_LINE_LIST, 3, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawGrid(EmDrawContext* context, const EmMatrix& matrix, unsigned int count, float step,
                          unsigned int color, unsigned int axis_color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, &matrix);
    DrawGridBase(context, count, step, color, axis_color);
}

void EmDrawUtil::DrawGridBase(EmDrawContext* context, unsigned int count, float step, unsigned int color,
                              unsigned int axis_color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    if (count < 1) return;
    unsigned int vertices = count * 8 + 4;
    if (vertices > 0xffff) return;
    VertexPC* buffer = static_cast<VertexPC*>(allocBuffer(device, vertices * sizeof(VertexPC)));
    float size = count * step;
    float z = -size;
    float x = -size;
    float min_z = -size;
    float min_x = -size;
    float end = -z;
    VertexPC* v = buffer;
    for (int i = -static_cast<int>(count); i < static_cast<int>(count + 1); i++) {
        unsigned int c = i ? color : axis_color;
        setVertex(*v++, x, 0.0f, min_z, c);
        setVertex(*v++, x, 0.0f, end, c);
        setVertex(*v++, min_x, 0.0f, z, c);
        setVertex(*v++, end, 0.0f, z, c);
        x += step;
        z += step;
    }
    drawDirect(device, PRIM_LINE_LIST, vertices >> 1, buffer, sizeof(VertexPC));
}

void EmDrawUtil::DrawPlaneGrid(EmDrawContext* context, const EmVector& axis_a, const EmVector& axis_b,
                               const EmVector& center, int count_a, int count_b, unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawPlaneGridBase(context, axis_a, axis_b, center, count_a, count_b, color);
}

void EmDrawUtil::DrawPlaneGridBase(EmDrawContext* context, const EmVector& axis_a, const EmVector& axis_b,
                                   const EmVector& center, int count_a, int count_b, unsigned int color) {
    if (count_a < 1) {
        count_a = 1;
    } else if (count_a > 256) {
        count_a = 256;
    }
    if (count_b < 1) {
        count_b = 1;
    } else if (count_b > 256) {
        count_b = 256;
    }
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    unsigned int lines = count_a + count_b + 2;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, lines * 2 * sizeof(VertexPC)));
    for (int i = 0; i <= count_a; i++) {
        EmVector p = center;
        addTo(p, scale(axis_a, lerp(-1.0f, 1.0f, i * (1.0f / count_a))));
        setVertex(v[i * 2], p - axis_b, color);
        setVertex(v[i * 2 + 1], axis_b + p, color);
    }
    const int base = count_a * 2 + 2;
    for (int i = 0; i <= count_b; i++) {
        EmVector p = center;
        addTo(p, scale(axis_b, lerp(-1.0f, 1.0f, i * (1.0f / count_b))));
        setVertex(v[base + i * 2], p - axis_a, color);
        setVertex(v[base + i * 2 + 1], axis_a + p, color);
    }
    drawDirect(device, PRIM_LINE_LIST, lines, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawBox(EmDrawContext* context, const EmVector& center, float sx, float sy, float sz,
                         unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawBoxBase(context, center, sx, sy, sz, color);
}

void EmDrawUtil::DrawBoxBase(EmDrawContext* context, const EmVector& center, float sx, float sy, float sz,
                             unsigned int color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    float x0 = center.x - sx * 0.5f, y0 = center.y - sy * 0.5f, z0 = center.z - sz * 0.5f;
    float x1 = center.x + sx * 0.5f, y1 = center.y + sy * 0.5f, z1 = center.z + sz * 0.5f;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 24 * sizeof(VertexPC)));
    // Vertical edges.
    setVertex(v[0], x0, y0, z1, color);
    setVertex(v[1], x0, y1, z1, color);
    setVertex(v[2], x1, y0, z1, color);
    setVertex(v[3], x1, y1, z1, color);
    setVertex(v[4], x0, y0, z0, color);
    setVertex(v[5], x0, y1, z0, color);
    setVertex(v[6], x1, y0, z0, color);
    setVertex(v[7], x1, y1, z0, color);
    // Bottom.
    setVertex(v[8], x0, y0, z1, color);
    setVertex(v[9], x1, y0, z1, color);
    setVertex(v[10], x1, y0, z1, color);
    setVertex(v[11], x1, y0, z0, color);
    setVertex(v[12], x1, y0, z0, color);
    setVertex(v[13], x0, y0, z0, color);
    setVertex(v[14], x0, y0, z0, color);
    setVertex(v[15], x0, y0, z1, color);
    // Top.
    setVertex(v[16], x0, y1, z1, color);
    setVertex(v[17], x1, y1, z1, color);
    setVertex(v[18], x1, y1, z1, color);
    setVertex(v[19], x1, y1, z0, color);
    setVertex(v[20], x1, y1, z0, color);
    setVertex(v[21], x0, y1, z0, color);
    setVertex(v[22], x0, y1, z0, color);
    setVertex(v[23], x0, y1, z1, color);
    drawDirect(device, PRIM_LINE_LIST, 12, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawCube(EmDrawContext* context, const EmMatrix& matrix, unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, &matrix);
    DrawCubeBase(context, matrix, color);
}

void EmDrawUtil::DrawCube(EmDrawContext* context, const EmVector& position, const EmVector& scale,
                          unsigned int color) {
    EmMatrix m = EmMathConst::mIdentity;
    m.m[0][0] = scale.x;
    m.m[1][1] = scale.y;
    m.m[2][2] = scale.z;
    m.m[3][0] = position.x;
    m.m[3][1] = position.y;
    m.m[3][2] = position.z;
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, &m);
    DrawCubeBase(context, m, color);
}

// The corners are the unit cube; the matrix was applied by ApplyMatrix.
void EmDrawUtil::DrawCubeBase(EmDrawContext* context, const EmMatrix&, unsigned int color) {
    const VertexPC corners[8] = {
        {-1.0f, -1.0f, -1.0f, color}, {1.0f, -1.0f, -1.0f, color}, {1.0f, -1.0f, 1.0f, color},
        {-1.0f, -1.0f, 1.0f, color},  {-1.0f, 1.0f, -1.0f, color}, {1.0f, 1.0f, -1.0f, color},
        {1.0f, 1.0f, 1.0f, color},    {-1.0f, 1.0f, 1.0f, color},
    };
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    void* vertices = allocBuffer(device, sizeof(corners));
    memcpy(vertices, corners, sizeof(corners));
    void* indices = allocBuffer(device, sizeof(s_cube_index));
    memcpy(indices, s_cube_index, sizeof(s_cube_index));
    drawIndexedDirect(device, PRIM_LINE_LIST, 12, static_cast<unsigned short*>(indices), vertices, 8,
                      sizeof(VertexPC));
}

void EmDrawUtil::DrawLine(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                          unsigned int color_b) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawLineBase(context, a, b, color_a, color_b);
}

void EmDrawUtil::DrawLineBase(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                              unsigned int color_b) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 2 * sizeof(VertexPC)));
    setVertex(v[0], a, color_a);
    setVertex(v[1], b, color_b);
    drawDirect(device, PRIM_LINE_LIST, 1, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawPyramid(EmDrawContext* context, const EmVector& base, const EmVector& dir, float size,
                             unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawPyramidBase(context, base, dir, size, color);
}

void EmDrawUtil::DrawPyramidBase(EmDrawContext* context, const EmVector& base, const EmVector& dir, float size,
                                 unsigned int color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    EmVector n = dir;
    normalize(n);
    EmVector p = perpendicular(n);
    EmVector q = cross(n, p);
    EmVector side_a = scale(p, size);
    EmVector side_b = scale(q, size);
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 5 * sizeof(VertexPC)));
    setVertex(v[0], base + dir, color);
    setVertex(v[1], base + side_a, color);
    setVertex(v[2], base + side_b, color);
    setVertex(v[3], base - side_a, color);
    setVertex(v[4], base - side_b, color);
    void* indices = allocBuffer(device, sizeof(s_pyramid_index));
    memcpy(indices, s_pyramid_index, sizeof(s_pyramid_index));
    drawIndexedDirect(device, PRIM_LINE_LIST, 8, static_cast<unsigned short*>(indices), v, 5, sizeof(VertexPC));
}

void EmDrawUtil::DrawRay(EmDrawContext* context, const EmVector& origin, const EmVector& dir, int normalize,
                         unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawRayBase(context, origin, dir, normalize, color);
}

// A line from origin along dir with an arrowhead stroke at its end.
void EmDrawUtil::DrawRayBase(EmDrawContext* context, const EmVector& origin, const EmVector& dir, int normalize,
                             unsigned int color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 3 * sizeof(VertexPC)));
    setVertex(v[0], origin, color);
    EmVector n = dir;
    ::XG::Eva::normalize(n);
    EmVector d = normalize ? n : dir;
    EmVector p = perpendicular(n);
    ::XG::Eva::normalize(p);
    setVertex(v[1], d + origin, color);
    float len = length(d);
    EmVector back = scale(n, len);
    EmVector side = scale(p, len);
    setVertex(v[2], d + (scale(side, 0.1625f) + scale(back, -0.25f)) + origin, color);
    drawDirect(device, PRIM_LINE_STRIP, 2, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawRing(EmDrawContext* context, const EmVector& center, const EmVector& axis_a,
                          const EmVector& axis_b, unsigned int color, unsigned int division) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawRingBase(context, center, axis_a, axis_b, color, division);
}

void EmDrawUtil::DrawRingBase(EmDrawContext* context, const EmVector& center, const EmVector& axis_a,
                              const EmVector& axis_b, unsigned int color, unsigned int division) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    if (division < 1 || division > 32) return;
    float step = 6.2831855f / division;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, (division + 1) * sizeof(VertexPC)));
    float angle = 0.0f;
    for (unsigned int i = division; i != 0; i--) {
        EmVector b = scale(axis_b, sinf(angle));
        EmVector p = center + scale(axis_a, cosf(angle)) + b;
        setVertex(v[i], p, color);
        angle += step;
    }
    v[0] = v[division];
    drawDirect(device, PRIM_LINE_STRIP, division, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawSphere(EmDrawContext* context, const EmVector& center, float radius, unsigned int color,
                            unsigned int division) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawSphereBase(context, center, radius, color, division);
}

void EmDrawUtil::DrawSphereBase(EmDrawContext* context, const EmVector& center, float radius, unsigned int color,
                                unsigned int division) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    if (division < 1 || division > 32) return;
    EmVector x(radius, 0.0f, 0.0f, 1.0f);
    EmVector y(0.0f, radius, 0.0f, 1.0f);
    EmVector z(0.0f, 0.0f, radius, 1.0f);
    DrawRingBase(context, center, y, z, color, division);
    DrawRingBase(context, center, z, x, color, division);
    DrawRingBase(context, center, x, y, color, division);
}

void EmDrawUtil::DrawCone(EmDrawContext* context, const EmVector& base, const EmVector& dir, float base_radius,
                          float top_radius, unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawConeBase(context, base, dir, base_radius, top_radius, color);
}

// Rings at both ends (when their radius is not zero) and eight side lines.
void EmDrawUtil::DrawConeBase(EmDrawContext* context, const EmVector& base, const EmVector& dir, float base_radius,
                              float top_radius, unsigned int color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    EmVector n = dir;
    normalize(n);
    EmVector p = perpendicular(n);
    normalize(p);
    EmVector q = cross(n, p);
    normalize(q);
    EmVector bottom = base;
    EmVector bottom_a = scale(p, base_radius);
    EmVector bottom_b = scale(q, base_radius);
    if (base_radius != 0.0f) DrawRingBase(context, bottom, bottom_a, bottom_b, color, 8);
    EmVector top = base + dir;
    EmVector top_a = scale(p, top_radius);
    EmVector top_b = scale(q, top_radius);
    if (top_radius != 0.0f) DrawRingBase(context, top, top_a, top_b, color, 8);
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 16 * sizeof(VertexPC)));
    float angle = 0.0f;
    for (int i = 0; i < 8; i++) {
        float s = sinf(angle);
        float c = cosf(angle);
        angle += 0.7853982f;
        setVertex(v[i * 2], bottom + scale(bottom_a, s) + scale(bottom_b, c), color);
        setVertex(v[i * 2 + 1], top + scale(top_a, s) + scale(top_b, c), color);
    }
    drawDirect(device, PRIM_LINE_LIST, 8, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawCone(EmDrawContext* context, const EmMatrix& matrix, float base_radius, float top_radius,
                          unsigned int color) {
    EmVector base = matrix.Row(3);
    EmVector dir = matrix.Row(1);
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawConeBase(context, base, dir, base_radius, top_radius, color);
}

void EmDrawUtil::DrawTriangle(EmDrawContext* context, const EmVector& a, const EmVector& b, const EmVector& c,
                              unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawTriangleBase(context, a, b, c, color);
}

void EmDrawUtil::DrawTriangleBase(EmDrawContext* context, const EmVector& a, const EmVector& b, const EmVector& c,
                                  unsigned int color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 4 * sizeof(VertexPC)));
    setVertex(v[0], a, color);
    setVertex(v[1], b, color);
    setVertex(v[2], c, color);
    setVertex(v[3], a, color);
    drawDirect(device, PRIM_LINE_STRIP, 3, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawBone(EmDrawContext* context, const EmVector& head, const EmVector& tail, unsigned int color) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, nullptr);
    DrawBoneBase(context, head, tail, color);
}

// An octahedron from head to tail, widest a fifth of the way along.
void EmDrawUtil::DrawBoneBase(EmDrawContext* context, const EmVector& head, const EmVector& tail,
                              unsigned int color) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    EmVector n = tail - head;
    float width = length(n) * 0.1f;
    normalize(n);
    EmVector p = perpendicular(n);
    normalize(p);
    EmVector q = cross(n, p);
    normalize(q);
    EmVector side_a = scale(p, width);
    EmVector side_b = scale(q, width);
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 6 * sizeof(VertexPC)));
    void* indices = allocBuffer(device, sizeof(s_bone_index));
    memcpy(indices, s_bone_index, sizeof(s_bone_index));
    EmVector mid = scale(head, 0.8f) + scale(tail, 0.2f);
    setVertex(v[0], head, color);
    setVertex(v[1], tail, color);
    setVertex(v[2], mid + side_a, color);
    setVertex(v[3], mid + side_b, color);
    setVertex(v[4], mid - side_a, color);
    setVertex(v[5], mid - side_b, color);
    drawIndexedDirect(device, PRIM_LINE_LIST, 12, static_cast<unsigned short*>(indices), v, 6, sizeof(VertexPC));
}

void EmDrawUtil::DrawBone(EmDrawContext* context, const EmMatrix& matrix, float length, unsigned int color) {
    static const EmVector s_head = EmMathConst::vW;
    static const EmVector s_axis = EmMathConst::vX;
    EmVector tail = s_head + scale(s_axis, length);
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix(context, 0, &matrix);
    DrawBoneBase(context, s_head, tail, color);
}

// 2D ----------------------------------------------------------------------------

void EmDrawUtil::DrawLine2D(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                            unsigned int color_b, float z) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix2D(context);
    DrawLine2DBase(context, a, b, color_a, color_b, z);
}

void EmDrawUtil::DrawLine2DBase(EmDrawContext* context, const EmVector& a, const EmVector& b, unsigned int color_a,
                                unsigned int color_b, float z) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 2 * sizeof(VertexPC)));
    setVertex(v[0], a.x, a.y, z, color_a);
    setVertex(v[1], b.x, b.y, z, color_b);
    drawDirect(device, PRIM_LINE_LIST, 1, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawRect2D(EmDrawContext* context, const EmRectFloat& rect, unsigned int color, float z) {
    EmRectColor c = {color, color, color, color};
    DrawRect2D(context, rect, c, z);
}

void EmDrawUtil::DrawRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color, float z) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix2D(context);
    DrawRect2DBase(context, rect, color, z);
}

void EmDrawUtil::DrawRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color,
                                float z) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 5 * sizeof(VertexPC)));
    setVertex(v[0], rect.left, rect.top, z, color.left_top);
    setVertex(v[1], rect.right, rect.top, z, color.right_top);
    setVertex(v[2], rect.right, rect.bottom, z, color.right_bottom);
    setVertex(v[3], rect.left, rect.bottom, z, color.left_bottom);
    setVertex(v[4], rect.left, rect.top, z, color.left_top);
    drawDirect(device, PRIM_LINE_STRIP, 4, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, unsigned int color, float z) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix2D(context);
    EmRectColor c = {color, color, color, color};
    DrawFillRect2D(context, rect, c, z);
}

void EmDrawUtil::DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color,
                                float z) {
    SetShader(context, EMDU_VERTEX_PC);
    SetVertexDeclaration(context, EMDU_VERTEX_PC);
    ApplyMatrix2D(context);
    DrawFillRect2DBase(context, rect, color, z);
}

void EmDrawUtil::DrawFillRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectColor& color,
                                    float z) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    if (!device) return;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 4 * sizeof(VertexPC)));
    setVertex(v[0], rect.left, rect.top, z, color.left_top);
    setVertex(v[1], rect.right, rect.top, z, color.right_top);
    setVertex(v[2], rect.left, rect.bottom, z, color.left_bottom);
    setVertex(v[3], rect.right, rect.bottom, z, color.right_bottom);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPC));
}

void EmDrawUtil::DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv, float z) {
    SetShader(context, EMDU_VERTEX_PT);
    SetVertexDeclaration(context, EMDU_VERTEX_PT);
    ApplyMatrix2D(context);
    DrawFillRect2DBase(context, rect, uv, z);
}

void EmDrawUtil::DrawFillRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv,
                                    float z) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    VertexPT* v = static_cast<VertexPT*>(allocBuffer(device, 4 * sizeof(VertexPT)));
    setVertex(v[0], rect.left, rect.top, z, uv.left, uv.top);
    setVertex(v[1], rect.right, rect.top, z, uv.right, uv.top);
    setVertex(v[2], rect.left, rect.bottom, z, uv.left, uv.bottom);
    setVertex(v[3], rect.right, rect.bottom, z, uv.right, uv.bottom);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPT));
}

void EmDrawUtil::DrawFillRect2D(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv,
                                const EmRectColor& color, float z) {
    SetShader(context, EMDU_VERTEX_PCT);
    SetVertexDeclaration(context, EMDU_VERTEX_PCT);
    ApplyMatrix2D(context);
    DrawFillRect2DBase(context, rect, uv, color, z);
}

void EmDrawUtil::DrawFillRect2DBase(EmDrawContext* context, const EmRectFloat& rect, const EmRectFloat& uv,
                                    const EmRectColor& color, float z) {
    GE::DeviceBase* device = &context->m_ge_device_context.m_device;
    VertexPCT* v = static_cast<VertexPCT*>(allocBuffer(device, 4 * sizeof(VertexPCT)));
    setVertex(v[0], rect.left, rect.top, z, color.left_top, uv.left, uv.top);
    setVertex(v[1], rect.right, rect.top, z, color.right_top, uv.right, uv.top);
    setVertex(v[2], rect.left, rect.bottom, z, color.left_bottom, uv.left, uv.bottom);
    setVertex(v[3], rect.right, rect.bottom, z, color.right_bottom, uv.right, uv.bottom);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPCT));
}

void EmDrawUtil::DrawFullScreenRect2D(EmDrawContext* context, unsigned int color, float z) {
    EmRectColor c = {color, color, color, color};
    unsigned int width, height;
    GetScreenSize(context, width, height);
    EmRectFloat rect = {0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)};
    DrawFillRect2D(context, rect, c, z);
}

void EmDrawUtil::DrawFullScreenRect2D(EmDrawContext* context, const EmRectColor& color, float z) {
    unsigned int width, height;
    GetScreenSize(context, width, height);
    EmRectFloat rect = {0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)};
    DrawFillRect2D(context, rect, color, z);
}

void EmDrawUtil::DrawFullScreenRect2D(EmDrawContext* context, const EmRectFloat& uv, float z) {
    unsigned int width, height;
    GetScreenSize(context, width, height);
    EmRectFloat rect = {0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)};
    DrawFillRect2DBase(context, rect, uv, z);
}

void EmDrawUtil::DrawFullScreenRect2D(EmDrawContext* context, const EmRectFloat& uv, const EmRectColor& color,
                                      float z) {
    unsigned int width, height;
    GetScreenSize(context, width, height);
    EmRectFloat rect = {0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)};
    DrawFillRect2DBase(context, rect, uv, color, z);
}

}  // namespace Eva
}  // namespace XG
