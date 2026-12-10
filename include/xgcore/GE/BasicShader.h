#pragma once
#include "XG/Api.h"
#include "GE/Resource.h"

namespace XG {
namespace GE {

struct InputElement {
    unsigned int semantic;
    unsigned int semantic_index;
    unsigned int slot;
    unsigned int format;
    unsigned int offset;
};

struct InputLayoutCreationDesc {
    const InputElement* elements;
    unsigned __int64 element_count;
    const void* bytecode;
    unsigned __int64 bytecode_size;
};

XGCORE_API ErrorCode CreateInputLayout(const InputLayoutCreationDesc& desc, InputLayout** layout, const char* name);

class XGCORE_API ShaderResource {
public:
    virtual ~ShaderResource() {}
    virtual InputLayout* GetInputLayout(int index) = 0;
    virtual VertexShader* GetVertexShader(int index) = 0;
    virtual PixelShader* GetPixelShader(int index) = 0;
};

class XGCORE_API BasicShader : public ShaderResource {
public:
    enum { kShaderCount = 13 };

    BasicShader();
    virtual ~BasicShader();

    virtual InputLayout* GetInputLayout(int index);
    virtual VertexShader* GetVertexShader(int index);
    virtual PixelShader* GetPixelShader(int index);
    ComputeShader* GetComputeShader(int index);

private:
    InputLayout* m_input_layouts[kShaderCount];     // +0x008
    VertexShader* m_vertex_shaders[kShaderCount];   // +0x070
    PixelShader* m_pixel_shaders[kShaderCount];     // +0x0d8
    ComputeShader* m_compute_shaders[kShaderCount]; // +0x140
};

}  // namespace GE
}  // namespace XG
