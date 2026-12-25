#pragma once
// Helpers of the two files that draw particles with vertices in the command buffer.
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmParticleEngine.h"
#include "Eva/EmVertexDeclaration.h"

namespace XG {
namespace Eva {
namespace ParticleDraw {

enum { TRIANGLE_LIST = 4, TRIANGLE_STRIP = 5 };

// The largest size of a buffer in the command buffer, in words of 8 bytes.
const unsigned int MAX_BUFFER_WORDS = 0xffff;

// Bodies of GE::DeviceBase, inlined here by LTCG.
inline void* allocVertices(EmDrawContext* context, unsigned int count, unsigned int stride) {
    GE::CmdUnit* unit = context->m_ge_device_context.m_device.m_command_list;
    if (!unit) return nullptr;
    return unit->AllocateBuffer(count * stride, 16);
}

inline void* allocBuffer(EmDrawContext* context, size_t stride, size_t count) {
    GE::CmdUnit* unit = context->m_ge_device_context.m_device.m_command_list;
    if (!unit) return nullptr;
    return unit->AllocateBuffer(stride * count, 16);
}

// Bodies of EmShaderContext, inlined by LTCG as well.
inline void setWorldMatrix(EmShaderContext* shader, const EmMatrix& world) {
    shader->m_world = world;
    shader->m_matrix_dirty |= EmShaderContext::DIRTY_WORLD_VIEW | EmShaderContext::DIRTY_WVP;
}

inline void applyMatrixWVP(const EmShaderContext* shader) {
    EmMatrix m;
    shader->GetWVPTranspose(m);
    shader->m_device->SetVertexShaderConstantFloat(0, m.m[0], 4);
}

inline void drawDirect(EmDrawContext* context, unsigned int type, unsigned int count, const void* data,
                       unsigned int stride) {
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = 0x240006;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

inline void setInputLayout(GE::DeviceBase* device, GE::InputLayout* layout) {
    if (!layout) return;
    layout->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(2, 8);
    cmd[0] = 0x2a0002;
    cmd[1] = reinterpret_cast<unsigned long long>(layout);
}

inline void applyVertexDeclaration(EmDrawContext* context, unsigned int index) {
    const EmVsDeclContainer* container = EmVsDeclContainer::GetInstance();
    const EmVertexDeclaration* declaration = container->m_decls[index];
    setInputLayout(&context->m_ge_device_context.m_device, declaration->m_layout);
}

inline void drawIndexed(EmDrawContext* context, unsigned int type, unsigned int count, unsigned int vertex_count,
                        unsigned int stride, const void* indices, const void* vertices) {
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(8, 8);
    cmd[0] = 0x250008;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = vertex_count;
    cmd[6] = reinterpret_cast<unsigned long long>(indices);
    cmd[7] = reinterpret_cast<unsigned long long>(vertices);
}

}  // namespace ParticleDraw
}  // namespace Eva
}  // namespace XG
