#include "Game/DABookData.h"
#include "XG/Heap.h"
#include <algorithm>

namespace XG { namespace Game {

namespace {
struct NameRow {
    int id;
    unsigned int name_offset;
    int value;
};
struct MovieRow {
    int id;
    unsigned int name_offset;
    int value10;
    int group;
    int unlock_category;
    int unlock_index;
    int save_flag;
    int requirement;
    int kind;
};
}  // namespace

int DABookNameDefine::GetNames(unsigned int table, std::vector<DABookName>* names) const {
    if (table >= GetTableCount()) return 0;
    const int count = GetTableEntryCount(table);
    names->clear();
    names->resize(count);
    for (int i = 0; i < count; ++i) {
        const NameRow* row = static_cast<const NameRow*>(GetData2D(sizeof(NameRow), i, table));
        DABookName name;
        name.id = row->id;
        name.name = static_cast<const char*>(GetRawOffset(row->name_offset));
        name.value = row->value < 0 ? 0x44 : row->value;
        (*names)[i] = name;
    }
    return 1;
}

int DABookIllustSettingData::GetIllusts(std::vector<const Menu::DArtSearchRecord*>* illusts) const {
    if (GetTableCount() == 0) return 0;
    const int count = GetTableEntryCount(0);
    illusts->clear();
    illusts->resize(count);
    for (int i = 0; i < count; ++i) {
        const Menu::DArtSearchRecord* illust =
            static_cast<const Menu::DArtSearchRecord*>(GetData2D(sizeof(Menu::DArtSearchRecord), i, 0));
        (*illusts)[i] = illust;
    }
    return 1;
}

int DABookMovieSettingData::GetMovies(std::vector<Menu::DArtMovieRecord>* movies) const {
    if (GetTableCount() == 0) return 0;
    const int count = GetTableEntryCount(0);
    std::vector<int> kind_counts;
    kind_counts.resize(20);
    movies->clear();
    movies->resize(count);
    for (int i = 0; i < count; ++i) {
        const MovieRow* row = static_cast<const MovieRow*>(GetData2D(sizeof(MovieRow), i, 0));
        Menu::DArtMovieRecord movie;
        movie.id = row->id;
        movie.value08 = GetRawOffset(row->name_offset);
        movie.value10 = row->value10;
        movie.group = row->group;
        movie.unlockCategory = row->unlock_category;
        movie.unlockIndex = row->unlock_index;
        movie.saveFlag = row->save_flag;
        movie.requirement = row->requirement;
        movie.pair28[0] = row->kind;
        if (movie.pair28[0] < 0) movie.pair28[0] = 0;
        movie.pair28[1] = kind_counts[movie.pair28[0]]++;
        (*movies)[i] = movie;
    }
    kind_counts.clear();
    return 1;
}

}}  // namespace XG::Game
