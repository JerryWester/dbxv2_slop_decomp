#include "GE/BasicShader.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

static_assert(sizeof(InputElement) == 0x14, "InputElement size");
static_assert(sizeof(InputLayoutCreationDesc) == 0x20, "InputLayoutCreationDesc size");
static_assert(sizeof(BasicShader) == 0x1a8, "BasicShader size");

struct ShaderBlob {
    void* data;
    unsigned int size;
};

extern const ShaderBlob g_basic_vs_blobs[BasicShader::kShaderCount];  // dat_180356fe0
extern const ShaderBlob g_basic_ps_blobs[BasicShader::kShaderCount];  // dat_180356e40
extern const ShaderBlob g_basic_cs_blobs[BasicShader::kShaderCount];  // dat_180356f10

extern const unsigned char g_basic_vs_bc0[];  // dat_1803c0d60
extern const unsigned char g_basic_vs_bc1[];  // dat_1803c1330
extern const unsigned char g_basic_vs_bc2[];  // dat_1803c1990
extern const unsigned char g_basic_vs_bc3[];  // dat_1803bee20
extern const unsigned char g_basic_vs_bc4[];  // dat_1803bf790
extern const unsigned char g_basic_vs_bc5[];  // dat_1803bff10
extern const unsigned char g_basic_vs_bc6[];  // dat_1803c0940
extern const unsigned char g_basic_vs_bc7[];  // dat_1803bde90
extern const unsigned char g_basic_vs_bc8[];  // dat_1803be670

namespace {

template <class T>
inline void releaseResource(T*& member) {
    T* resource = member;
    if (resource) {
        long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&resource->m_ref));
        if (count == 0) {
            ResourceManager::GetInstancePtr()->Release(resource);
        }
        member = nullptr;
    }
}

}  // namespace

BasicShader::BasicShader() {
    for (int i = 0; i < sizeof(g_basic_vs_blobs) / sizeof(g_basic_vs_blobs[0]); ++i) {
        if (!g_basic_vs_blobs[i].data) {
            m_vertex_shaders[i] = nullptr;
        } else {
            CreateVertexShader(g_basic_vs_blobs[i].data, g_basic_vs_blobs[i].size, &m_vertex_shaders[i], nullptr);
        }
    }
    for (int i = 0; i < sizeof(g_basic_ps_blobs) / sizeof(g_basic_ps_blobs[0]); ++i) {
        if (!g_basic_ps_blobs[i].data) {
            m_pixel_shaders[i] = nullptr;
        } else {
            CreatePixelShader(g_basic_ps_blobs[i].data, g_basic_ps_blobs[i].size, &m_pixel_shaders[i], nullptr);
        }
    }
    for (int i = 0; i < sizeof(g_basic_cs_blobs) / sizeof(g_basic_cs_blobs[0]); ++i) {
        if (!g_basic_cs_blobs[i].data) {
            m_compute_shaders[i] = nullptr;
        } else {
            CreateComputeShader(g_basic_cs_blobs[i].data, g_basic_cs_blobs[i].size, &m_compute_shaders[i], nullptr);
        }
    }

    const InputElement elem_pos[1] = {
        {0, 0, 0, 2, 0},
    };
    const InputElement elem_pos_col[2] = {
        {0, 0, 0, 2, 0},
        {7, 0, 0, 4, 12},
    };
    const InputElement elem_pos_tex[2] = {
        {0, 0, 0, 2, 0},
        {8, 0, 0, 1, 12},
    };
    const InputElement elem_pos_col_tex[3] = {
        {0, 0, 0, 2, 0},
        {7, 0, 0, 4, 12},
        {8, 0, 0, 1, 16},
    };
    const InputElement elem_pos_nrm[2] = {
        {0, 0, 0, 2, 0},
        {3, 0, 0, 2, 12},
    };

    const InputLayoutCreationDesc descs[kShaderCount] = {
        {elem_pos_col, 2, g_basic_vs_bc0, 0x3ac},
        {elem_pos_tex, 2, g_basic_vs_bc1, 0x3b4},
        {elem_pos_col_tex, 3, g_basic_vs_bc2, 0x418},
        {elem_pos_nrm, 2, g_basic_vs_bc3, 0x57c},
        {elem_pos_tex, 2, g_basic_vs_bc4, 0x3b4},
        {elem_pos_tex, 2, g_basic_vs_bc5, 0x664},
        {elem_pos_col_tex, 3, g_basic_vs_bc6, 0x418},
        {elem_pos_col_tex, 3, g_basic_vs_bc7, 0x418},
        {elem_pos, 1, g_basic_vs_bc8, 0x218},
        {nullptr, 0, nullptr, 0},
        {nullptr, 0, nullptr, 0},
        {nullptr, 0, nullptr, 0},
        {nullptr, 0, nullptr, 0},
    };

    for (size_t i = 0; i < kShaderCount; ++i) {
        if (!descs[i].elements) {
            m_input_layouts[i] = nullptr;
        } else {
            CreateInputLayout(descs[i], &m_input_layouts[i], nullptr);
        }
    }
}

BasicShader::~BasicShader() {
    for (int i = 0; i < kShaderCount; ++i) {
        releaseResource(m_input_layouts[i]);
        releaseResource(m_vertex_shaders[i]);
        releaseResource(m_pixel_shaders[i]);
        releaseResource(m_compute_shaders[i]);
    }
}

InputLayout* BasicShader::GetInputLayout(int index) {
    if (index < 0 || index >= kShaderCount) return nullptr;
    return m_input_layouts[index];
}

VertexShader* BasicShader::GetVertexShader(int index) {
    if (index < 0 || index >= kShaderCount) return nullptr;
    return m_vertex_shaders[index];
}

PixelShader* BasicShader::GetPixelShader(int index) {
    if (index < 0 || index >= kShaderCount) return nullptr;
    return m_pixel_shaders[index];
}

ComputeShader* BasicShader::GetComputeShader(int index) {
    if (index < 0 || index >= kShaderCount) return nullptr;
    return m_compute_shaders[index];
}

}  // namespace GE
}  // namespace XG
