#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Common {

// A file that names the picture of each character. GUESS: names.
struct CharaImageFile {
    struct Row {
        unsigned short m_chara;
        short m_costume;  // +0x02 below 0: any
        short m_form;     // +0x04 below 0: any
        unsigned short m_unk06;
        unsigned short m_image;  // +0x08
        unsigned short m_unk0a[3];
    };

    const Row* GetRows() const {
        if (m_row_num <= 0) return nullptr;
        return m_rows < sizeof(CharaImageFile) ? nullptr
                                               : reinterpret_cast<const Row*>(reinterpret_cast<const char*>(this) + m_rows);
    }

    unsigned char m_unk00[8];
    int m_row_num;        // +0x08
    unsigned int m_rows;  // +0x0c offset of the rows
};

// Finds the number of the picture of a character. Class name from the RTTI
// (vtable 0x140f9e5a0), the other names are guesses.
class CharaImage {
public:
    CharaImage();                       // 0x1402a0bd0
    virtual ~CharaImage() { Release(); }  // deleting: 0x1402a0c20

    void ClearCache();                  // 0x1402a0c80
    void Release();                     // 0x1402a0fe0
    // 0: none. A later file goes before an earlier one.
    int GetImage(int chara, int costume, int form, int use_cache);  // 0x1402a13b0
    int Setup();                        // 0x1402a1940, 0 while the files load
    void sub_1402a19a0();               // requests the files, only declared

private:
    enum { FILE_NUM = 0x1c, CACHE_NUM = 0x40 };

    struct CacheEntry {
        void Clear() {
            m_chara = -1;
            m_costume = -1;
            m_form = -1;
            m_image = 0;
            m_uses = 0;
        }

        int m_chara;  // -1: free
        int m_costume;
        int m_form;
        int m_image;
        unsigned int m_uses;
    };

    void Clear();                       // 0x1402a1590
    // 0: the file has no picture for the character.
    int FindImage(int index, int chara, int costume, int form) const {
        const CharaImageFile* file = GetFile(index);
        if (file == nullptr) return 0;
        const CharaImageFile::Row* rows = file->GetRows();
        for (int i = 0; i < file->m_row_num; ++i) {
            const CharaImageFile::Row& row = rows[i];
            if (row.m_chara == chara && (row.m_form < 0 || row.m_form == form) &&
                (row.m_costume == costume || row.m_costume < 0)) {
                return row.m_image;
            }
        }
        return 0;
    }
    const CharaImageFile* GetFile(int index) const { return index >= 0 && index < FILE_NUM ? m_data[index] : nullptr; }

    Battle::CharacterFileTable m_files;     // +0x08
    const CharaImageFile* m_data[FILE_NUM];  // +0x28
    CacheEntry m_cache[CACHE_NUM];          // +0x108
    Monitor m_monitor;                      // +0x608
};
static_assert(sizeof(CharaImage) == 0x630, "MainSystem::Init allocates it");

}  // namespace Common
}  // namespace Game
}  // namespace XG
