#pragma once
// Members of the draw state that EmMeshGroup::DrawMesh (0x1800328c0) expands,
// for xgcore only. The classes still export them.
#include "Eva/EmDrawContext.h"
#include "Eva/EmIndexBuffer.h"
#include "GE/DeviceImpl.h"

namespace XG {
namespace Eva {

// Command numbers of the bodies below. GUESS: names.
enum {
    DRAW_CMD_CULL_MODE = 0x1a,
    DRAW_CMD_DRAW_INDEXED = 0x21,
    DRAW_CMD_INDEX_BUFFER = 0x29,
    DRAW_CMD_INPUT_LAYOUT = 0x2a,
};

// One-argument device command: a header qword (id << 16 | qwords) and the value.
inline void pushCommand(GE::DeviceBase& device, unsigned int id, unsigned long long value) {
    unsigned long long* cmd = device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = value;
}

inline void devSetResource(GE::DeviceBase& d, unsigned int id, GE::Resource* resource) {
    if (!resource) return;
    resource->AddRef();
    unsigned long long* cmd = d.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(resource);
}

inline void EmGeDeviceContext::GetCullMode(EmCullMode& mode) const { mode = (EmCullMode)m_cull_mode; }

inline void EmGeDeviceContext::SetCullMode(EmCullMode mode) {
    pushCommand(m_device, DRAW_CMD_CULL_MODE, static_cast<unsigned int>(mode));
    m_cull_mode = mode;
}

inline void EmGeDeviceContext::SetInputLayout(GE::InputLayout* layout) { devSetResource(m_device, DRAW_CMD_INPUT_LAYOUT, layout); }

inline void EmGeDeviceContext::DrawIndexedPrimitive(EmPrimitiveType type, unsigned int a, unsigned int b,
                                             unsigned int base_vertex, unsigned int d) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(7, 8);
    cmd[0] = (DRAW_CMD_DRAW_INDEXED << 16) | 7;
    cmd[1] = type;
    cmd[2] = b;
    cmd[3] = 0;
    cmd[4] = static_cast<int>(base_vertex);
    cmd[5] = a;
    cmd[6] = d;
}

inline void EmIndexBuffer::SetIndexBuffer(EmDrawContext* context) {
    GE::IndexBuffer* buffer = m_buffer;
    if (!buffer) return;
    buffer->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (DRAW_CMD_INDEX_BUFFER << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
}

inline void EmIndexBufferMemoryPool::SetIndexBuffer(EmDrawContext* context, unsigned int handle) {
    if (!handle) return;
    m_pool.Find(handle)->SetIndexBuffer(context);
}

}  // namespace Eva
}  // namespace XG
