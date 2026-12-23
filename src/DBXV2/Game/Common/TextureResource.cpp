#include "XG/Heap.h"
#include <unordered_map>
#include "XG/Monitor.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/TextureResource.h"

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(TextureResource) == 0x48, "TextureResource size");
static_assert(offsetof(TextureResource, m_path) == 0x08, "TextureResource::m_path offset");
static_assert(offsetof(TextureResource, m_unk28) == 0x28, "TextureResource::m_unk28 offset");
static_assert(offsetof(TextureResource, m_file) == 0x30, "TextureResource::m_file offset");
static_assert(offsetof(TextureResource, m_texture) == 0x38, "TextureResource::m_texture offset");
static_assert(offsetof(TextureResource, m_state) == 0x40, "TextureResource::m_state offset");

struct TextureCacheEntry {
    Eva::EmTextureContainer* texture;  // 0x00
    int ref_count;                     // 0x08
    int pad0c;                         // 0x0c
};

using TextureCacheMap = std::unordered_map<std::string, TextureCacheEntry>;

struct TextureCacheManager {
    TextureCacheMap cache;                                    // 0x00..0x40
    Eva::EmTextureContainer* (*create_cb)();                  // 0x40
    void (*release_cb)(Eva::EmTextureContainer*);             // 0x48
    Monitor monitor;                                          // 0x50..0x78

    TextureCacheManager() : cache(), create_cb(nullptr), release_cb(nullptr), monitor(0) {}
    ~TextureCacheManager() {}
};

static TextureCacheManager s_manager;

namespace {

template <typename Result, std::size_t slot>
__forceinline Result callHandle(const Battle::CharacterFileHandle* handle) {
    using Method = Result (*)(const Battle::CharacterFileHandle*);
    const auto* methods = *reinterpret_cast<const Method* const*>(handle);
    return methods[slot](handle);
}

}  // namespace

TextureResource::TextureResource()
    : m_path(), m_unk28(0), m_file(nullptr), m_texture(nullptr), m_state(0) {}

TextureResource::~TextureResource() {
    Release();
}

void TextureResource::Release() {
    if (m_texture != nullptr) {
        m_texture = nullptr;
        MonitorLock lock(s_manager.monitor);
        TextureCacheMap::iterator it = s_manager.cache.find(m_path);
        if (it != s_manager.cache.end()) {
            --it->second.ref_count;
            if (it->second.ref_count <= 0) {
                if (s_manager.release_cb != nullptr) {
                    s_manager.release_cb(it->second.texture);
                }
                s_manager.cache.erase(it);
            }
        }
    }
    if (m_file != nullptr) {
        ReleaseFile(m_file);
        m_file = nullptr;
    }
    m_path.clear();
    m_unk28 = 0;
    m_state = 0;
}

void TextureResource::Update() {
    switch (m_state) {
    case 1:
        if (m_file != nullptr && callHandle<int, 1>(m_file) != 0) {
            if (m_texture == nullptr) {
                int created;
                {
                    MonitorLock lock(s_manager.monitor);
                    created = 0;
                    TextureCacheMap::iterator it = s_manager.cache.find(m_path);
                    if (it != s_manager.cache.end()) {
                        m_texture = it->second.texture;
                        ++it->second.ref_count;
                    } else if (s_manager.create_cb != nullptr) {
                        m_texture = s_manager.create_cb();
                        if (m_texture != nullptr) {
                            TextureCacheEntry entry;
                            entry.texture = m_texture;
                            entry.ref_count = 1;
                            s_manager.cache.insert(TextureCacheMap::value_type(m_path, entry));
                            created = 1;
                        }
                    }
                }
                if (created == 0) {
                    m_state = 2;
                    break;
                }
            }
            const void* data = callHandle<const void*, 4>(m_file);
            if (m_texture->Create(data, m_unk28, 0) != 0) {
                Release();
                break;
            }
            m_state = 2;
        }
        break;
    case 2:
        if (m_texture->IsCreated() != 0) {
            if (m_file != nullptr) {
                ReleaseFile(m_file);
                m_file = nullptr;
            }
            m_state = 3;
        }
        break;
    }
}

void TextureResource::Request(const char* path, int a, int b) {
    Release();
    m_path = path;
    m_unk28 = static_cast<unsigned int>(a);
    m_file = RequestFile(path, 1, static_cast<unsigned int>(b));
    m_state = 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
