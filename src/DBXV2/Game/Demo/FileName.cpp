#include "Game/Demo/FileName.h"
#include "XG/Heap.h"
#include <string.h>
#include <string>

namespace XG { namespace Game { namespace Demo {

namespace {
const char* s_tags[] = {"_S", "_L", "_R", "_A"};  // 0x141496df8
}

void FileHeader::Check(FileHeader* file) {
    if (file->m_magic[0] != '!' && strncmp(file->m_magic + 1, "DEM", 3) == 0 && 0xfffe == file->m_byteOrder) {
        file->m_magic[0] = '!';
    }
}

int HasTag(const char* name) {
    if (!name) return 0;
    std::string text = name;
    int found = 0;
    for (unsigned int i = 0; i < sizeof(s_tags) / sizeof(s_tags[0]); ++i) {
        if (text.find(s_tags[i]) <= 3) {
            found = 1;
            break;
        }
    }
    return found;
}

const char* GetName78(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[15]) return texts + record->m_values[15];
    return nullptr;
}

const char* GetName10(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[2]) return texts + record->m_values[2];
    return nullptr;
}

const char* GetName00(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[0]) return texts + record->m_values[0];
    return nullptr;
}

const char* GetName08(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[1]) return texts + record->m_values[1];
    return nullptr;
}

const void* FileHeader::GetSection28() const {
    if (m_count0c > 0 && m_section28 >= kSize) return reinterpret_cast<const char*>(this) + m_section28;
    return nullptr;
}

const char* GetName38(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[7]) return texts + record->m_values[7];
    return nullptr;
}

const char* GetName10(const FileRecord* record, const char* texts, int index) {
    if (!texts || static_cast<unsigned int>(index) > 2) return nullptr;
    if (!record->m_values[2 + index]) return nullptr;
    return texts + record->m_values[2 + index];
}

const char* GetName68(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[13]) return texts + record->m_values[13];
    return nullptr;
}

const char* GetName40(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[8]) return texts + record->m_values[8];
    return nullptr;
}

const void* FileHeader::GetSection20() const {
    if (m_section20 < kSize) return nullptr;
    return reinterpret_cast<const char*>(this) + m_section20;
}

const void* FileHeader::GetSection38() const {
    if (m_section38 < kSize) return nullptr;
    return reinterpret_cast<const char*>(this) + m_section38;
}

const void* FileHeader::GetSection30() const {
    if (m_section30 < kSize) return nullptr;
    return reinterpret_cast<const char*>(this) + m_section30;
}

const char* GetName20(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[4]) return texts + record->m_values[4];
    return nullptr;
}

const char* GetName18(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[3]) return texts + record->m_values[3];
    return nullptr;
}

const char* GetName48(const FileRecord* record, const char* texts, int index) {
    if (static_cast<unsigned int>(index) > 3 || !texts) return nullptr;
    if (!record->m_values[9 + index]) return nullptr;
    return texts + record->m_values[9 + index];
}

const char* GetName30(const FileRecord* record, const char* texts) {
    if (texts && record->m_values[6]) return texts + record->m_values[6];
    return nullptr;
}
}}}
