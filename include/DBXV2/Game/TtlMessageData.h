#pragma once
#include <array>
#include <string>
#include <vector>

#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {

// The message files of the figure battles (vtable 0x14112a848).
// GUESS: the names of all methods and members.
class TtlMessageData {
public:
    enum { kFileCount = 10 };

    TtlMessageData();  // 0x14090bd10
    virtual ~TtlMessageData() { Battle::ReleaseCharacterFiles(&m_files); }  // 0x14090bd90

    // The first text of an entry, or null if the file is not loaded or has no
    // entry of that name.
    const char* GetTextA(int file, const char* name);        // 0x14090be70
    const wchar_t* GetTextW(int file, const wchar_t* name);  // 0x14090bed0
    // The same text, one string for each line.
    void GetLines(int file, const wchar_t* name, std::vector<std::wstring>& lines);  // 0x14090bf30

private:
    Battle::CharacterFileTable m_files;                          // +0x08
    std::array<std::vector<int>, kFileCount> m_unk028;  // +0x28 not used here, the element type is open
};

}  // namespace Game
}  // namespace XG
