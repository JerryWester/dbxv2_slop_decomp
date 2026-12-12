#pragma once
#include "Game/Menu/CmnDialog.h"
#include "XG/DateTime.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. One ballot as shown by the vote menu.
struct VoteSelectItem {
    DateTime begin;               // +0x00
    DateTime end;                 // +0x10
    int has_begin;                // +0x20, zero shows a placeholder date
    int has_end;                  // +0x24
    int state;                    // +0x28, nonzero: the ballot opens even when not selectable
    int selectable;               // +0x2c, also shown in the list
    std::wstring title;           // +0x30, list caption
    std::wstring text50;          // +0x50
    std::wstring text70;          // +0x70
};
static_assert(sizeof(VoteSelectItem) == 0x90, "ballot entry");

struct VoteSelectList {
    int value;                          // +0x00, sent to the movie as it is
    std::vector<VoteSelectItem> items;  // +0x08
};

// Ballot selection of the vote menu (VOTE_SELECT.iggy). RTTI names OggyBaseSe as the direct base.
// Own virtuals: ??_G, vf09, vf11, vf14 and vf17. GUESS: method and member names.
class VoteSelectUI : public OggyBaseSe {
public:
    explicit VoteSelectUI(const VoteSelectList& list);  // 0x14061f800
    ~VoteSelectUI() override;                           // inlined in ??_G 0x14061f990
    void vf09(float elapsed) override;                  // 0x14061fcb0
    void vf11(Eva::EmDrawContext* ctx) override;        // 0x1405ea910, folded with ServerSelectUI
    void vf14(const OggyEventPrefix* event) override;   // 0x14061fa30
    void vf17(const OggyEventPrefix* event) override;   // 0x14061fb50

private:
    void ShowItem(int index);                           // 0x14061fed0

    VoteSelectList m_list;  // +0x1f0
    int m_cursor;           // +0x210
    int m_decided;          // +0x214, accepted entry, or -1
    CmnDialog* m_dialog;    // +0x218, tells that the entry cannot be opened
    int m_unknown220;       // +0x220, cleared when the dialog opens
    std::wstring m_period;  // +0x228, formatted begin and end dates
};
static_assert(sizeof(VoteSelectUI) == 0x248, "vote selection layout");
}}}  // namespace XG::Game::Menu
