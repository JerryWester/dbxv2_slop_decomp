#include "XG/COggyTextureSubstitution.h"
#include <string.h>
#include <wchar.h>
#include "XG/COggyTexture.h"
#include "XG/Heap.h"
#include "XG/OggyManager.h"

// Movie library entry point this wrapper calls. GUESS: parameter names.
extern "C" __declspec(dllimport) void IggyTextureSubstitutionFlush(void* texture, int destroy);

namespace XG {

COggyTextureSubstitution::COggyTextureSubstitution() {
    m_count = 0;
    m_entries = nullptr;
}

COggyTextureSubstitution::~COggyTextureSubstitution() {
    Clear();
    while (m_flushes.size() > 0) FlushTextures();
}

// One frame of the countdowns; textures that reach the end are let go.
__forceinline void COggyTextureSubstitution::FlushTextures() {
    for (std::list<Flush>::iterator it = m_flushes.begin(); it != m_flushes.end();) {
        if (it->countdown) {
            --it->countdown;
            ++it;
        } else {
            IggyTextureSubstitutionFlush(it->wrapped, 1);
            it = m_flushes.erase(it);
        }
    }
}

__forceinline void COggyTextureSubstitution::ClearEntry(unsigned int index) {
    if (m_entries[index].name) {
        HeapFree(m_entries[index].name);
        m_entries[index].name = nullptr;
    }
    if (m_entries[index].wrapped) {
        QueueFlush(m_entries[index].wrapped);
        m_entries[index].wrapped = nullptr;
    }
}

__forceinline void COggyTextureSubstitution::Clear() {
    for (unsigned int i = 0; i < m_count; ++i) ClearEntry(i);
    m_count = 0;
    if (m_entries) {
        delete[] m_entries;
        m_entries = nullptr;
    }
}

void COggyTextureSubstitution::SetCount(unsigned int count) {
    Clear();
    if (count != 0) {
        m_count = count;
        m_entries = new (nullptr, -1, nullptr) Entry[count];
        memset(m_entries, 0, sizeof(Entry) * count);
    }
}

void COggyTextureSubstitution::AddCount(unsigned int count) {
    if (count == 0) return;
    Entry* old_entries = m_entries;
    unsigned int total = m_count + count;
    m_entries = new (nullptr, -1, nullptr) Entry[total];
    memset(m_entries, 0, sizeof(Entry) * total);
    memcpy(m_entries, old_entries, sizeof(Entry) * m_count);
    if (old_entries) delete[] old_entries;
    m_count = total;
}

int COggyTextureSubstitution::GetCount() const { return m_count; }

void COggyTextureSubstitution::SetTexture(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                                          unsigned int height) {
    ClearEntry(index);
    if (name) {
        unsigned int length = static_cast<unsigned int>(wcslen(name));
        m_entries[index].name =
            static_cast<wchar_t*>(HeapAlloc(nullptr, -1, nullptr, sizeof(wchar_t) * (length + 1), 16));
        memcpy(m_entries[index].name, name, sizeof(wchar_t) * length);
        m_entries[index].name[length] = L'\0';
    }
    m_entries[index].texture = texture;
    m_entries[index].width = width;
    m_entries[index].height = height;
    m_entries[index].wrapped = nullptr;
}

const wchar_t* COggyTextureSubstitution::GetName(unsigned int index) const { return m_entries[index].name; }

const void* COggyTextureSubstitution::GetConstTexture(unsigned int index) const { return m_entries[index].texture; }

void* COggyTextureSubstitution::GetTexture(unsigned int index) { return m_entries[index].texture; }

unsigned int COggyTextureSubstitution::GetWidth(unsigned int index) const { return m_entries[index].width; }

unsigned int COggyTextureSubstitution::GetHeight(unsigned int index) const { return m_entries[index].height; }

void COggyTextureSubstitution::Update() { FlushTextures(); }

void COggyTextureSubstitution::QueueFlush(void* wrapped) {
    Flush flush = {wrapped, 1};
    m_flushes.push_back(flush);
}

__forceinline void* COggyTextureSubstitution::Open(unsigned int index, int* width, int* height, void** destroy) {
    void* texture = GetTexture(index);
    *width = GetWidth(index);
    *height = GetHeight(index);
    *destroy = nullptr;
    m_entries[index].wrapped = COggyTexture::WrapTexture(texture);
    return m_entries[index].wrapped;
}

void* COggyTextureSubstitution::CreateTexture(void* context, const wchar_t* name, int* width, int* height,
                                              void** destroy) {
    if (context == nullptr) {
        OggyManager* manager = sub_140790710();
        unsigned int set_count = manager->GetTextureSetCount();
        for (unsigned int i = 0; i < set_count; ++i) {
            COggyTextureSubstitution* set = dynamic_cast<COggyTextureSubstitution*>(manager->GetTextureSet(i));
            if (set == nullptr) continue;
            for (unsigned int j = 0; j < static_cast<unsigned int>(set->GetCount()); ++j) {
                if (set->GetTexture(j) && set->GetName(j) && wcscmp(set->GetName(j), name) == 0) {
                    return set->Open(j, width, height, destroy);
                }
            }
        }
    } else {
        COggyTextureSubstitution* set = static_cast<COggyTextureSubstitution*>(context);
        for (unsigned int i = 0; i < static_cast<unsigned int>(set->GetCount()); ++i) {
            if (set->GetTexture(i) && set->GetName(i) && wcscmp(set->GetName(i), name) == 0) {
                return set->Open(i, width, height, destroy);
            }
        }
    }
    return nullptr;
}

void COggyTextureSubstitution::DestroyTexture(void*, void*, void* texture) { COggyTexture::UnwrapTexture(texture); }

}  // namespace XG
