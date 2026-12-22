#include "XG/COggyTextTranslate.h"
#include <string.h>
#include <wchar.h>
#include "Game/Common/Message/OverrideMgr.h"
#include "XG/Heap.h"

namespace XG {

namespace {

template <typename T>
__forceinline T* AllocateArray(unsigned __int64 count) {
    return static_cast<T*>(HeapAlloc(nullptr, -1, nullptr, sizeof(T) * count, 16));
}

}  // namespace

unsigned int FindTexts(const wchar_t* text, unsigned int length, unsigned int capacity, unsigned int* offsets,
                       unsigned int* lengths);

COggyTextTranslate::COggyTextTranslate() {
    m_count = 0;
    m_entries = nullptr;
}

COggyTextTranslate::~COggyTextTranslate() { Clear(); }

inline void COggyTextTranslate::Clear() {
    m_count = 0;
    if (m_entries) {
        HeapFree(m_entries);
        m_entries = nullptr;
    }
}

void COggyTextTranslate::vf00(int count) {
    Clear();
    if (count != 0) {
        m_count = count;
        m_entries = AllocateArray<const void*>(m_count * 2);
        memset(m_entries, 0, sizeof(const void*) * 2 * static_cast<unsigned int>(count));
    }
}

int COggyTextTranslate::vf01() { return m_count; }

void COggyTextTranslate::vf02(int index, const void* name, const void* text) {
    m_entries[static_cast<unsigned int>(index)] = name;
    const wchar_t* replacement =
        Game::Common::Message::OverrideMgr::GetInstance()->Find(static_cast<const wchar_t*>(name));
    if (replacement) {
        m_entries[m_count + index] = replacement;
    } else {
        m_entries[m_count + index] = text;
    }
}

const void* COggyTextTranslate::GetName(unsigned int index) { return m_entries[index]; }

const void* COggyTextTranslate::GetText(unsigned int index) { return m_entries[m_count + index]; }

// Not exact (0x68f of 0x6a3 bytes): the same operations in the same order, but
// the game keeps result in rbp and the shared zero in r15, where this has them
// in r14 and rbp, with the spills that follow from it.
int COggyTextTranslate::Translate(void* context, const OggyText* text, OggyText* result,
                                  const OggyTextFormat* format) {
    OggyTextTranslate* translate = static_cast<OggyTextTranslate*>(context);
    if (text->length == 0) return 0;

    wchar_t* source = AllocateArray<wchar_t>(text->length + 1);
    memcpy(source, text->text, sizeof(wchar_t) * text->length);
    source[text->length] = L'\0';

    if (format->is_html && source[0] == L'<') {
        unsigned int count = FindTexts(source, text->length, 0, nullptr, nullptr);
        if (count == 0) {
            HeapFree(source);
            return 0;
        }
        unsigned int* offsets = AllocateArray<unsigned int>(count);
        unsigned int* lengths = AllocateArray<unsigned int>(count);
        if (FindTexts(source, text->length, count, offsets, lengths) != count) {
            HeapFree(source);
            HeapFree(lengths);
            HeapFree(offsets);
            return 0;
        }

        unsigned int longest = lengths[0];
        for (unsigned int i = 1; i < count; ++i) longest = lengths[i] > longest ? lengths[i] : longest;
        wchar_t* name = AllocateArray<wchar_t>(longest + 1);
        const wchar_t** new_texts = AllocateArray<const wchar_t*>(count);
        unsigned int* new_lengths = AllocateArray<unsigned int>(count);
        for (unsigned int i = 0; i < count; ++i) {
            new_texts[i] = source + offsets[i];
            new_lengths[i] = lengths[i];
            memcpy(name, new_texts[i], sizeof(wchar_t) * new_lengths[i]);
            name[new_lengths[i]] = L'\0';
            for (unsigned int j = 0; j < static_cast<unsigned int>(translate->vf01()); ++j) {
                if (translate->GetName(j) && wcscmp(name, static_cast<const wchar_t*>(translate->GetName(j))) == 0) {
                    new_texts[i] = static_cast<const wchar_t*>(translate->GetText(j));
                    if (new_texts[i] == nullptr) {
                        new_lengths[i] = 0;
                    } else {
                        new_lengths[i] = static_cast<unsigned int>(wcslen(new_texts[i]));
                    }
                    break;
                }
            }
        }

        result->length = 0;
        unsigned int position = 0;
        for (unsigned int i = 0; i < count; ++i) {
            result->length += offsets[i] - position;
            result->length += new_lengths[i];
            position = offsets[i] + lengths[i];
        }
        result->length += text->length - position;

        result->text = AllocateArray<wchar_t>(result->length + 1);
        unsigned int read = 0;
        unsigned int write = 0;
        for (unsigned int i = 0; i < count; ++i) {
            unsigned int offset = offsets[i];
            if (offset > read) {
                unsigned int size = offset - read;
                memcpy(result->text + write, text->text + read, sizeof(wchar_t) * size);
                write += size;
                read = offset;
            }
            memcpy(result->text + write, new_texts[i], sizeof(wchar_t) * new_lengths[i]);
            write += new_lengths[i];
            read += lengths[i];
        }
        if (text->length > static_cast<int>(read)) {
            unsigned int size = text->length - read;
            memcpy(result->text + write, text->text + read, sizeof(wchar_t) * size);
        }
        result->text[result->length] = L'\0';

        HeapFree(new_lengths);
        HeapFree(new_texts);
        HeapFree(name);
        HeapFree(lengths);
        HeapFree(offsets);
        HeapFree(source);
        return 1;
    }

    for (unsigned int i = 0; i < static_cast<unsigned int>(translate->vf01()); ++i) {
        if (translate->GetName(i) && wcscmp(source, static_cast<const wchar_t*>(translate->GetName(i))) == 0) {
            result->length = static_cast<int>(wcslen(static_cast<const wchar_t*>(translate->GetText(i))));
            result->text = AllocateArray<wchar_t>(result->length + 1);
            memcpy(result->text, translate->GetText(i), sizeof(wchar_t) * result->length);
            result->text[result->length] = L'\0';
            HeapFree(source);
            return 1;
        }
    }
    HeapFree(source);
    return 0;
}

// Finds the texts between the tags of a marked up string. Returns how many
// there are, also when they do not fit. A length of 0 means up to the end.
unsigned int FindTexts(const wchar_t* text, unsigned int length, unsigned int capacity, unsigned int* offsets,
                       unsigned int* lengths) {
    if (length == 0) length = static_cast<unsigned int>(wcslen(text));
    if (length < 1) return 0;

    unsigned int count = 0;
    for (int i = -1; i < static_cast<int>(length); ++i) {
        if (i < 0 || text[i] == L'>') {
            unsigned int size = 0;
            for (unsigned int j = i + 1; j < length; ++j) {
                if (text[j] == L'<') break;
                ++size;
            }
            if (size != 0) {
                if (count < capacity) {
                    offsets[count] = i + 1;
                    lengths[count] = size;
                }
                ++count;
                i += size;
            }
        }
    }
    return count;
}

void COggyTextTranslate::FreeText(void*, void* text) { HeapFree(text); }

}  // namespace XG
