#include "Eva/EmTextureContainer.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmShader.h"
#include "XG/Heap.h"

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

template <class T>
static inline void appendTexturePointer(EmPtrArray<T>& textures, T* texture) {
    if (textures.m_count == textures.m_capacity) textures.Reserve(textures.m_capacity * 2);
    textures.m_data[textures.m_count] = texture;
    ++textures.m_count;
}

// Bit 16 of the create flags: the caller already reserved the pointer array.
static const unsigned int CREATE_RESERVED = 0x10000;

EmTextureContainer::EmTextureContainer(void*) {
    m_textures.m_data = XG_NEW EmTexture*[1];
    m_textures.m_capacity = 1;
    m_textures.m_count = 0;
    m_data = nullptr;
}

EmTextureContainer::~EmTextureContainer() {
    Release();
    if (m_textures.m_data) delete[] m_textures.m_data;
}

void EmTextureContainer::Uninstantiate() { delete this; }

EmTextureContainer* EmTextureContainer::Instantiate(const char* name, int line, const char* file, void* owner) {
    return new (name, line, file) EmTextureContainer(owner);
}

EmTextureContainer* EmTextureContainer::Instantiate(const char*, int, const char*, const void* data,
                                                    unsigned int flags, unsigned int option, EmResult* result) {
    EmTextureContainer* container = XG_NEW EmTextureContainer(nullptr);
    EmResult created = container->Create(data, flags, option);
    if (result) *result = created;
    if (created == 0) return container;
    container->Release();
    return nullptr;
}

// As in Eva/EmTexture. GUESS: name.
struct EngineUnlockGuard {
    ~EngineUnlockGuard() { GE::Engine::GetInstance()->Unlock(); }
};

void EmTextureContainer::Release() {
    for (unsigned int i = 0; i < m_textures.m_count; ++i) {
        EmTexture* texture = m_textures.m_data[i];
        if (!texture) continue;
        EngineUnlockGuard guard;
        GE::Engine::GetInstance()->Lock();
        if (--texture->m_ref_count > 0) continue;
        if (texture->m_texture) {
            EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer.m_textures.Push(texture);
        }
    }
    m_textures.m_count = 0;
}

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


EmResult EmTextureContainer::createContainerFromEmb(const EMB_HEADER* header, unsigned int flags,
                                                   unsigned int option) {
    unsigned int count = header->count;
    EmResult result = (EmResult)0;
    if (!(flags & CREATE_RESERVED)) m_textures.Reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        EmTextureDesc desc;
        desc.data = header->GetData(i);
        desc.size = header->GetSize(i);
        desc.flags = flags;
        desc.unk10 = option;
        EmTexture* texture = nullptr;
        if (desc.data && desc.size) {
            texture = EmTexture::instantiate(desc);
            if (texture) {
                appendTexturePointer(m_textures, texture);
                ++texture->m_ref_count;
            } else {
                result = (EmResult)-1;
            }
        } else {
            appendTexturePointer(m_textures, texture);
        }
    }
    return result;
}

EmResult EmTextureContainer::createAddContainerFromEmb(const EMB_HEADER* header, unsigned int flags,
                                                      unsigned int option) {
    unsigned int needed = header->count + m_textures.m_count;
    if (needed > m_textures.m_capacity) m_textures.Reserve(needed);
    return createContainerFromEmb(header, flags | CREATE_RESERVED, option);
}

EmResult EmTextureContainer::createContainerFromDds(const void* data, unsigned int size, unsigned int flags,
                                                   unsigned int option) {
    EmTextureDesc desc;
    desc.data = data;
    desc.size = size;
    desc.flags = flags;
    desc.unk10 = option;
    EmTexture* texture = EmTexture::instantiate(desc);
    if (texture) {
        appendTexturePointer(m_textures, texture);
        ++texture->m_ref_count;
        return (EmResult)0;
    }
    return (EmResult)-1;
}

EmResult EmTextureContainer::createAddContainerFromDds(const void* data, unsigned int size, unsigned int flags,
                                                      unsigned int option) {
    unsigned int needed = m_textures.m_count + 1;
    if (needed > m_textures.m_capacity) m_textures.Reserve(needed);
    return createContainerFromDds(data, size, flags | CREATE_RESERVED, option);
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
