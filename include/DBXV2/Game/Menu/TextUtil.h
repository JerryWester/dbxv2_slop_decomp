#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include <cstddef>
#include <vector>

namespace XG { namespace Game { namespace Menu {

// The message files of the menus with one table of texts for a kind, sorted by id. It is the
// member at +0x5e0 of Menu::Main (MenuSub5E0 there). GUESS: all names; the kinds without a
// name are only known by their number.
class TextTables {
public:
    struct Entry {
        int id;
        const wchar_t* text;
    };
    typedef std::vector<Entry> Table;

    enum { kFileCharaNames = 0, kFileChatLogNames = 0x2c };
    enum Kind {
        kCharaNames = 0,  // character * 1000 + costume
        kKind37 = 37,     // three numbers with three digits each, 999 for any
        kKind42 = 42,
        kKind60 = 60,
        kKind61 = 61,     // id * 100 + detail
        kKind62 = 62,
        kKnownKinds
    };

    TextTables();   // 0x140677ca0, not read
    ~TextTables();  // 0x140677d20, not read

    const wchar_t* Find37(int id) const;                            // 0x140677ed0
    size_t GetCount42() const;                                      // 0x140677f50
    const wchar_t* Find61(int id, int detail) const;                // 0x140677f70
    const wchar_t* Find62(int id) const;                            // 0x140677fc0
    const wchar_t* Find60(int id) const;                            // 0x140678010
    const wchar_t* FindNearest37(int first, int second, int third) const;  // 0x140678060
    const wchar_t* FindDefault37() const;                           // 0x140678270
    const wchar_t* GetCharaName(int chara, int costume) const;      // 0x140678360
    const wchar_t* GetCharaNameByKey(const wchar_t* key) const;     // 0x1406786f0
    const wchar_t* GetChatLogNameByKey(const wchar_t* key) const;   // 0x140678760

private:
    // The id has three digits for each number.
    static int MakeId(int first, int second, int third);
    const wchar_t* Find(int kind, const int& id) const;

    Battle::CharacterFileTable m_files00;
    Table m_tables20[kKnownKinds];
    unsigned char m_unknown608[0x68];
};
static_assert(sizeof(TextTables) == 0x670, "as MenuSub5E0 of Main.h");
}}}  // namespace XG::Game::Menu
