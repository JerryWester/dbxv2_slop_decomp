#include "Eva/EmCanvas.h"

namespace XG {
namespace Eva {

enum {
    CMD_SET_TEXTURE_STAGE = 0x38,     // GUESS names
    CMD_SET_RW_TEXTURE_NULL = 0x39,
    CMD_SET_RENDER_TARGET = 0x41,
    CMD_SET_DEPTH_STENCIL = 0x42,
    CMD_SET_TEXTURE = 0x4a,
    CMD_SET_RW_TEXTURE = 0x4b,
};

static inline EmCanvasMemoryPool* canvasPool() { return EmCanvasMemoryPool::m_pInstance; }

static inline unsigned long long* allocCommand(EmDrawContext* context, unsigned __int64 qwords) {
    return context->m_ge_device_context.m_device.m_command_list->Allocate(qwords, 8);
}

unsigned int EmCanvasPortfolio::CreateAddCanvas(const EmCanvasDesc* desc) {
    unsigned int handle = canvasPool()->Alloc();
    EmCanvas* canvas = canvasPool()->GetData(handle);
    if (canvas->Create(desc)) {
        canvas->Release(0);
        canvasPool()->Free(handle);
        return (unsigned int)-1;
    }
    return handle;
}

unsigned int EmCanvasPortfolio::RecreateCanvas(unsigned int handle, const EmCanvasDesc* desc, EmResult& result) {
    EmCanvas* canvas = canvasPool()->GetData(handle);
    if (desc->width == canvas->m_width && desc->height == canvas->m_height) return 0;
    result = canvas->Create(desc);
    if (result) {
        canvas->Release(0);
        canvasPool()->Free(handle);
        return (unsigned int)-1;
    }
    return handle;
}

unsigned int EmCanvasPortfolio::CreateAddCanvas(const EmCanvasDesc* desc, EmResult& result) {
    unsigned int handle = canvasPool()->Alloc();
    EmCanvas* canvas = canvasPool()->GetData(handle);
    result = canvas->Create(desc);
    if (result) {
        canvas->Release(0);
        canvasPool()->Free(handle);
        return (unsigned int)-1;
    }
    return handle;
}

void EmCanvasPortfolio::Remove(unsigned int handle, int direct) {
    canvasPool()->GetData(handle)->Release(direct);
    canvasPool()->Free(handle);
}

void EmCanvasPortfolio::SafeRemove(unsigned int& handle, int direct) {
    if (handle != (unsigned int)-1) {
        Remove(handle, direct);
        handle = (unsigned int)-1;
    }
}

void EmCanvasPortfolio::Release() {
    EmCanvasMemoryPool* pool = canvasPool();
    for (EmCanvas* canvas = pool->BeginData(); canvas; canvas = pool->NextData()) canvas->Release(0);
    canvasPool()->Clear();
}

void EmCanvasPortfolio::ResetDevice() {
    EmCanvasMemoryPool* pool = canvasPool();
    for (EmCanvas* canvas = pool->BeginData(); canvas; canvas = pool->NextData()) canvas->ResetDevice();
}

void EmCanvasPortfolio::LostDevice() {
    EmCanvasMemoryPool* pool = canvasPool();
    for (EmCanvas* canvas = pool->BeginData(); canvas; canvas = pool->NextData()) canvas->LostDevice();
}

const EmCanvas* EmCanvasPortfolio::GetCanvas(unsigned int handle) const {
    return static_cast<const EmCanvasMemoryPool*>(canvasPool())->GetData(handle);
}

void EmCanvasPortfolio::SetTexture(EmDrawContext* context, unsigned int slot, unsigned int handle) const {
    if (!handle) {
        unsigned long long* cmd = allocCommand(context, 4);
        GE::CommandArg arg;
        arg.stage = static_cast<GE::ShaderStage>(4);
        cmd[0] = (CMD_SET_TEXTURE << 16) | 4;
        reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
        cmd[2] = slot;
        cmd[3] = 0;
        return;
    }
    canvasPool()->GetData(handle)->SetTexture(context, slot);
}

void EmCanvasPortfolio::SetDepthTexture(EmDrawContext* context, unsigned int slot, unsigned int handle) const {
    SetTexture(context, slot, handle);
}

void EmCanvasPortfolio::SetVertexTexture(EmDrawContext* context, unsigned int slot, unsigned int handle) const {
    if (!handle) {
        unsigned long long* cmd = allocCommand(context, 4);
        GE::CommandArg arg;
        arg.stage = static_cast<GE::ShaderStage>(0);
        cmd[0] = (CMD_SET_TEXTURE << 16) | 4;
        reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
        cmd[2] = slot;
        cmd[3] = 0;
        return;
    }
    canvasPool()->GetData(handle)->SetVertexTexture(context, slot);
}

void EmCanvasPortfolio::SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                   unsigned int handle) const {
    if (!handle) {
        unsigned long long* cmd = allocCommand(context, 4);
        GE::CommandArg arg;
        arg.stage = stage;
        cmd[0] = (CMD_SET_TEXTURE_STAGE << 16) | 4;
        reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
        cmd[2] = slot;
        cmd[3] = 0;
        return;
    }
    canvasPool()->GetData(handle)->SetTexture(context, stage, slot);
}

void EmCanvasPortfolio::SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                     unsigned int handle) const {
    if (!handle) {
        unsigned long long* cmd = allocCommand(context, 4);
        GE::CommandArg arg;
        arg.stage = stage;
        cmd[0] = (CMD_SET_RW_TEXTURE_NULL << 16) | 4;
        reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
        cmd[2] = slot;
        cmd[3] = 0;
        return;
    }
    const EmCanvas* canvas = canvasPool()->GetData(handle);
    if (canvas->m_usage != EmCanvas::USAGE_RW_TEXTURE) return;
    void* texture = canvas->m_rw_texture.Get();
    unsigned long long* cmd = allocCommand(context, 4);
    GE::CommandArg arg;
    arg.stage = stage;
    cmd[0] = (CMD_SET_RW_TEXTURE << 16) | 4;
    reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

static inline void setRenderTarget(EmDrawContext* context, unsigned int index, const void* surface) {
    context->m_ge_device_context.m_render_target[index] = surface;
    unsigned long long* cmd = allocCommand(context, 3);
    cmd[0] = (CMD_SET_RENDER_TARGET << 16) | 3;
    cmd[1] = index;
    cmd[2] = reinterpret_cast<unsigned long long>(surface);
}

void EmCanvasPortfolio::SetRenderTarget(EmDrawContext* context, unsigned int index, unsigned int handle) const {
    if (!handle) {
        setRenderTarget(context, index, nullptr);
        return;
    }
    const EmCanvas* canvas = canvasPool()->GetData(handle);
    unsigned int usage = canvas->m_usage;
    if (usage != 0 && usage != 1 && usage != EmCanvas::USAGE_RW_TEXTURE) return;
    setRenderTarget(context, index, canvas->m_surface.GetAddressOf());
}

void EmCanvasPortfolio::SetDepthStencil(EmDrawContext* context, unsigned int handle) const {
    if (!handle) {
        unsigned long long* cmd = allocCommand(context, 2);
        cmd[0] = (CMD_SET_DEPTH_STENCIL << 16) | 2;
        cmd[1] = 0;
        return;
    }
    const EmCanvas* canvas = canvasPool()->GetData(handle);
    if (canvas->m_usage != EmCanvas::USAGE_DEPTH_STENCIL && canvas->m_usage != EmCanvas::USAGE_DEPTH_TEXTURE) return;
    unsigned long long* cmd = allocCommand(context, 2);
    cmd[0] = (CMD_SET_DEPTH_STENCIL << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(canvas->m_surface.GetAddressOf());
}

unsigned int EmCanvasPortfolio::GetByteSizeTex() {
    unsigned int size = 0;
    EmCanvasMemoryPool* pool = canvasPool();
    for (EmCanvas* canvas = pool->BeginData(); canvas; canvas = pool->NextData()) size += canvas->m_byte_size;
    return size;
}

__declspec(noinline) EmCanvasPortfolio* EmCanvasPortfolio::GetInstance() {
    static EmCanvasPortfolio s_instance;
    return &s_instance;
}

EmCanvasPortfolio* EmCanvasPortfolio::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmCanvasPortfolio::SetScreenScale(unsigned int x, unsigned int y) {
    m_screen_scale_x = x;
    m_screen_scale_y = y;
}

void EmCanvasPortfolio::GetScreenScale(unsigned int& x, unsigned int& y) const {
    x = m_screen_scale_x;
    y = m_screen_scale_y;
}

}  // namespace Eva
}  // namespace XG
