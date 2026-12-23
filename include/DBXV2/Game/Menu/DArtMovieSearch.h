#pragma once
#include <bitset>
#include <map>
#include <vector>
#include "Game/Menu/DArtIllustSearch.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Movie record (0x30-byte stride) returned by sub_1404c5510.
struct DArtMovieRecord {
    int id;                    // +0x00
    unsigned char unknown04[4];
    const void* value08;       // +0x08, returned by GetValue08
    int value10;               // +0x10
    int group;                 // +0x14, search group id
    int unlockCategory;        // +0x18, -1 when unused
    int unlockIndex;           // +0x1c, -1 when unused
    int saveFlag;              // +0x20, -1 when unused
    int requirement;           // +0x24, -1 when unused (checked by Function73)
    int pair28[2];             // +0x28
};
static_assert(sizeof(DArtMovieRecord) == 0x30, "observed movie record stride");

// GUESS: layout view of the movie search-state object (DArtSearchSystem::m_data
// for movies). Leading bytes and extent are unknown.
struct DArtMovieSearchData {
    unsigned char unknown00[0x90];
    std::vector<DArtMovieRecord> m_movies;      // +0x90
    std::map<int, std::vector<int> > m_groups;  // +0xa8
    std::bitset<256> m_flags;                   // +0xb8
    unsigned char unknownd8[0x18];
    int m_valuef0;                              // +0xf0
    int m_select_indexf4;                       // +0xf4
    int m_start_indexf8;                        // +0xf8
};

// Movie search filter state (vtable dat_1410a8b70); sibling of DArtIllustSearch.
class DArtMovieSearch : public DArtSearchSystem {
public:
    explicit DArtMovieSearch(DArtMovieSearchData* data);         // 0x1404d2be0
    ~DArtMovieSearch() override;                                 // 0x1404d2c10
    void vf01(int value) override;                               // 0x1404d38c0
    int vf02() override;                                         // 0x1404d3450
    int vf03(int group) override;                                // 0x1404d33a0
    int vf04(int group) override;                                // 0x1404d30d0
    int vf05(int group, unsigned int index) override;            // 0x1404d32f0
    int vf06(int id) override;                                   // 0x1404d32b0
    int vf07() override;                                         // 0x1404d30c0
    int vf08(int group) override;                                // 0x1404d3060
    int vf09(int group, unsigned int index) override;            // 0x1404d3000
    void vf10(int group, unsigned int index, int enable) override;  // 0x1404d3810
    void vf11(int group, int enable) override;                   // 0x1404d3750
    void vf12(unsigned int id) override;                         // 0x1404d2fb0
    void vf13(int group, unsigned int index) override;           // 0x1404d2f10
    void vf14(int group) override;                               // 0x1404d2df0
    void vf15(int enable, int force) override;                   // 0x1404d2c70
    void vf16() override {}                                      // folded: 0x14001f580
    void vf17() override {}                                      // folded: 0x14001f580
    void SetCursor(int select, int start) override;              // 0x1404d38d0
    int GetSelectIndex() override;                               // 0x1404d3180
    int GetStartIndex() override;                                // 0x1404d3190

    // GUESS: names. Non-virtual.
    const void* GetValue08(int id);                              // 0x1404d31a0
    int GetMovieCount();                                         // 0x1404d31c0
    int GetMovieId(unsigned int index);                          // 0x1404d31f0
    int GetValue10(int id);                                      // 0x1404d3240
    int GetPair28(int id, int* out);                             // 0x1404d3270
    int IsSelected(int id);                                      // 0x1404d3460
    int IsRecordVisible(int category, int id);                   // 0x1404d34b0
    int IsUnlocked(int id);                                      // 0x1404d3580
    int IsRecordAvailable(int category, int id);                 // 0x1404d36b0
private:
    DArtMovieSearchData* Data() const { return static_cast<DArtMovieSearchData*>(m_data); }
};
}}}  // namespace XG::Game::Menu
