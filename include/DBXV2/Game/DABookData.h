#pragma once
#include "Game/Common/EgcDefaultConverter.h"
#include "Game/Menu/DArtIllustSearch.h"
#include "Game/Menu/DArtMovieSearch.h"
#include <vector>

// Readers of the art book's tables. RTTI gives the class names and
// EgcDefaultConverter as the parent. GUESS: method and record names.
namespace XG { namespace Game {

// A name that a table gives to a number.
struct DABookName {
    int id;            // +0x00
    const char* name;  // +0x08, inside the table
    int value;         // +0x10, 0x44 when the table has none
};
static_assert(sizeof(DABookName) == 0x18, "record stride");

// The entries of one search group.
struct DABookGroup {
    int group;             // +0x00
    std::vector<int> ids;  // +0x08, in rising order
};
static_assert(sizeof(DABookGroup) == 0x20, "record stride");

class DABookNameDefine : public Common::EgcDefaultConverter {
public:
    ~DABookNameDefine() override {}  // ??_G 0x1404c53c0
    // Each returns 0 when the table is missing.
    int GetNames(unsigned int table, std::vector<DABookName>* names) const;  // 0x14085d9b0
};

class DABookIllustGroupData : public Common::EgcDefaultConverter {
public:
    ~DABookIllustGroupData() override {}  // ??_G 0x1404c52d0
    int GetGroups(std::vector<DABookGroup>* groups) const;  // 0x14085e370
};

class DABookIllustSettingData : public Common::EgcDefaultConverter {
public:
    ~DABookIllustSettingData() override {}  // ??_G 0x1404c5320
    // The records stay in the table.
    int GetIllusts(std::vector<const Menu::DArtSearchRecord*>* illusts) const;  // 0x14085e610
};

class DABookMovieSettingData : public Common::EgcDefaultConverter {
public:
    ~DABookMovieSettingData() override {}  // ??_G 0x1404c5370
    int GetMovies(std::vector<Menu::DArtMovieRecord>* movies) const;  // 0x14085eaf0
};

// One row of a sort table. Only the number is used here.
struct DABookSortRecord {
    int unknown00;
    int id;  // +0x04, a group or an entry of a group
};

// The order in which the search panel shows its groups and their entries.
class DABookSortData : public Common::EgcDefaultConverter {
public:
    ~DABookSortData() override {}  // ??_G 0x1404c82f0
    // GUESS: name. The records stay in the table.
    int GetOrder(std::vector<const DABookSortRecord*>* rows) const;  // 0x14085ed60
};

}}  // namespace XG::Game
