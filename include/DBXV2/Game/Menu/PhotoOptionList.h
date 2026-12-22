#pragma once
#include "Game/Menu/OptionList.h"

namespace XG { namespace Game { namespace Menu {

// Option list of the photo mode settings (photo/OPTION_LIST.iggy). A sibling of
// OptionList with the same contents; here every row can be selected. The linker
// folded all bodies but the constructor, the destructor and vf17 with those of
// OptionList and EditList. GUESS: method and member names.
class PhotoOptionList : public OggyBaseSe {
public:
    PhotoOptionList();
    ~PhotoOptionList() override;
    void vf09(float elapsed) override;                // folded: OptionList 0x140675150
    void vf14(const OggyEventPrefix* event) override; // folded: EditList 0x1405043a0
    void vf15(const OggyEventPrefix* event) override; // folded: EditList 0x140504380
    void vf17(const OggyEventPrefix* event) override;

    void Open(const OptionListContents& contents);    // folded: OptionList 0x140675030

private:
    enum { kRowNum = 8 };
    void SetRows(int top);                            // folded: OptionList 0x1406752a0

    OptionListContents m_contents1f0;
    int m_selected210;  // -1 = none
    int m_unknown214;
    int m_texture218;   // GUESS: name, as in OptionList
};
}}}
