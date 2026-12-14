#include "Game/Quest/QxdData.h"

#include <string.h>

namespace XG {
namespace Game {
namespace Quest {

namespace {

// Turns an offset from the file start into one from the record.
inline void Rebase(unsigned int& offset, const void* record, const void* file) {
    if (offset) {
        offset = offset - static_cast<unsigned int>(reinterpret_cast<unsigned long long>(record)) +
                 static_cast<unsigned int>(reinterpret_cast<unsigned long long>(file));
    }
}

}  // namespace

int PrepareQml(QxdHeader* file) {
    if (file && file->m_magic00[0] != '!' && strncmp(file->m_magic00 + 1, "QML", 3) == 0 &&
        0xfffe == file->m_bom04) {
        int count = file->m_count08;
        file->m_magic00[0] = '!';
        if (count > 0) {
            return count;
        }
    }
    return 0;
}

void PrepareQxd(QxdFile* file) {
    if (!file || file->m_magic00[0] == '!' || strncmp(file->m_magic00 + 1, "QXD", 3) != 0 ||
        0xfffe != file->m_bom04) {
        return;
    }
    for (int i = 0; i < file->m_count08; ++i) {
        QxdQuest* quest = file->GetQuest(i);
        Rebase(quest->m_offset24, quest, file);
        Rebase(quest->m_offset5c, quest, file);
        Rebase(quest->m_offset64, quest, file);
        Rebase(quest->m_offset7c, quest, file);
        Rebase(quest->m_offsetac, quest, file);
        Rebase(quest->m_offsetb4, quest, file);
        Rebase(quest->m_offsetbc, quest, file);
        Rebase(quest->m_offsetc4, quest, file);
    }
    file->m_magic00[0] = '!';
}

QxdQuest::Item* QxdQuest::GetItems() {
    return reinterpret_cast<Item*>(reinterpret_cast<char*>(this) + m_offsetbc);
}

void* QxdQuest::GetData7c() { return reinterpret_cast<char*>(this) + m_offset7c; }

void* QxdQuest::GetData64() { return reinterpret_cast<char*>(this) + m_offset64; }

int QxdQuest::TestFlags(int flags) {
    int mask = m_flags10c;
    if (!flags) {
        if (!mask) {
            return 1;
        }
    } else if (flags & mask) {
        return 1;
    }
    return 0;
}

int QxdQuest::TestFlags104(int flags) { return (m_flags104 & flags) != 0; }

int QxdQuest::TestFlags108(int flags) { return (m_flags108 & flags) != 0; }

void* QxdQuest::GetDataac() { return reinterpret_cast<char*>(this) + m_offsetac; }

void* QxdQuest::GetDatab4() { return reinterpret_cast<char*>(this) + m_offsetb4; }

void* QxdQuest::GetData5c() { return reinterpret_cast<char*>(this) + m_offset5c; }

void* QxdQuest::GetDatac4() { return reinterpret_cast<char*>(this) + m_offsetc4; }

}  // namespace Quest
}  // namespace Game
}  // namespace XG
