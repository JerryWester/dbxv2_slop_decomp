#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
class DArtOptionUI;

// Menu with the options of the viewers in the digital art book, shown in the
// option panel. RTTI names Single<DArtOptionMenu> and OggyBaseSe (+0x50) as the
// parents. GUESS: method and member names.
class DArtOptionMenu : public Common::Procedure::Single<DArtOptionMenu>, public OggyBaseSe {
public:
    // Index into the table of the texts.
    enum Item { kItemMenu03, kItemMenu04, kItemBgm, kItemMenu01, kItemMenu02 };
    struct Entry {
        int item;
        int is_enabled;
    };

    // The option panel belongs to the caller.
    DArtOptionMenu(DArtOptionUI* option, std::vector<Entry> entries);  // 0x1404d8bb0
    ~DArtOptionMenu() override;                                        // ??_G 0x1404d8e20
    void vf09(float elapsed) override;  // folded: 0x1404c8520
    void vf12() override;               // folded: 0x1404c84c0

    int GetDecidedItem();  // 0x1404d8ed0, -1 without one

private:
    void StateStart();   // 0x1404d9100
    void StateSelect();  // 0x1404d8fc0
    void StateEnd();     // 0x1404d8f10

    DArtOptionUI* m_option240;
    std::vector<Entry> m_entries248;
    unsigned int m_index260;
};
static_assert(sizeof(DArtOptionMenu) == 0x270, "end of the index, aligned");
} } }
