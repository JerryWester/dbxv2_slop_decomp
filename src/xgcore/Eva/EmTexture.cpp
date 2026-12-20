#include "Eva/EmTexture.h"

namespace XG {
namespace Eva {

// GE command ids (GUESSES from the command headers).
enum {
    CMD_SET_TEXTURE = 0x38,
    CMD_SET_RW_TEXTURE = 0x39,
    CMD_CLEAR_RW_TEXTURE_UINT = 0x09,
    CMD_CLEAR_RW_TEXTURE_FLOAT = 0x0a,
};

static inline void pushTextureCommand(EmDrawContext* context, unsigned int id, GE::ShaderStage stage, unsigned int slot,
                                      GE::Texture2D* texture) {
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(4, 8);
    GE::CommandArg arg;
    arg.stage = stage;
    cmd[0] = (id << 16) | 4;
    reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

EmTexture::~EmTexture() {
    GE::Engine::GetInstance()->Lock();
    GE::Texture2D* texture = m_texture;
    if (texture) {
        if (_InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&texture->m_ref), -1) == 1)
            GE::ResourceManager::GetInstancePtr()->Release(texture);
        m_texture = nullptr;
    }
    GE::Engine::GetInstance()->Unlock();
    EmTextureMemoryPool::m_pInstance->m_pool.Remove(m_handle);
}

struct EngineUnlockGuard {
    ~EngineUnlockGuard() { GE::Engine::GetInstance()->Unlock(); }
};

void EmTexture::Release() {
    EngineUnlockGuard guard;
    GE::Engine::GetInstance()->Lock();
    --m_ref_count;
    if (m_ref_count <= 0 && m_texture) {
        EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer.m_textures.Push(this);
    }
}

void EmTexture::AddReference() { ++m_ref_count; }

void* EmTexture::GetRawTexture() {
    if (m_texture) return m_texture->GetResource();
    return nullptr;
}

EmTextureFormat EmTexture::GetFormat() const {
    if (!m_texture) return (EmTextureFormat)0;
    return (EmTextureFormat)m_texture->m_desc->format;
}

void EmTexture::GetPixelSize(unsigned int* width, unsigned int* height) const {
    if (m_texture) {
        *width = m_texture->GetWidth();
        *height = m_texture->GetHeight();
    } else {
        *width = 0;
        *height = 0;
    }
}

void EmTexture::SetTexture(EmDrawContext* context, unsigned int slot) const {
    GE::Texture2D* texture = m_texture;
    if (!texture) return;
    texture->AddRef();
    pushTextureCommand(context, CMD_SET_TEXTURE, (GE::ShaderStage)4, slot, texture);
}

void EmTexture::SetVertexTexture(EmDrawContext* context, unsigned int slot) const {
    GE::Texture2D* texture = m_texture;
    if (!texture) return;
    texture->AddRef();
    pushTextureCommand(context, CMD_SET_TEXTURE, (GE::ShaderStage)0, slot, texture);
}

void EmTexture::SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const {
    GE::Texture2D* texture = m_texture;
    if (!texture) return;
    texture->AddRef();
    pushTextureCommand(context, CMD_SET_TEXTURE, stage, slot, texture);
}

void EmTexture::SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const {
    GE::Texture2D* texture = m_texture;
    if (!texture) return;
    texture->AddRef();
    pushTextureCommand(context, CMD_SET_RW_TEXTURE, stage, slot, texture);
}

struct ClearValue {
    unsigned int v[4];
};

void EmTexture::ClearRWTextureUint(EmDrawContext* context, const unsigned int values[4]) const {
    GE::Texture2D* texture = m_texture;
    if (!texture) return;
    texture->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_CLEAR_RW_TEXTURE_UINT << 16) | 6;
    cmd[1] = reinterpret_cast<unsigned long long>(texture);
    *reinterpret_cast<ClearValue*>(&cmd[2]) = *reinterpret_cast<const ClearValue*>(values);
}

void EmTexture::ClearRWTextureFloat(EmDrawContext* context, const float values[4]) const {
    GE::Texture2D* texture = m_texture;
    if (!texture) return;
    texture->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(6, 8);
    cmd[0] = (CMD_CLEAR_RW_TEXTURE_FLOAT << 16) | 6;
    cmd[1] = reinterpret_cast<unsigned long long>(texture);
    *reinterpret_cast<ClearValue*>(&cmd[2]) = *reinterpret_cast<const ClearValue*>(values);
}

}  // namespace Eva
}  // namespace XG
