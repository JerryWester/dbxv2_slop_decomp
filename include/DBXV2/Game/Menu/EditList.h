#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {

// GUESS: names. One row of the list.
struct EditListItem {
    std::wstring text;
    int is_enabled;  // rows with 0 cannot be selected
    int id;          // not used by the list
};
static_assert(sizeof(EditListItem) == 0x28, "observed row stride");

// GUESS: names. Contents of the list; EditCommentGroup has the same layout.
struct EditListContents {
    EditListContents() : current(-1) {}
    int current;  // row that is selected when the list opens
    std::vector<EditListItem> items;
};

// Option list of the avatar edit menus (AVATAR_LIST.iggy), eight visible rows.
// GUESS: method and member names.
class EditList : public OggyBaseSe {
public:
    EditList();
    ~EditList() override;
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

    int GetSelected();
    int HasSelected();
    void ClearSelected();
    void Open(const EditListContents& contents);
    void SetValue214(int value);

private:
    enum { kRowNum = 8 };
    void SetRows(int top);

    EditListContents m_contents1f0;
    int m_selected210;  // -1 = none
    int m_value214;
    unsigned char m_unknown218[8];
};
static_assert(sizeof(EditList) == 0x220, "observed list allocation");
}}}
