#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game {
namespace Common { struct CharaColorSet; }
namespace Menu {

// GUESS: names. One colour that can be picked.
struct EditPaletteEntry {
    EditPaletteEntry() : is_enabled(0), colors(nullptr) {}
    int is_enabled;
    const Common::CharaColorSet* colors;
};
static_assert(sizeof(EditPaletteEntry) == 0x10, "observed entry stride");

// Colour palette of the avatar edit menus (AVATAR_PALLET.iggy).
// GUESS: method and member names.
class EditPalette : public OggyBaseSe {
public:
    enum { kKindNum = 8, kEntryNum = 25, kEntryEye = 5 };

    EditPalette();
    ~EditPalette() override;
    // The same code as EditList::vf09, folded with it.
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

    // Entry of a row of a kind, -1 behind the last entry.
    static int GetEntryIndex(int kind, int row);
    unsigned int GetRowColor(int kind, int row, unsigned int color);  // 0xrrggbb
    int GetEnabledRowNum(int kind);  // rows up to the last enabled one
    int GetKind();
    int HasSelected();
    void ClearSelected();
    void SetValue204(int value);

private:
    static const int s_first_entries[kKindNum];  // first entry of each kind

    // GUESS: the methods of this class expand what GetEntryIndex does, which also exists as a
    // function for the owner.
    static int ToEntry(int kind, int row) {
        int entry = s_first_entries[kind] + row;
        if (entry >= kEntryNum) entry = -1;
        return entry;
    }
    unsigned int GetEntryColor(int entry, unsigned int color);

    int m_value1f0;
    int m_kind1f4;  // kKindNum = none
    int m_value1f8;
    int m_current1fc;   // selected again when the menu is cancelled
    int m_selected200;  // -1 = none
    int m_value204;
    int m_row_nums208[kKindNum];
    std::vector<EditPaletteEntry> m_entries228;
};
static_assert(sizeof(EditPalette) == 0x240, "observed member end");
}}}  // namespace XG::Game::Menu
