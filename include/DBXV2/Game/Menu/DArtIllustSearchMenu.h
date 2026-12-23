#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/DABookData.h"
#include "Game/Menu/OggyBaseSe.h"
#include <map>
#include <vector>

namespace XG { namespace Game {
namespace Sound {
class Handle;
}
namespace Menu {
class DArtOptionUI;
class DArtSearchSystem;

// Second panel of the search for pictures: the entries of one group, which the
// player checks and unchecks. RTTI names Single<DArtIllustSearchDetailMenu>
// and OggyBaseSe (+0x50) as the parents. GUESS: method and member names.
class DArtIllustSearchDetailMenu : public Common::Procedure::Single<DArtIllustSearchDetailMenu>, public OggyBaseSe {
public:
    // Everything but the names belongs to the caller.
    DArtIllustSearchDetailMenu(DArtSearchSystem* search, DArtOptionUI* option, std::vector<DABookName> names,
                               int group, Sound::Handle* sound);  // expanded in DArtIllustSearchMenu
    ~DArtIllustSearchDetailMenu() override;  // ??_G 0x1404c8340
    void vf09(float elapsed) override;       // folded: 0x1404c8520
    void vf12() override;                    // folded: 0x1404c84c0

private:
    const wchar_t* GetEntryText(unsigned int index);  // 0x1404c89a0
    void UncheckAll();

    void StateLoad();    // 0x1404c9160
    void StateStart();   // 0x1404ca750
    void StateSelect();  // 0x1404c9f60
    void StateEnd();     // 0x1404c8fc0

    DArtSearchSystem* m_search240;
    DArtOptionUI* m_option248;
    std::vector<DABookName> m_names250;
    int m_group268;
    unsigned int m_cursor26c;
    Sound::Handle* m_sound270;
};
static_assert(sizeof(DArtIllustSearchDetailMenu) == 0x280, "allocation in the search menu");

// Search panel for the pictures of the digital art book, the counterpart of
// DArtMovieSearchMenu: lists the groups, the selected ones first, and opens the
// detail panel for a group with several entries. RTTI names
// Single<DArtIllustSearchMenu> and OggyBaseSe (+0x50) as the parents. GUESS:
// method and member names.
class DArtIllustSearchMenu : public Common::Procedure::Single<DArtIllustSearchMenu>, public OggyBaseSe {
public:
    // Both belong to the caller.
    DArtIllustSearchMenu(DArtSearchSystem* search, DArtOptionUI* option);  // 0x1404c7e60
    ~DArtIllustSearchMenu() override;   // ??_G 0x1404c83d0
    void vf09(float elapsed) override;  // 0x1404c8530
    void vf12() override;               // 0x1404c84c0

private:
    int IsChanged();                         // 0x1404c8600, against the selection at the start
    const wchar_t* GetGroupText(int index);  // 0x1404c8b20
    void UpdateList();                       // 0x1404ca860, if the movie asks for it
    void UpdateGuide();                      // 0x1404ca980

    void StateLoad();    // 0x1404c9290
    void StateStart();   // 0x1404ca7d0
    void StateSelect();  // 0x1404ca340
    void StateDetail();  // 0x1404c8ca0
    void StateReset();   // 0x1404c9dc0, asks before it unchecks everything
    void StateEnd();     // 0x1404c9050

    DArtSearchSystem* m_search240;
    DArtIllustSearchDetailMenu* m_detail248;
    DArtOptionUI* m_option250;
    std::vector<DABookName> m_groups258;
    std::map<int, std::vector<DABookName>> m_entries270;  // of the groups with more than one
    // The selection when the panel was opened: the group, then its entries.
    std::map<int, std::vector<int>> m_selected280;
    Sound::Handle* m_sound290;
};
static_assert(sizeof(DArtIllustSearchMenu) == 0x2a0, "allocation in the viewer");
} } }
