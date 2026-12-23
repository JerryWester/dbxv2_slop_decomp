#include "Game/Menu/DArtBookSearchData.h"
#include "Game/Menu/DArtBookResource.h"
#include "XG/Heap.h"
#include <algorithm>

namespace std {
extern template vector<const XG::Game::Menu::DArtSearchRecord*>::~vector();  // 0x14003e8b0
extern template vector<XG::Game::Menu::DArtMovieRecord>::~vector();         // 0x140209280
extern template vector<XG::Game::DABookName>::~vector();                    // 0x1400edb40
}

namespace XG { namespace Game { namespace Menu {

DArtBookSearchData::~DArtBookSearchData() {}

const DArtSearchRecord* DArtBookSearchData::FindIllust(int id) const {
    const auto end = m_illusts.end();
    const auto it = std::lower_bound(m_illusts.begin(), end, id,
                                     [](const DArtSearchRecord* illust, int value) { return illust->id < value; });
    if (it != end) return *it;
    return nullptr;
}

const DArtMovieRecord* DArtBookSearchData::FindMovie(int id) const {
    const auto end = m_movies.end();
    const auto it = std::lower_bound(m_movies.begin(), end, id,
                                     [](const DArtMovieRecord& movie, int value) { return movie.id < value; });
    return it != end ? &*it : nullptr;
}

void DArtBookSearchData::Load() {
    const DArtBookResource* resource = DArtBookResource::GetInstancePtr();

    m_illusts.clear();
    if (const void* data = resource->GetData(DArtBookResource::kIllustSetting)) {
        DABookIllustSettingData table;
        table.SetData(const_cast<void*>(data), "DIS");
        table.GetIllusts(&m_illusts);
        std::sort(m_illusts.begin(), m_illusts.end(),
                  [](const DArtSearchRecord* a, const DArtSearchRecord* b) { return a->id < b->id; });
    }

    m_illust_groups.clear();
    if (const void* data = resource->GetData(DArtBookResource::kIllustGroup)) {
        DABookIllustGroupData table;
        table.SetData(const_cast<void*>(data), "DIG");
        std::vector<DABookGroup> groups;
        table.GetGroups(&groups);
        for (const DABookGroup& group : groups) {
            m_illust_groups.insert(std::make_pair(group.group, group.ids));
        }
    }

    m_movies.clear();
    if (const void* data = resource->GetData(DArtBookResource::kMovieSetting)) {
        DABookMovieSettingData table;
        table.SetData(const_cast<void*>(data), "DMS");
        table.GetMovies(&m_movies);
        std::sort(m_movies.begin(), m_movies.end(),
                  [](const DArtMovieRecord& a, const DArtMovieRecord& b) { return a.id < b.id; });
    }

    if (const void* data = resource->GetData(DArtBookResource::kMovieDefine)) {
        DABookNameDefine table;
        table.SetData(const_cast<void*>(data), "DID");
        table.GetNames(1, &m_movie_names);
    }

    m_movie_groups.clear();
    if (const void* data = resource->GetData(DArtBookResource::kMovieGroup)) {
        DABookIllustGroupData table;
        table.SetData(const_cast<void*>(data), "DIG");
        std::vector<DABookGroup> groups;
        table.GetGroups(&groups);
        for (const DABookGroup& group : groups) {
            m_movie_groups.insert(std::make_pair(group.group, group.ids));
        }
    }
}

}}}  // namespace XG::Game::Menu
