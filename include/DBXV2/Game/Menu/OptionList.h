#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {

// GUESS: names. One row of the list.
struct OptionListItem {
    std::wstring text;
    int is_enabled;  // rows with 0 cannot be selected
    int value;       // what the row stands for, the number of a sample here
    int is_playable;  // the row has a sample
    unsigned char unknown2c[4];
};
static_assert(sizeof(OptionListItem) == 0x30, "observed row stride");

// GUESS: names. Contents of the list.
struct OptionListContents {
    OptionListContents() : current(-1) {}
    int current;  // row that is selected when the list opens
    std::vector<OptionListItem> items;
};

// Option list of the setting menus (OPTION_LIST.iggy), eight visible rows. A
// sibling of EditList. GUESS: method and member names.
class OptionList : public OggyBaseSe {
public:
    OptionList();
    ~OptionList() override;
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

    void Open(const OptionListContents& contents);
    void SetTextureIndex(unsigned int index);
    int GetSelected() const;  // folded: 0x140504420, -1 = none

private:
    enum { kRowNum = 8 };
    void SetRows(int top);

    OptionListContents m_contents1f0;
    int m_selected210;  // -1 = none
    int m_unknown214;
    int m_texture218;   // GUESS: name; 0..8, selects the value given to UI slot 27
};
}}}
