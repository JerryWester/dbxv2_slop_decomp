#include "GE/DrawUtil.h"
#include <math.h>
#include <string.h>
#include <xmmintrin.h>
#include "Eva/EmMath.h"
#include "GE/Resource.h"
#include "XG/Heap.h"



namespace XG {
namespace GE {

// GUESS: success is 1 for CreateTeapot.
static const ErrorCode kCreateOk = static_cast<ErrorCode>(1);

const unsigned int DrawUtil::SEGMENT = 32;

// Row-major matrix the sphere uses (sub_1800ed2b0; not inlined in the original).
struct __declspec(align(16)) Matrix44 {
    Matrix44() {}
    __declspec(noinline) Matrix44 operator*(const Matrix44& b) const;

    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
};

Matrix44 Matrix44::operator*(const Matrix44& b) const {
    Matrix44 r;
    r._11 = _11 * b._11 + _12 * b._21 + _13 * b._31 + _14 * b._41;
    r._12 = _11 * b._12 + _12 * b._22 + _13 * b._32 + _14 * b._42;
    r._13 = _11 * b._13 + _12 * b._23 + _13 * b._33 + _14 * b._43;
    r._14 = _11 * b._14 + _12 * b._24 + _13 * b._34 + _14 * b._44;
    r._21 = _21 * b._11 + _22 * b._21 + _23 * b._31 + _24 * b._41;
    r._22 = _21 * b._12 + _22 * b._22 + _23 * b._32 + _24 * b._42;
    r._23 = _21 * b._13 + _22 * b._23 + _23 * b._33 + _24 * b._43;
    r._24 = _21 * b._14 + _22 * b._24 + _23 * b._34 + _24 * b._44;
    r._31 = _31 * b._11 + _32 * b._21 + _33 * b._31 + _34 * b._41;
    r._32 = _31 * b._12 + _32 * b._22 + _33 * b._32 + _34 * b._42;
    r._33 = _31 * b._13 + _32 * b._23 + _33 * b._33 + _34 * b._43;
    r._34 = _31 * b._14 + _32 * b._24 + _33 * b._34 + _34 * b._44;
    r._41 = _41 * b._11 + _42 * b._21 + _43 * b._31 + _44 * b._41;
    r._42 = _41 * b._12 + _42 * b._22 + _43 * b._32 + _44 * b._42;
    r._43 = _41 * b._13 + _42 * b._23 + _43 * b._33 + _44 * b._43;
    r._44 = _41 * b._14 + _42 * b._24 + _43 * b._34 + _44 * b._44;
    return r;
}

// Rotation by `angle` degrees about the y axis.
inline void rotationY(Matrix44& m, float angle) {
    angle *= 0.017453289f;
    float s = sinf(angle);
    float c = cosf(angle);
    m._11 = c;
    m._13 = s;
    m._33 = c;
    m._31 = -s;
    m._22 = m._44 = 1.0f;
    m._12 = m._14 = m._21 = m._23 = m._24 = m._32 = m._34 = m._41 = m._42 = m._43 = 0.0f;
}

// Rotation by `angle` degrees about the z axis.
inline void rotationZ(Matrix44& m, float angle) {
    angle *= 0.017453289f;
    float s = sinf(angle);
    float c = cosf(angle);
    m._11 = c;
    m._12 = -s;
    m._21 = s;
    m._22 = c;
    m._33 = m._44 = 1.0f;
    m._13 = m._14 = m._23 = m._24 = m._31 = m._32 = m._34 = m._41 = m._42 = m._43 = 0.0f;
}

// sub_1800f01b0. Rotation by `yaw` degrees about y, then `roll` degrees about z.
__declspec(noinline) void MakeSphereRotation(float yaw, float roll, Matrix44* out) {
    Matrix44 ry;
    rotationY(ry, yaw);
    Matrix44 rz;
    rotationZ(rz, roll);
    *out = ry * rz;
}

namespace {

enum {
    CMD_DRAW_INDEXED = 0x21,
    CMD_DRAW_DIRECT = 0x24,
    CMD_DRAW_INDEXED_DIRECT = 0x25,
    CMD_VERTEX_BUFFER = 0x28,
    CMD_INDEX_BUFFER = 0x29,
};

enum {
    PRIM_LINE_LIST = 2,
    PRIM_LINE_STRIP = 3,
    PRIM_TRIANGLE_LIST = 4,
    PRIM_TRIANGLE_STRIP = 5,
};

struct VertexPC {
    float x, y, z;
    Color color;
};

struct VertexPT {
    float x, y, z;
    float u, v;
};

struct VertexPCT {
    float x, y, z;
    Color color;
    float u, v;
};

struct VertexPN {
    float x, y, z;
    float nx, ny, nz;
};

const __m128 kHalf = {0.5f, 0.5f, 0.5f, 0.5f};
const __m128 kUnitX = {1.0f, 0.0f, 0.0f, 0.0f};
const __m128 kUnitY = {0.0f, 1.0f, 0.0f, 0.0f};
const __m128 kUnitZ = {0.0f, 0.0f, 1.0f, 0.0f};

const unsigned short s_pyramid_index[16] = {0, 1, 0, 2, 0, 3, 0, 4, 1, 2, 2, 3, 3, 4, 4, 1};
const unsigned short s_cube_index[24] = {0, 1, 1, 3, 3, 2, 2, 0, 4, 5, 5, 7, 7, 6, 6, 4, 0, 4, 1, 5, 2, 6, 3, 7};
const unsigned short s_mesh_cube_index[36] = {0,  1,  2,  1,  3,  2,  4,  5,  6,  5,  7,  6,  8,  9,  10, 9,  11, 10,
                                              12, 13, 14, 13, 15, 14, 16, 17, 18, 17, 19, 18, 20, 21, 22, 21, 23, 22};

// Shape built by CreateTeapot (0x68; ctor sub_1800f1180, Generate sub_1800f1340).
struct TeapotMesh {
    TeapotMesh();
    int Generate(unsigned int slices, float size);

    unsigned char m_unk00[8];
    unsigned long long* m_vertices_begin;  // 0x08
    unsigned long long* m_vertices_end;    // 0x10
    unsigned char m_unk18[0x20];
    unsigned short* m_indices_begin;       // 0x38
    unsigned short* m_indices_end;         // 0x40
    unsigned char m_unk48[0x20];
};

struct __declspec(align(16)) Float4 {
    float x, y, z, w;
};

// Arrays CreateTeapot fills from the mesh (TeapotShape + 0x20).
struct TeapotArrays {
    Float4* positions;        // 0x00
    Float4* normals;          // 0x08
    unsigned short* indices;  // 0x10
};

struct TeapotBuilder {
    __forceinline TeapotBuilder() : m_mesh(XG_NEW_ALIGNED(16) TeapotMesh) {}
    virtual ~TeapotBuilder();

    void Extract(TeapotArrays* out);  // sub_1800f1e50

    int GetVertexCount() const {
        int count = 0;
        if (m_mesh) count = static_cast<int>(m_mesh->m_vertices_end - m_mesh->m_vertices_begin);
        return count;
    }
    int GetIndexCount() const {
        int count = 0;
        if (m_mesh) count = static_cast<int>(m_mesh->m_indices_end - m_mesh->m_indices_begin);
        return count;
    }

    TeapotMesh* m_mesh;  // 0x08
};

}  // namespace

// The buffers of a shape. The destructor sets one vtable only, so there is no
// class below this one.
class DrawUtil::ShapeData {
public:
    virtual ~ShapeData();

    VertexBuffer* m_vertex_buffer;  // 0x08
    IndexBuffer* m_index_buffer;    // 0x10
    TeapotBuilder* m_builder;       // 0x18
    TeapotArrays m_arrays;          // 0x20

    ShapeData()
        : m_vertex_buffer(nullptr), m_index_buffer(nullptr), m_builder(nullptr) {
        m_arrays.positions = nullptr;
        m_arrays.normals = nullptr;
        m_arrays.indices = nullptr;
    }
};

typedef DrawUtil::ShapeData TeapotShape;

// GUESS: name.
inline void releaseBuffer(Resource* buffer) {
    long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&buffer->m_ref));
    if (count == 0)
        ResourceManager::GetInstancePtr()->Release(buffer);
}

DrawUtil::ShapeData::~ShapeData() {
    if (m_vertex_buffer) {
        releaseBuffer(m_vertex_buffer);
        m_vertex_buffer = nullptr;
    }
    if (m_index_buffer) {
        releaseBuffer(m_index_buffer);
        m_index_buffer = nullptr;
    }
}

namespace {

// GE::DeviceBase bodies, inlined here by LTCG.
inline void* allocBuffer(DeviceWin32Dx11& device, unsigned int size) {
    CmdUnit* unit = device.m_command_list;
    if (!unit) return 0;
    return unit->AllocateBuffer(size, 16);
}

inline void drawDirect(DeviceWin32Dx11& device, unsigned int type, unsigned int count, const void* data,
                       unsigned int stride) {
    unsigned long long* cmd = device.m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_DRAW_DIRECT << 16) | 6;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

inline void drawIndexedDirect(DeviceWin32Dx11& device, unsigned int type, unsigned int count,
                              const unsigned short* indices, const void* vertices, unsigned int vertex_count,
                              unsigned int stride) {
    unsigned long long* cmd = device.m_command_list->Allocate(8, 8);
    cmd[0] = (CMD_DRAW_INDEXED_DIRECT << 16) | 8;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = vertex_count;
    cmd[6] = reinterpret_cast<unsigned long long>(indices);
    cmd[7] = reinterpret_cast<unsigned long long>(vertices);
}

inline void drawIndexed(DeviceWin32Dx11& device, unsigned int type, unsigned int count, unsigned int vertex_count) {
    unsigned long long* cmd = device.m_command_list->Allocate(7, 8);
    cmd[0] = (CMD_DRAW_INDEXED << 16) | 7;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = 0;
    cmd[5] = vertex_count;
    cmd[6] = 0;
}

// SIMD helpers of the original's vector math.
// 16-byte aligned vector of the original's math library.
typedef Eva::EmVector Vec4;

inline __m128 load(const Vector4& v) { return _mm_load_ps(&v.x); }
inline __m128 load(const Vec4& v) { return v.v; }
inline Vec4 store(__m128 m) {
    Vec4 r;
    r.v = m;
    return r;
}
inline const Vector4& asVector(const __m128& v) { return reinterpret_cast<const Vector4&>(v); }
inline float getX(__m128 v) { return _mm_cvtss_f32(v); }
inline float getY(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55)); }
inline float getZ(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa)); }
inline float getW(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xff)); }

inline Vector4 toVector(__m128 v) {
    Vector4 r;
    r.x = getX(v);
    r.y = getY(v);
    r.z = getZ(v);
    r.w = getW(v);
    return r;
}

inline __m128 splat(float s) { return _mm_set1_ps(s); }
inline __m128 neg(__m128 v) { return _mm_sub_ps(_mm_setzero_ps(), v); }

inline Vec4 scale(const Vec4& v, float s) {
    Vec4 r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(s));
    return r;
}
inline const Vec4& asVec4(const Vector4& v) { return reinterpret_cast<const Vec4&>(v); }

inline float dot3(__m128 a, __m128 b) {
    __m128 m = _mm_mul_ps(a, b);
    __m128 t = _mm_shuffle_ps(m, m, 0x99);
    m = _mm_add_ss(m, t);
    m = _mm_add_ss(m, _mm_shuffle_ps(t, t, 0x55));
    return _mm_cvtss_f32(m);
}

// Unit vector, by a Newton step on the reciprocal square root.
inline __m128 normalize(__m128 v) {
    __m128 sq = _mm_mul_ps(v, v);
    __m128 t = _mm_shuffle_ps(sq, sq, 0x99);
    sq = _mm_add_ss(sq, t);
    sq = _mm_add_ss(sq, _mm_shuffle_ps(t, t, 0x55));
    sq = _mm_shuffle_ps(sq, sq, 0);
    __m128 r = _mm_rsqrt_ps(sq);
    __m128 half = kHalf;
    r = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(half, _mm_mul_ps(_mm_mul_ps(sq, half), _mm_mul_ps(r, r))), r), r);
    return _mm_mul_ps(v, r);
}

inline __m128 cross(__m128 a, __m128 b) {
    return _mm_sub_ps(_mm_mul_ps(_mm_shuffle_ps(b, b, 0xd2), _mm_shuffle_ps(a, a, 0xc9)),
                      _mm_mul_ps(_mm_shuffle_ps(b, b, 0xc9), _mm_shuffle_ps(a, a, 0xd2)));
}

// Unit vector of `v` with w cleared.
inline Vector4 normalize3(const Vector4& v) {
    Vector4 t = v;
    t.w = 0.0f;
    return toVector(normalize(load(t)));
}

inline Vec4 perpendicular(const Vec4& n) {
    Vec4 p;
    p.x = 0.0f;
    if (n.y == 0.0f && n.z == 0.0f) {
        p.y = 1.0f;
        p.z = 0.0f;
    } else {
        p.y = n.z;
        p.z = -n.y;
    }
    p.w = 0.0f;
    return p;
}

inline Vec4 normalized(const Vec4& v) {
    __m128 n = normalize(load(v));
    Vec4 r;
    r.x = getX(n);
    r.y = getY(n);
    r.z = getZ(n);
    r.w = getW(n);
    return r;
}

// Unit vector of `v` with w cleared.
inline Vec4 direction(const Vector4& v) {
    Vec4 d;
    _mm_store_ps(&d.x, load(v));
    d.w = 0.0f;
    _mm_store_ps(&d.x, normalize(_mm_load_ps(&d.x)));
    return d;
}

// A copy element by element, as the game makes of the arguments of the cross product.
inline Vec4 elements(const Vec4& v) {
    Vec4 r;
    r.x = v.x;
    r.y = v.y;
    r.z = v.z;
    r.w = v.w;
    return r;
}
inline __m128 cross(const Vec4& a, const Vec4& b) { return cross(a.v, b.v); }


// A vector perpendicular to the unit vector n.
inline Vector4 perpendicular(const Vector4& n) {
    Vector4 p;
    p.x = 0.0f;
    if (n.y == 0.0f && n.z == 0.0f) {
        p.y = 1.0f;
        p.z = 0.0f;
    } else {
        p.y = n.z;
        p.z = -n.y;
    }
    p.w = 0.0f;
    return p;
}

inline Color makeColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
    Color c;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    return c;
}

inline void setVertex(VertexPC& v, float x, float y, float z, Color color) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.color = color;
}

inline void setVertex(VertexPC& v, const Vec4& p, Color color) {
    v.x = p.x;
    v.y = p.y;
    v.z = p.z;
    v.color = color;
}

inline void setVertex(VertexPC& v, __m128 p, Color color) {
    v.x = getX(p);
    v.y = getY(p);
    v.z = getZ(p);
    v.color = color;
}

inline void setVertex(VertexPT& v, float x, float y, float z, float tu, float tv) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.u = tu;
    v.v = tv;
}

inline void setVertex(VertexPCT& v, float x, float y, float z, Color color, float tu, float tv) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.color = color;
    v.u = tu;
    v.v = tv;
}

inline void setVertex(VertexPN& v, const Vec4& p, const __m128& n) {
    v.x = p.x;
    v.y = p.y;
    v.z = p.z;
    v.nx = getX(n);
    v.ny = getY(n);
    v.nz = getZ(n);
}

inline void setVertex(VertexPN& v, const __m128& p, const __m128& n) {
    v.x = getX(p);
    v.y = getY(p);
    v.z = getZ(p);
    v.nx = getX(n);
    v.ny = getY(n);
    v.nz = getZ(n);
}

}  // namespace

void DrawUtil::ReleaseShape(ShapeData* shape) {
    if (shape) delete shape;
}

void DrawUtil::DrawLine(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color) {
    DrawLine(device, a, b, color, color);
}

// The one-color form ignores the device and z it is given (as the original
// does) and goes through the global device with z 0.
void DrawUtil::DrawLine2D(DeviceWin32Dx11&, const Vector4& a, const Vector4& b, Color color, float) {
    DrawLine2D(a, b, color, color, 0.0f);
}

ErrorCode DrawUtil::CreateTeapot(ShapeData*& out, float size, unsigned int slices) {
    TeapotShape* shape = XG_NEW_ALIGNED(16) TeapotShape;
    if (!shape) return kErrorCode_Failed;
    TeapotBuilder* builder = XG_NEW_ALIGNED(16) TeapotBuilder;
    shape->m_builder = builder;
    if (!builder) {
        delete shape;
        return kErrorCode_Failed;
    }
    if (!builder->m_mesh || builder->m_mesh->Generate(slices, size) != 1) {
        delete shape;
        return kErrorCode_InvalidArg;
    }
    int vertex_count = builder->GetVertexCount();
    shape->m_arrays.positions = XG_NEW_ALIGNED(16) Float4[vertex_count];
    if (!shape->m_arrays.positions) {
        delete shape;
        return kErrorCode_Failed;
    }
    shape->m_arrays.normals = XG_NEW_ALIGNED(16) Float4[vertex_count];
    if (!shape->m_arrays.normals) {
        delete shape;
        return kErrorCode_Failed;
    }
    int index_count = builder->GetIndexCount();
    shape->m_arrays.indices = XG_NEW_ALIGNED(16) unsigned short[index_count];
    if (!shape->m_arrays.indices) {
        delete shape;
        return kErrorCode_Failed;
    }
    builder->Extract(&shape->m_arrays);
    VertexPN* vertices = XG_NEW_ALIGNED(16) VertexPN[vertex_count];
    if (!vertices) {
        delete shape;
        return kErrorCode_Failed;
    }
    for (int i = 0; i < vertex_count; ++i) {
        vertices[i].x = shape->m_arrays.positions[i].x;
        vertices[i].y = shape->m_arrays.positions[i].y;
        vertices[i].z = shape->m_arrays.positions[i].z;
        vertices[i].nx = shape->m_arrays.normals[i].x;
        vertices[i].ny = shape->m_arrays.normals[i].y;
        vertices[i].nz = shape->m_arrays.normals[i].z;
    }
    ErrorCode result;
    {
        VertexBufferCreationDesc desc;
        desc.size = vertex_count * sizeof(VertexPN);
        desc.stride = sizeof(VertexPN);
        desc.data = vertices;
        result = CreateVertexBuffer(desc, &shape->m_vertex_buffer, "Teapot Vertex");
    }
    if (result != kErrorCode_Success) {
        delete shape;
        return result;
    }
    {
        IndexBufferCreationDesc desc;
        desc.size = index_count * sizeof(unsigned short);
        desc.format = 0x16;
        desc.data = shape->m_arrays.indices;
        result = CreateIndexBuffer(desc, &shape->m_index_buffer, "Teapot Index");
    }
    if (result != kErrorCode_Success) {
        delete shape;
        return result;
    }
    out = shape;
    delete[] vertices;
    return kErrorCode_Success;
}

void DrawUtil::DrawMeshTeapot(DeviceWin32Dx11& device, float size, unsigned int slices) {
    ShapeData* shape;
    if (CreateTeapot(shape, size, slices) == kCreateOk) {
        ShapeData* teapot = shape;
        DrawMeshTeapot(device, teapot);
        ReleaseShape(teapot);
    }
}

void DrawUtil::SetGeDevice(DeviceWin32Dx11* device) { m_device = device; }

void DrawUtil::DrawLine(const Vector4& a, const Vector4& b, Color color) {
    if (m_device) DrawLine(*m_device, a, b, color);
}
void DrawUtil::DrawLine(const Vector4& a, const Vector4& b, Color color_a, Color color_b) {
    if (m_device) DrawLine(*m_device, a, b, color_a, color_b);
}
void DrawUtil::DrawTriangle(const Vector4& a, const Vector4& b, const Vector4& c, Color color) {
    if (m_device) DrawTriangle(*m_device, a, b, c, color);
}
void DrawUtil::DrawBox(const Vector4& center, float x, float y, float z, Color color) {
    if (m_device) DrawBox(*m_device, center, x, y, z, color);
}
void DrawUtil::DrawCube(const Vector4& center, float size, Color color) {
    if (m_device) DrawCube(*m_device, center, size, color);
}
void DrawUtil::DrawRing(const Vector4& center, const Vector4& axis, const Vector4& radius, Color color) {
    if (m_device) DrawRing(*m_device, center, axis, radius, color);
}
void DrawUtil::DrawSphere(const Vector4& center, float radius, Color color) {
    if (m_device) DrawSphere(*m_device, center, radius, color);
}
void DrawUtil::DrawPyramid(const Vector4& base, const Vector4& top, float size, Color color) {
    if (m_device) DrawPyramid(*m_device, base, top, size, color);
}
void DrawUtil::DrawCone(const Vector4& base, const Vector4& top, float radius_base, float radius_top, Color color) {
    if (m_device) DrawCone(*m_device, base, top, radius_base, radius_top, color);
}
void DrawUtil::DrawAxis(float size) {
    if (m_device) DrawAxis(*m_device, size);
}
void DrawUtil::DrawGrid(unsigned int count, float size, Color color, Color axis_color) {
    if (m_device) DrawGrid(*m_device, count, size, color, axis_color);
}
void DrawUtil::DrawMeshCube(const Vector4& center, float size) {
    if (m_device) DrawMeshCube(*m_device, center, size);
}
void DrawUtil::DrawMeshSphere(const Vector4& center, float radius, unsigned int slices) {
    if (m_device) DrawMeshSphere(*m_device, center, radius, slices);
}
void DrawUtil::DrawLine2D(const Vector4& a, const Vector4& b, Color color, float z) {
    if (m_device) DrawLine2D(*m_device, a, b, color, z);
}
void DrawUtil::DrawLine2D(const Vector4& a, const Vector4& b, Color color_a, Color color_b, float z) {
    if (m_device) DrawLine2D(*m_device, a, b, color_a, color_b, z);
}
void DrawUtil::DrawRect2D(const Vector4& rect, Color color, float z) {
    if (m_device) DrawRect2D(*m_device, rect, color, z);
}
void DrawUtil::DrawFillRect2D(const Vector4& rect, Color color, float z) {
    if (m_device) DrawFillRect2D(*m_device, rect, color, z);
}
void DrawUtil::DrawFillRect2D(const Vector4& rect, const Color colors[4], float z) {
    if (m_device) DrawFillRect2D(*m_device, rect, colors, z);
}
void DrawUtil::DrawDecalRect2D(const Vector4& rect, const Vector4& uv, float z) {
    if (m_device) DrawDecalRect2D(*m_device, rect, uv, z);
}
void DrawUtil::DrawDecalRect2D(const Vector4& rect, const Vector4& uv, Color color, float z) {
    if (m_device) DrawDecalRect2D(*m_device, rect, uv, color, z);
}
void DrawUtil::DrawDecalRect2D(const Vector4& rect, const Vector4& uv, const Color colors[4], float z) {
    if (m_device) DrawDecalRect2D(*m_device, rect, uv, colors, z);
}

void DrawUtil::PerspectiveLH(Matrix4& out, float bottom, float top, float left, float right, float zn, float zf) {
    float w = top - bottom;
    float h = right - left;
    out.m[3][0] = 0.0f;
    out.m[3][1] = 0.0f;
    out.m[2][3] = 1.0f;
    out.m[2][0] = 0.0f;
    out.m[2][1] = 0.0f;
    out.m[1][2] = 0.0f;
    out.m[1][3] = 0.0f;
    out.m[0][3] = 0.0f;
    out.m[1][0] = 0.0f;
    out.m[0][1] = 0.0f;
    out.m[0][2] = 0.0f;
    out.m[3][3] = 0.0f;
    out.m[0][0] = (zn + zn) / h;
    out.m[1][1] = (zn + zn) / w;
    out.m[2][2] = zf / (zf - zn);
    out.m[3][2] = zn * zf / (zn - zf);
}

void DrawUtil::PerspectiveFovLH(Matrix4& out, float fov, float aspect, float zn, float zf) {
    float y_scale = 1.0f / tanf(fov * 0.5f);
    out.m[0][0] = y_scale / aspect;
    out.m[1][1] = y_scale;
    out.m[3][0] = 0.0f;
    out.m[3][1] = 0.0f;
    out.m[2][0] = 0.0f;
    out.m[2][1] = 0.0f;
    out.m[1][2] = 0.0f;
    out.m[1][3] = 0.0f;
    out.m[0][3] = 0.0f;
    out.m[1][0] = 0.0f;
    out.m[0][1] = 0.0f;
    out.m[0][2] = 0.0f;
    out.m[3][3] = 0.0f;
    out.m[2][3] = 1.0f;
    float q = 1.0f / (zf - zn);
    out.m[2][2] = q * zf;
    out.m[3][2] = -(zn * zf * q);
}

void DrawUtil::LookAtLH(Matrix4& out, const Vector4& eye, const Vector4& at, Vector4& up) {
    Vec4 z = store(_mm_sub_ps(load(at), load(eye)));
    z.w = 0.0f;
    z = normalized(z);
    Vec4 x = store(cross(load(up), load(z)));
    x.w = 0.0f;
    x = normalized(x);
    __m128 y = cross(load(z), load(x));
    out.m[0][0] = x.x;
    out.m[1][0] = x.y;
    out.m[2][0] = x.z;
    out.m[3][0] = -dot3(load(eye), load(x));
    out.m[0][1] = getX(y);
    out.m[1][1] = getY(y);
    out.m[2][1] = getZ(y);
    out.m[3][1] = -dot3(load(eye), y);
    out.m[0][2] = z.x;
    out.m[1][2] = z.y;
    out.m[2][2] = z.z;
    out.m[3][2] = -dot3(load(eye), load(z));
    out.m[0][3] = 0.0f;
    out.m[1][3] = 0.0f;
    out.m[2][3] = 0.0f;
    out.m[3][3] = 1.0f;
}

void DrawUtil::DrawLine(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color_a, Color color_b) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 2 * sizeof(VertexPC)));
    setVertex(v[0], a.x, a.y, a.z, color_a);
    setVertex(v[1], b.x, b.y, b.z, color_b);
    drawDirect(device, PRIM_LINE_LIST, 1, v, sizeof(VertexPC));
}

void DrawUtil::DrawTriangle(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, const Vector4& c,
                            Color color) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 4 * sizeof(VertexPC)));
    setVertex(v[0], a.x, a.y, a.z, color);
    setVertex(v[1], b.x, b.y, b.z, color);
    setVertex(v[2], c.x, c.y, c.z, color);
    setVertex(v[3], a.x, a.y, a.z, color);
    drawDirect(device, PRIM_LINE_STRIP, 3, v, sizeof(VertexPC));
}

void DrawUtil::DrawBox(DeviceWin32Dx11& device, const Vector4& center, float x, float y, float z, Color color) {
    float x0 = center.x - x * 0.5f, y0 = center.y - y * 0.5f, z0 = center.z - z * 0.5f;
    float x1 = center.x + x * 0.5f, y1 = center.y + y * 0.5f, z1 = center.z + z * 0.5f;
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

void DrawUtil::DrawRing(DeviceWin32Dx11& device, const Vector4& center, const Vector4& axis, const Vector4& radius,
                        Color color) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, (SEGMENT + 1) * sizeof(VertexPC)));
    float angle = 0.0f;
    for (unsigned int i = SEGMENT; i > 0; i--) {
        Vec4 p = asVec4(center) + scale(asVec4(axis), cosf(angle)) + scale(asVec4(radius), sinf(angle));
        angle += 6.2831855f / SEGMENT;
        setVertex(v[i], p, color);
    }
    v[0] = v[SEGMENT];
    drawDirect(device, PRIM_LINE_STRIP, SEGMENT, v, sizeof(VertexPC));
}

// Ignores `device` and draws through the global device, as the original does.
void DrawUtil::DrawSphere(DeviceWin32Dx11&, const Vector4& center, float radius, Color color) {
    __m128 x = _mm_setr_ps(radius, 0.0f, 0.0f, 1.0f);
    __m128 y = _mm_setr_ps(0.0f, radius, 0.0f, 1.0f);
    __m128 z = _mm_setr_ps(0.0f, 0.0f, radius, 1.0f);
    DrawRing(center, asVector(y), asVector(z), color);
    DrawRing(center, asVector(z), asVector(x), color);
    DrawRing(center, asVector(x), asVector(y), color);
}

void DrawUtil::DrawPyramid(DeviceWin32Dx11& device, const Vector4& base, const Vector4& top, float size,
                           Color color) {
    Vec4 n = direction(top);
    Vec4 p = perpendicular(n);
    __m128 q = _mm_mul_ps(cross(elements(n), elements(p)), splat(size));
    __m128 s = _mm_mul_ps(load(p), splat(size));
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 5 * sizeof(VertexPC)));
    setVertex(v[0], _mm_add_ps(load(base), load(top)), color);
    setVertex(v[1], _mm_add_ps(load(base), s), color);
    setVertex(v[2], _mm_add_ps(load(base), q), color);
    setVertex(v[3], _mm_sub_ps(load(base), s), color);
    setVertex(v[4], _mm_sub_ps(load(base), q), color);
    unsigned short* index = static_cast<unsigned short*>(allocBuffer(device, sizeof(s_pyramid_index)));
    memcpy(index, s_pyramid_index, sizeof(s_pyramid_index));
    drawIndexedDirect(device, PRIM_LINE_LIST, 8, index, v, 5, sizeof(VertexPC));
}

void DrawUtil::DrawCone(DeviceWin32Dx11& device, const Vector4& base, const Vector4& top, float radius_base,
                        float radius_top, Color color) {
    Vec4 n = direction(top);
    Vec4 p = perpendicular(n);
    __m128 q = cross(elements(n), elements(p));
    Vec4 center;
    Vec4 axis;
    Vec4 radius;

    __m128 base_center = load(base);
    __m128 base_p = _mm_mul_ps(splat(radius_base), load(p));
    __m128 base_q = _mm_mul_ps(splat(radius_base), q);
    center.v = base_center;
    axis.v = base_p;
    radius.v = base_q;
    if (radius_base != 0.0f) DrawRing(asVector(center.v), asVector(axis.v), asVector(radius.v), color);

    __m128 top_center = _mm_add_ps(load(base), load(top));
    __m128 top_p = _mm_mul_ps(splat(radius_top), load(p));
    __m128 top_q = _mm_mul_ps(splat(radius_top), q);
    center.v = top_center;
    axis.v = top_p;
    radius.v = top_q;
    if (radius_top != 0.0f) DrawRing(asVector(center.v), asVector(axis.v), asVector(radius.v), color);

    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, SEGMENT * 2 * sizeof(VertexPC)));
    float angle = 0.0f;
    for (unsigned int i = 0; i < SEGMENT; i++) {
        float s = sinf(angle);
        float c = cosf(angle);
        angle += 6.2831855f / SEGMENT;
        setVertex(v[i * 2], _mm_add_ps(_mm_add_ps(_mm_mul_ps(splat(s), base_p), base_center),
                                       _mm_mul_ps(splat(c), base_q)), color);
        setVertex(v[i * 2 + 1], _mm_add_ps(_mm_add_ps(_mm_mul_ps(splat(s), top_p), top_center),
                                           _mm_mul_ps(splat(c), top_q)), color);
    }
    drawDirect(device, PRIM_LINE_LIST, SEGMENT, v, sizeof(VertexPC));
}

void DrawUtil::DrawAxis(DeviceWin32Dx11& device, float size) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 6 * sizeof(VertexPC)));
    setVertex(v[0], 0.0f, 0.0f, 0.0f, makeColor(0xff, 0, 0, 0xff));
    setVertex(v[1], size, 0.0f, 0.0f, makeColor(0xff, 0, 0, 0xff));
    setVertex(v[2], 0.0f, 0.0f, 0.0f, makeColor(0, 0xff, 0, 0xff));
    setVertex(v[3], 0.0f, size, 0.0f, makeColor(0, 0xff, 0, 0xff));
    setVertex(v[4], 0.0f, 0.0f, 0.0f, makeColor(0, 0, 0xff, 0xff));
    setVertex(v[5], 0.0f, 0.0f, size, makeColor(0, 0, 0xff, 0xff));
    drawDirect(device, PRIM_LINE_LIST, 3, v, sizeof(VertexPC));
}

void DrawUtil::DrawGrid(DeviceWin32Dx11& device, unsigned int count, float size, Color color, Color axis_color) {
    if (count < 1) return;
    unsigned int vertices = count * 8 + 4;
    if (vertices > 0xffff) return;
    VertexPC* buffer = static_cast<VertexPC*>(allocBuffer(device, vertices * sizeof(VertexPC)));
    float half = count * size;
    float z = -half;
    float x = -half;
    float min_z = -half;
    float min_x = -half;
    float end = -z;
    VertexPC* v = buffer;
    for (int i = -static_cast<int>(count); i < static_cast<int>(count + 1); i++) {
        const Color& c = i ? color : axis_color;
        setVertex(*v++, x, 0.0f, min_z, c);
        setVertex(*v++, x, 0.0f, end, c);
        setVertex(*v++, min_x, 0.0f, z, c);
        setVertex(*v++, end, 0.0f, z, c);
        x += size;
        z += size;
    }
    drawDirect(device, PRIM_LINE_LIST, vertices >> 1, buffer, sizeof(VertexPC));
}

void DrawUtil::DrawLine2D(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color_a, Color color_b,
                          float z) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 2 * sizeof(VertexPC)));
    setVertex(v[0], a.x, a.y, z, color_a);
    setVertex(v[1], b.x, b.y, z, color_b);
    drawDirect(device, PRIM_LINE_LIST, 1, v, sizeof(VertexPC));
}

// rect: x = left, y = top, z = right, w = bottom.
void DrawUtil::DrawRect2D(DeviceWin32Dx11& device, const Vector4& rect, Color color, float z) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 5 * sizeof(VertexPC)));
    setVertex(v[0], rect.x, rect.y, z, color);
    setVertex(v[1], rect.z, rect.y, z, color);
    setVertex(v[2], rect.z, rect.w, z, color);
    setVertex(v[3], rect.x, rect.w, z, color);
    setVertex(v[4], rect.x, rect.y, z, color);
    drawDirect(device, PRIM_LINE_STRIP, 4, v, sizeof(VertexPC));
}

void DrawUtil::DrawFillRect2D(DeviceWin32Dx11& device, const Vector4& rect, Color color, float z) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 4 * sizeof(VertexPC)));
    setVertex(v[0], rect.x, rect.y, z, color);
    setVertex(v[1], rect.z, rect.y, z, color);
    setVertex(v[2], rect.x, rect.w, z, color);
    setVertex(v[3], rect.z, rect.w, z, color);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPC));
}

void DrawUtil::DrawFillRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Color colors[4], float z) {
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 4 * sizeof(VertexPC)));
    setVertex(v[0], rect.x, rect.y, z, colors[0]);
    setVertex(v[1], rect.z, rect.y, z, colors[1]);
    setVertex(v[2], rect.x, rect.w, z, colors[2]);
    setVertex(v[3], rect.z, rect.w, z, colors[3]);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPC));
}

// uv: x = u0, y = v0, z = u1, w = v1.
void DrawUtil::DrawDecalRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Vector4& uv, Color color,
                               float z) {
    VertexPCT* v = static_cast<VertexPCT*>(allocBuffer(device, 4 * sizeof(VertexPCT)));
    setVertex(v[0], rect.x, rect.y, z, color, uv.x, uv.y);
    setVertex(v[1], rect.z, rect.y, z, color, uv.z, uv.y);
    setVertex(v[2], rect.x, rect.w, z, color, uv.x, uv.w);
    setVertex(v[3], rect.z, rect.w, z, color, uv.z, uv.w);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPCT));
}

void DrawUtil::DrawDecalRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Vector4& uv, const Color colors[4],
                               float z) {
    VertexPCT* v = static_cast<VertexPCT*>(allocBuffer(device, 4 * sizeof(VertexPCT)));
    setVertex(v[0], rect.x, rect.y, z, colors[0], uv.x, uv.y);
    setVertex(v[1], rect.z, rect.y, z, colors[1], uv.z, uv.y);
    setVertex(v[2], rect.x, rect.w, z, colors[2], uv.x, uv.w);
    setVertex(v[3], rect.z, rect.w, z, colors[3], uv.z, uv.w);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPCT));
}

void DrawUtil::DrawDecalRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Vector4& uv, float z) {
    VertexPT* v = static_cast<VertexPT*>(allocBuffer(device, 4 * sizeof(VertexPT)));
    setVertex(v[0], rect.x, rect.y, z, uv.x, uv.y);
    setVertex(v[1], rect.z, rect.y, z, uv.z, uv.y);
    setVertex(v[2], rect.x, rect.w, z, uv.x, uv.w);
    setVertex(v[3], rect.z, rect.w, z, uv.z, uv.w);
    drawDirect(device, PRIM_TRIANGLE_STRIP, 2, v, sizeof(VertexPT));
}

void DrawUtil::DrawCube(DeviceWin32Dx11& device, const Vector4& center, float size, Color color) {
    float h = size * 0.5f;
    VertexPC* v = static_cast<VertexPC*>(allocBuffer(device, 8 * sizeof(VertexPC)));
    setVertex(v[0], _mm_add_ps(_mm_setr_ps(-h, h, -h, 0.0f), load(center)), color);
    setVertex(v[1], _mm_add_ps(_mm_setr_ps(h, h, -h, 0.0f), load(center)), color);
    setVertex(v[2], _mm_add_ps(_mm_setr_ps(-h, -h, -h, 0.0f), load(center)), color);
    setVertex(v[3], _mm_add_ps(_mm_setr_ps(h, -h, -h, 0.0f), load(center)), color);
    setVertex(v[4], _mm_add_ps(_mm_setr_ps(-h, h, h, 0.0f), load(center)), color);
    setVertex(v[5], _mm_add_ps(_mm_setr_ps(h, h, h, 0.0f), load(center)), color);
    setVertex(v[6], _mm_add_ps(_mm_setr_ps(-h, -h, h, 0.0f), load(center)), color);
    setVertex(v[7], _mm_add_ps(_mm_setr_ps(h, -h, h, 0.0f), load(center)), color);
    unsigned short* index = static_cast<unsigned short*>(allocBuffer(device, sizeof(s_cube_index)));
    memcpy(index, s_cube_index, sizeof(s_cube_index));
    drawIndexedDirect(device, PRIM_LINE_LIST, 12, index, v, 8, sizeof(VertexPC));
}

void DrawUtil::DrawMeshCube(DeviceWin32Dx11& device, const Vector4& center, float size) {
    float h = size * 0.5f;
    Vec4 corner[8];
    corner[0].v = _mm_add_ps(_mm_setr_ps(-h, h, -h, 0.0f), load(center));
    corner[1].v = _mm_add_ps(_mm_setr_ps(h, h, -h, 0.0f), load(center));
    corner[2].v = _mm_add_ps(_mm_setr_ps(-h, -h, -h, 0.0f), load(center));
    corner[3].v = _mm_add_ps(_mm_setr_ps(h, -h, -h, 0.0f), load(center));
    corner[4].v = _mm_add_ps(_mm_setr_ps(-h, h, h, 0.0f), load(center));
    corner[5].v = _mm_add_ps(_mm_setr_ps(h, h, h, 0.0f), load(center));
    corner[6].v = _mm_add_ps(_mm_setr_ps(-h, -h, h, 0.0f), load(center));
    corner[7].v = _mm_add_ps(_mm_setr_ps(h, -h, h, 0.0f), load(center));
    const Vec4* c = corner;
    VertexPN* v = static_cast<VertexPN*>(allocBuffer(device, 24 * sizeof(VertexPN)));
    __m128 normal = neg(kUnitZ);
    setVertex(v[0], c[0], normal);
    setVertex(v[1], c[1], normal);
    setVertex(v[2], c[2], normal);
    setVertex(v[3], c[3], normal);
    normal = kUnitZ;
    setVertex(v[4], c[5], normal);
    setVertex(v[5], c[4], normal);
    setVertex(v[6], c[7], normal);
    setVertex(v[7], c[6], normal);
    normal = neg(kUnitX);
    setVertex(v[8], c[4], normal);
    setVertex(v[9], c[0], normal);
    setVertex(v[10], c[6], normal);
    setVertex(v[11], c[2], normal);
    normal = kUnitX;
    setVertex(v[12], c[1], normal);
    setVertex(v[13], c[5], normal);
    setVertex(v[14], c[3], normal);
    setVertex(v[15], c[7], normal);
    normal = neg(kUnitY);
    setVertex(v[16], c[2], normal);
    setVertex(v[17], c[3], normal);
    setVertex(v[18], c[6], normal);
    setVertex(v[19], c[7], normal);
    normal = kUnitY;
    setVertex(v[20], c[4], normal);
    setVertex(v[21], c[5], normal);
    setVertex(v[22], c[0], normal);
    setVertex(v[23], c[1], normal);
    unsigned short* index = static_cast<unsigned short*>(allocBuffer(device, sizeof(s_mesh_cube_index)));
    memcpy(index, s_mesh_cube_index, sizeof(s_mesh_cube_index));
    drawIndexedDirect(device, PRIM_TRIANGLE_LIST, 12, index, v, 24, sizeof(VertexPN));
}

// A unit sphere of slices x slices vertices, scaled by radius. The original
// ignores `center` too.
void DrawUtil::DrawMeshSphere(DeviceWin32Dx11& device, const Vector4&, float radius, unsigned int slices) {
    if (slices <= 1) return;
    int n = slices;
    VertexPN* buffer = static_cast<VertexPN*>(allocBuffer(device, n * n * sizeof(VertexPN)));
    VertexPN* v = buffer;
    Vec4 up(0.0f, 1.0f, 0.0f, 1.0f);
    for (int i = 0; i < n; i++) {
        float yaw = i * (360.0f / n);
        for (int j = 0; j < n; j++) {
            Matrix44 m;
            MakeSphereRotation(yaw, j * (180.0f / (n - 1)), &m);
            Vec4 t;
            t.x = m._11 * up.x + m._12 * up.y + m._13 * up.z + m._14 * up.w;
            t.y = m._21 * up.x + m._22 * up.y + m._23 * up.z + m._24 * up.w;
            t.z = m._31 * up.x + m._32 * up.y + m._33 * up.z + m._34 * up.w;
            t.w = 0.0f;
            __m128 normal = normalize(load(t));
            setVertex(*v, _mm_mul_ps(splat(radius), normal), normal);
            v++;
        }
    }
    unsigned short* index = static_cast<unsigned short*>(allocBuffer(device, n * n * 2 * sizeof(unsigned short)));
    int half = n / 2;
    unsigned int k = 0;
    int row = 0;
    for (; row < half; row++) {
        for (int j = 0; j < n; j++) {
            index[k] = static_cast<unsigned short>(j + static_cast<unsigned short>(row) * static_cast<unsigned short>(n));
            index[k + 1] = static_cast<unsigned short>(j + static_cast<unsigned short>(row + 1) * static_cast<unsigned short>(n));
            k += 2;
        }
        if (row + 1 >= half) break;
        for (int j = n - 1; j >= 0; j--) {
            index[k] = static_cast<unsigned short>(j + static_cast<unsigned short>(row) * static_cast<unsigned short>(n)) +
                       static_cast<unsigned short>(n * n / 2);
            index[k + 1] = static_cast<unsigned short>(j + static_cast<unsigned short>(row + 1) * static_cast<unsigned short>(n)) +
                           static_cast<unsigned short>(n * n / 2);
            k += 2;
        }
    }
    for (int j = n - 1; j >= 0; j--) {
        index[k] = static_cast<unsigned short>(j);
        index[k + 1] = static_cast<unsigned short>(n * n / 2 + static_cast<unsigned short>(row) * static_cast<unsigned short>(n) + j);
        k += 2;
    }
    drawIndexedDirect(device, PRIM_TRIANGLE_STRIP, (n + 1) * (n * 2 - 2), index, buffer, n * n, sizeof(VertexPN));
}

void DrawUtil::DrawMeshTeapot(DeviceWin32Dx11& device, ShapeData* shape) {
    if (!shape) return;
    TeapotShape* teapot = static_cast<TeapotShape*>(shape);
    VertexBuffer* vb = teapot->m_vertex_buffer;
    if (vb) {
        vb->AddRef();
        unsigned long long* cmd = device.m_command_list->Allocate(4, 8);
        cmd[0] = (CMD_VERTEX_BUFFER << 16) | 4;
        cmd[1] = sizeof(VertexPN);
        cmd[2] = 0;
        cmd[3] = reinterpret_cast<unsigned long long>(vb);
    }
    int vertex_count = teapot->m_builder->GetVertexCount();
    IndexBuffer* ib = teapot->m_index_buffer;
    if (ib) {
        ib->AddRef();
        unsigned long long* cmd = device.m_command_list->Allocate(2, 8);
        cmd[0] = (CMD_INDEX_BUFFER << 16) | 2;
        cmd[1] = reinterpret_cast<unsigned long long>(ib);
    }
    drawIndexed(device, PRIM_TRIANGLE_LIST, teapot->m_builder->GetIndexCount() / 3, vertex_count);
}

}  // namespace GE
}  // namespace XG
