#include "XG/Heap.h"
#include "Game/Menu/OsqViewParam.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::operator=(const basic_string<wchar_t>&);  // 0x14058d6c0
}

namespace XG { namespace Game { namespace Menu {
namespace {
// GUESS: the retail code makes both tables anew at every use.
inline unsigned ItemCountOf(unsigned chapter) {
    const unsigned counts[OsqViewParam::kChapterCount] = {4, 4, 2, 2, 3, 2, 3, 0, 0, 3};
    return counts[chapter];
}

// Whether the chapter itself counts too.
inline int CountsItself(unsigned chapter) {
    const int flags[OsqViewParam::kChapterCount] = {1, 1, 1, 1, 1, 1, 1, 0, 1, 1};
    return flags[chapter];
}
}  // namespace

OsqViewParam::OsqViewParam() {
    for (int i = 0; i < kChapterCount; ++i) {
        m_chapters248[i].m_value40 = 0;
        m_chapters248[i].m_value44 = 0;
        m_chapters248[i].m_value48 = 0;
        m_chapters248[i].m_value70 = 0;
        m_chapters248[i].m_is_done74 = 0;
        for (int j = 0; j < kItemCount; ++j) {
            m_chapters248[i].m_items78[j].m_is_done00 = 0;
            m_chapters248[i].m_items78[j].m_value04 = 0;
        }
    }
}

inline OsqViewParam::~OsqViewParam() {}

// Retail calls the assignment of the single texts and expands it in the loops. The loops
// write out what operator= does, because it is declared as called above.
void OsqViewParam::Copy(const OsqViewParam& other) {
    m_text08 = other.m_text08;
    m_text28 = other.m_text28;
    for (unsigned i = 0; i < 2; ++i) {
        {
            std::wstring& to = m_texts48[i];
            const std::wstring& from = other.m_texts48[i];
            if (&to != &from) to.assign(from.c_str(), from.size());
        }
    }
    m_text88 = other.m_text88;
    m_texta8 = other.m_texta8;
    m_textc8 = other.m_textc8;
    m_texte8 = other.m_texte8;
    m_text108 = other.m_text108;
    for (unsigned i = 0; i < 4; ++i) {
        {
            std::wstring& to = m_texts128[i];
            const std::wstring& from = other.m_texts128[i];
            if (&to != &from) to.assign(from.c_str(), from.size());
        }
    }
    m_text1a8 = other.m_text1a8;
    m_text1c8 = other.m_text1c8;
    m_text1e8 = other.m_text1e8;
    m_text208 = other.m_text208;
    m_text228 = other.m_text228;
    for (unsigned i = 0; i < kChapterCount; ++i) {
        {
            std::wstring& to = m_chapters248[i].m_text00;
            const std::wstring& from = other.m_chapters248[i].m_text00;
            if (&to != &from) to.assign(from.c_str(), from.size());
        }
        {
            std::wstring& to = m_chapters248[i].m_text20;
            const std::wstring& from = other.m_chapters248[i].m_text20;
            if (&to != &from) to.assign(from.c_str(), from.size());
        }
        m_chapters248[i].m_value40 = other.m_chapters248[i].m_value40;
        m_chapters248[i].m_value44 = other.m_chapters248[i].m_value44;
        m_chapters248[i].m_value48 = other.m_chapters248[i].m_value48;
        {
            std::wstring& to = m_chapters248[i].m_text50;
            const std::wstring& from = other.m_chapters248[i].m_text50;
            if (&to != &from) to.assign(from.c_str(), from.size());
        }
        m_chapters248[i].m_value70 = other.m_chapters248[i].m_value70;
        m_chapters248[i].m_is_done74 = other.m_chapters248[i].m_is_done74;
        for (unsigned j = 0; j < kItemCount; ++j) {
            m_chapters248[i].m_items78[j].m_is_done00 = other.m_chapters248[i].m_items78[j].m_is_done00;
            m_chapters248[i].m_items78[j].m_value04 = other.m_chapters248[i].m_items78[j].m_value04;
            {
                std::wstring& to = m_chapters248[i].m_items78[j].m_text08;
                const std::wstring& from = other.m_chapters248[i].m_items78[j].m_text08;
                if (&to != &from) to.assign(from.c_str(), from.size());
            }
            {
                std::wstring& to = m_chapters248[i].m_items78[j].m_text28;
                const std::wstring& from = other.m_chapters248[i].m_items78[j].m_text28;
                if (&to != &from) to.assign(from.c_str(), from.size());
            }
        }
        m_chapters248[i].m_entries198 = other.m_chapters248[i].m_entries198;
    }
}

unsigned OsqViewParam::GetProgress(unsigned chapter) const {
    unsigned count = 0;
    unsigned done = 0;
    unsigned entries_done = 0;
    if (CountsItself(chapter)) {
        ++count;
        if (m_chapters248[chapter].m_is_done74) ++done;
    }
    count += ItemCountOf(chapter);
    for (unsigned i = 0; i < ItemCountOf(chapter); ++i) {
        if (m_chapters248[chapter].m_items78[i].m_is_done00) ++done;
    }
    const std::vector<Entry>& entries = m_chapters248[chapter].m_entries198;
    std::vector<Entry>::const_iterator entry = entries.begin();
    size_t entry_total = entries.size();
    unsigned entry_count = static_cast<unsigned>(entry_total);
    for (size_t i = 0; i < entry_total; ++i, ++entry) {
        if (entry->m_is_done00) ++entries_done;
    }
    if (count == 0) {
        if (entry_count == 0) return 0;
        return entries_done * 1000 / entry_count;
    }
    if (entry_count == 0) return done * 1000 / count;
    return entries_done * 300 / entry_count + done * 700 / count;
}

unsigned OsqViewParam::GetTotalProgress() const {
    unsigned count = 0;
    unsigned done = 0;
    unsigned entry_count = 0;
    unsigned entries_done = 0;
    for (unsigned chapter = 0; chapter < kChapterCount; ++chapter) {
        if (CountsItself(chapter)) {
            ++count;
            if (m_chapters248[chapter].m_is_done74) ++done;
        }
        count += ItemCountOf(chapter);
        for (unsigned i = 0; i < ItemCountOf(chapter); ++i) {
            if (m_chapters248[chapter].m_items78[i].m_is_done00) ++done;
        }
        const std::vector<Entry>& entries = m_chapters248[chapter].m_entries198;
        std::vector<Entry>::const_iterator entry = entries.begin();
        size_t entry_total = entries.size();
        unsigned chapter_done = 0;
        entry_count += static_cast<unsigned>(entry_total);
        for (size_t i = 0; i < entry_total; ++i, ++entry) {
            if (entry->m_is_done00) ++chapter_done;
        }
        entries_done += chapter_done;
    }
    if (count == 0) {
        if (entry_count == 0) return 0;
        return entries_done * 1000 / entry_count;
    }
    if (entry_count == 0) return done * 1000 / count;
    return entries_done * 300 / entry_count + done * 700 / count;
}

const std::wstring& OsqViewParam::GetText208() const { return m_text208; }
const std::wstring& OsqViewParam::GetText228() const { return m_text228; }
const std::wstring& OsqViewParam::GetText1a8() const { return m_text1a8; }
const std::wstring& OsqViewParam::GetText1c8() const { return m_text1c8; }
const std::wstring& OsqViewParam::GetText1e8() const { return m_text1e8; }
const std::wstring& OsqViewParam::GetText128(int index) const { return m_texts128[index]; }
const std::wstring& OsqViewParam::GetText88() const { return m_text88; }

unsigned OsqViewParam::GetItemCount(unsigned chapter) { return ItemCountOf(chapter); }

int OsqViewParam::GetItemValue(unsigned chapter, unsigned item) const {
    return m_chapters248[chapter].m_items78[item].m_value04;
}

const std::wstring& OsqViewParam::GetItemText28(unsigned chapter, unsigned item) const {
    return m_chapters248[chapter].m_items78[item].m_text28;
}

const std::wstring& OsqViewParam::GetItemText08(unsigned chapter, unsigned item) const {
    return m_chapters248[chapter].m_items78[item].m_text08;
}
}}}  // namespace XG::Game::Menu
