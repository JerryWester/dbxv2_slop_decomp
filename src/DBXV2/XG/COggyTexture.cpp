#include "XG/COggyTexture.h"
#include "Eva/EmTexture.h"
#include "XG/Heap.h"

#include <string.h>

extern "C" {
__declspec(dllimport) void IggyGenericSetTextureFromResource(void* movie, unsigned short id, void* texture);
__declspec(dllimport) void IggyGenericInstallResourceFile(void* movie, void* data, unsigned int size, void* result);
}

namespace XG {

// The movie renderer's wrapper of a native texture.
void* sub_140039810(void* texture);
void sub_1400398e0(void* wrapped);

namespace {

const unsigned int kMagicLength = 7;

// GUESS: member names. A texture list file: this header, then the entries.
struct TextureFile {
    char magic[8];  // "oggytex"
    unsigned int count;
    unsigned int entries;  // offset in the file
};

struct TextureFileEntry {
    unsigned short id;
    short source;  // the id in the shared file, negative when the image is here
    unsigned int size;
    unsigned int data;  // offset in the file
    unsigned int unknown0c;
};

}  // namespace

COggyTexture::COggyTexture() {
    m_count = 0;
    m_entries = nullptr;
}

inline COggyTexture::~COggyTexture() { Release(); }

void COggyTexture::Load(const void* textures, unsigned int size, const void* names, unsigned int names_size,
                        void* movie) {
    if (names == nullptr || names_size == 0) {
        Load(textures, size, movie);
        return;
    }
    Release();
    if (textures == nullptr || size < kMagicLength) return;

    char magic[kMagicLength + 1];
    memcpy(magic, textures, kMagicLength);
    magic[kMagicLength] = '\0';
    if (strcmp(magic, "oggytex") != 0) return;
    memcpy(magic, names, kMagicLength);
    if (strcmp(magic, "oggytex") != 0) return;

    const char* shared_file = static_cast<const char*>(textures);
    const char* file = static_cast<const char*>(names);
    const TextureFile* shared_header = static_cast<const TextureFile*>(textures);
    const TextureFile* header = static_cast<const TextureFile*>(names);
    const TextureFileEntry* shared_entries =
        reinterpret_cast<const TextureFileEntry*>(shared_file + shared_header->entries);
    const TextureFileEntry* entries = reinterpret_cast<const TextureFileEntry*>(file + header->entries);

    m_count = header->count;
    m_entries = static_cast<Entry*>(HeapAlloc(nullptr, -1, nullptr, sizeof(Entry) * m_count, 16));
    memset(m_entries, 0, sizeof(Entry) * m_count);
    for (unsigned int i = 0; i < m_count; ++i) {
        const void* data;
        unsigned int data_size;
        if (entries[i].source < 0 && entries[i].size != 0 && entries[i].data != 0) {
            data = file + entries[i].data;
            data_size = entries[i].size;
        } else {
            data = nullptr;
            for (unsigned int j = 0; j < shared_header->count; ++j) {
                if (shared_entries[j].id == static_cast<unsigned short>(entries[i].source)) {
                    data = shared_file + shared_entries[j].data;
                    data_size = shared_entries[j].size;
                    break;
                }
            }
            if (data == nullptr) {
                Release();
                return;
            }
        }
        m_entries[i].texture = Eva::EmTexture::Instantiate(data, data_size, 0, 0);
        if (m_entries[i].texture != nullptr) {
            m_entries[i].wrapped = sub_140039810(m_entries[i].texture->GetRawTexture());
            if (m_entries[i].wrapped != nullptr) {
                IggyGenericSetTextureFromResource(movie, entries[i].id, m_entries[i].wrapped);
            }
        }
    }
}

void COggyTexture::Load(const void* textures, unsigned int size, void* movie) {
    Release();
    if (textures == nullptr || size < kMagicLength) return;

    char magic[kMagicLength + 1];
    memcpy(magic, textures, kMagicLength);
    magic[kMagicLength] = '\0';
    if (strcmp(magic, "oggytex") == 0) {
        const char* file = static_cast<const char*>(textures);
        const TextureFile* header = static_cast<const TextureFile*>(textures);
        const TextureFileEntry* entries = reinterpret_cast<const TextureFileEntry*>(file + header->entries);
        m_count = header->count;
        m_entries = static_cast<Entry*>(HeapAlloc(nullptr, -1, nullptr, sizeof(Entry) * m_count, 16));
        memset(m_entries, 0, sizeof(Entry) * m_count);
        for (unsigned int i = 0; i < m_count; ++i) {
            m_entries[i].texture = Eva::EmTexture::Instantiate(file + entries[i].data, entries[i].size, 0, 0);
            if (m_entries[i].texture != nullptr) {
                m_entries[i].wrapped = sub_140039810(m_entries[i].texture->GetRawTexture());
                if (m_entries[i].wrapped != nullptr) {
                    IggyGenericSetTextureFromResource(movie, entries[i].id, m_entries[i].wrapped);
                }
            }
        }
    } else {
        m_heap.Allocate(size);
        void* data = m_heap.GetData();
        memcpy(data, textures, size);
        IggyGenericInstallResourceFile(movie, data, size, nullptr);
    }
}

void* COggyTexture::WrapTexture(void* texture) { return sub_140039810(texture); }

void COggyTexture::UnwrapTexture(void* wrapped) {
    if (wrapped != nullptr) sub_1400398e0(wrapped);
}

// Not exact (0xaf of 0xb5 bytes): the game keeps m_entries in three registers
// across the loop where this keeps it in two.
void COggyTexture::Release() {
    if (m_entries != nullptr) {
        for (unsigned int i = 0; i < m_count; ++i) {
            if (m_entries[i].wrapped != nullptr) {
                sub_1400398e0(m_entries[i].wrapped);
                m_entries[i].wrapped = nullptr;
            }
            if (m_entries[i].texture != nullptr) {
                m_entries[i].texture->Uninstantiate();
                m_entries[i].texture = nullptr;
            }
        }
        HeapFree(m_entries);
        m_entries = nullptr;
    }
    m_count = 0;
    m_heap.Free();
}

int COggyTexture::IsLoaded() const { return m_entries != nullptr || m_heap.GetSize(); }

}  // namespace XG
