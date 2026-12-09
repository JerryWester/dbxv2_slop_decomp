#include "Eva/EmTextureContainer.h"

namespace XG {
namespace Eva {

enum EmResult : int {};

enum { CMD_SET_TEXTURE = 0x38 };

static inline unsigned int textureByteSize(const EmTexture* texture) {
    if (!texture->m_texture) return 0;
    return texture->m_texture->QuerySize();
}

static const unsigned int EMB_MAGIC = 0x424d4523;  // "#EMB"
static const unsigned int DDS_MAGIC = 0x20534444;  // "DDS "

const EmTexture* EmTextureContainer::GetTexture(unsigned int index) const { return m_textures.m_data[index]; }

EmResult EmTextureContainer::Create(const void* data, unsigned int flags, unsigned int option) {
    if (m_data != data) {
        Release();
        m_data = data;
    }
    if (!m_data) return (EmResult)0;
    volatile unsigned int magic = EMB_MAGIC;
    if (*static_cast<const unsigned int*>(data) == magic)
        return createContainerFromEmb(static_cast<const EMB_HEADER*>(data), flags, option);
    return (EmResult)-1;
}

EmResult EmTextureContainer::CreateAdd(const void* data, unsigned int flags, unsigned int option) {
    if (m_data != data) m_data = data;
    if (!m_data) return (EmResult)0;
    volatile unsigned int magic = EMB_MAGIC;
    if (*static_cast<const unsigned int*>(data) == magic)
        return createAddContainerFromEmb(static_cast<const EMB_HEADER*>(data), flags, option);
    return (EmResult)-1;
}

EmResult EmTextureContainer::CreateAddDds(const void* data, unsigned int size, unsigned int flags,
                                          unsigned int option) {
    if (m_data != data) m_data = data;
    if (!m_data) return (EmResult)0;
    if (*static_cast<const unsigned int*>(data) == DDS_MAGIC)
        return createAddContainerFromDds(data, size, flags, option);
    return (EmResult)-1;
}

unsigned int EmTextureContainer::GetByteSize() const {
    unsigned int total = 0;
    for (unsigned int i = 0; i < m_textures.m_count; ++i) {
        EmTexture* texture = m_textures.m_data[i];
        if (texture) {
            total += textureByteSize(texture);
        }
    }
    return total;
}

int EmTextureContainer::IsCreated() const {
    for (unsigned int i = 0; i < m_textures.m_count; ++i) {
        EmTexture* texture = m_textures.m_data[i];
        if (texture) {
            GE::Texture2D* resource = texture->m_texture;
            if (!resource || !resource->GetResource()) return 0;
        }
    }
    return 1;
}

template <class T>
static inline void appendTexturePointer(EmPtrArray<T>& textures, T* texture) {
    if (textures.m_count == textures.m_capacity) textures.Reserve(textures.m_capacity * 2);
    textures.m_data[textures.m_count] = texture;
    ++textures.m_count;
}

unsigned int EmTextureContainer::AddTexture(EmTexture* texture) {
    appendTexturePointer(m_textures, texture);
    ++texture->m_ref_count;
    return m_textures.m_count - 1;
}

void EmTextureContainer::SetTexture(EmDrawContext* context, unsigned int slot, unsigned int index) const {
    if (index < m_textures.m_count) {
        EmTexture* texture = m_textures.m_data[index];
        if (texture) texture->SetTexture(context, slot);
    }
}

void EmTextureContainer::SetVertexTexture(EmDrawContext* context, unsigned int slot, unsigned int index) const {
    EmTexture* texture = m_textures.m_data[index];
    if (!texture) return;
    GE::Texture2D* resource = texture->m_texture;
    if (!resource) return;
    resource->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(4, 8);
    GE::CommandArg arg;
    arg.stage = (GE::ShaderStage)0;
    cmd[0] = (CMD_SET_TEXTURE << 16) | 4;
    reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(resource);
}

}  // namespace Eva
}  // namespace XG
