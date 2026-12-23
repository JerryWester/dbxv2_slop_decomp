#pragma once
#include "Game/DABookData.h"
#include <map>
#include <vector>

namespace XG { namespace Game { namespace Menu {

// What the art book can show: illustrations and movies with their search
// groups, and what the player searches for (RTTI, vtable 0x1410a7548).
// DArtSearchData and DArtMovieSearchData are the views the two searches have of
// it. GUESS: method and member names.
class DArtBookSearchData {
public:
    DArtBookSearchData();           // 0x1404c5080, not written: it reads the save data
    virtual ~DArtBookSearchData();  // 0x1404c5250, ??_G 0x1404c5410

    // Null when nothing with this or a higher number exists.
    const DArtSearchRecord* FindIllust(int id) const;  // 0x1404c54b0
    const DArtMovieRecord* FindMovie(int id) const;    // 0x1404c5510

private:
    void Load();                    // 0x1404c5730

    unsigned __int64 m_unknown08[5];
    int m_unknown30;
    std::vector<const DArtSearchRecord*> m_illusts;     // +0x38, by number
    std::map<int, std::vector<int> > m_illust_groups;   // +0x50
    unsigned __int64 m_illust_flags[4];                 // +0x60
    int m_illust_values[3];                             // +0x80
    std::vector<DArtMovieRecord> m_movies;              // +0x90, by number
    std::map<int, std::vector<int> > m_movie_groups;    // +0xa8
    unsigned __int64 m_movie_flags[4];                  // +0xb8
    std::vector<DABookName> m_movie_names;              // +0xd8
    int m_movie_values[3];                              // +0xf0
};
static_assert(sizeof(DArtBookSearchData) == 0x100, "required search-data extent");

}}}  // namespace XG::Game::Menu
