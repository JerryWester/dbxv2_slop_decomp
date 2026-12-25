#pragma once
// The mesh behind DrawUtil::CreateTeapot. GUESS: all names.
#include <xmmintrin.h>
#include "XG/Heap.h"

namespace XG {
namespace GE {

struct Float4 {
    Float4() {}
    Float4& operator=(const Float4& other) {
        _mm_storeu_ps(&x, _mm_loadu_ps(&other.x));
        return *this;
    }

    float x, y, z, w;
};

// Shape built by CreateTeapot (0x68; ctor sub_1800f1180, Generate sub_1800f1340).
struct TeapotMesh {
    TeapotMesh();
    int Generate(unsigned int slices, float size);

    unsigned char m_unk00[8];
    Float4** m_positions_begin;       // 0x08
    Float4** m_positions_end;         // 0x10
    unsigned char m_unk18[8];
    Float4** m_normals_begin;         // 0x20
    Float4** m_normals_end;           // 0x28
    unsigned char m_unk30[8];
    unsigned short* m_indices_begin;  // 0x38
    unsigned short* m_indices_end;    // 0x40
    unsigned char m_unk48[0x20];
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
        if (m_mesh) count = static_cast<int>(m_mesh->m_positions_end - m_mesh->m_positions_begin);
        return count;
    }
    int GetIndexCount() const {
        int count = 0;
        if (m_mesh) count = static_cast<int>(m_mesh->m_indices_end - m_mesh->m_indices_begin);
        return count;
    }

    TeapotMesh* m_mesh;  // 0x08
};

// A point of a Bezier patch with 4 x 4 control points.
void EvaluatePatch(Float4* out, const Float4* points, float u, float v);  // sub_1800f0fe0

}  // namespace GE
}  // namespace XG
