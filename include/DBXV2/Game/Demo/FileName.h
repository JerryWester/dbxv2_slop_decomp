#pragma once
#include <cstdint>

// The cutscene file (*.dem) and the names in it. A record keeps a name as an
// offset into the text block of the file, 0 if it has none.
// GUESS: all names here. The records of the sections differ; until the code
// that walks them is written, only the place of the name in each is known.
namespace XG { namespace Game { namespace Demo {

struct FileHeader {
    enum { kSize = 0x40 };

    // Marks the file as checked if its magic and byte order are right.
    static void Check(FileHeader* file);  // 0x14038a060

    const void* GetSection20() const;  // 0x14038a3b0
    const void* GetSection28() const;  // 0x14038a310
    const void* GetSection30() const;  // 0x14038a3f0
    const void* GetSection38() const;  // 0x14038a3d0

    char m_magic[4];  // "#DEM", "!DEM" once checked
    std::uint16_t m_byteOrder;
    std::uint16_t m_unknown06;
    int m_unknown08;
    int m_count0c;  // section +0x28 is empty without it
    std::uint64_t m_unknown10[2];
    // From the start of the file; below the size of the header: no section.
    std::uint64_t m_section20;
    std::uint64_t m_section28;
    std::uint64_t m_section30;
    std::uint64_t m_section38;
};
static_assert(sizeof(FileHeader) == FileHeader::kSize, "offsets of the sections start behind it");

// Whether one of the tags _S, _L, _R and _A starts within the first four
// characters of the name.
int HasTag(const char* name);  // 0x14038a0a0

struct FileRecord {
    std::uint64_t m_values[16];
};

const char* GetName00(const FileRecord* record, const char* texts);             // 0x14038a2d0
const char* GetName08(const FileRecord* record, const char* texts);             // 0x14038a2f0
const char* GetName10(const FileRecord* record, const char* texts);             // 0x14038a2b0
const char* GetName10(const FileRecord* record, const char* texts, int index);  // 0x14038a350, one of 3
const char* GetName18(const FileRecord* record, const char* texts);             // 0x14038a430
const char* GetName20(const FileRecord* record, const char* texts);             // 0x14038a410
const char* GetName30(const FileRecord* record, const char* texts);             // 0x14038a470
const char* GetName38(const FileRecord* record, const char* texts);             // 0x14038a330
const char* GetName40(const FileRecord* record, const char* texts);             // 0x14038a390
const char* GetName48(const FileRecord* record, const char* texts, int index);  // 0x14038a450, one of 4
const char* GetName68(const FileRecord* record, const char* texts);             // 0x14038a370
const char* GetName78(const FileRecord* record, const char* texts);             // 0x14038a290
}}}
