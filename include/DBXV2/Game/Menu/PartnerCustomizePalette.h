#pragma once
#include "Game/Menu/EditPalette.h"

namespace XG { namespace Game {
namespace Common { struct CharaDataFile; }
namespace Menu {

// Colour palette of the partner customize menus. The same movie and nearly the same
// class as EditPalette, with five kinds and 22 entries.
// GUESS: method and member names.
class PartnerCustomizePalette : public OggyBaseSe {
public:
    enum { kKindNum = 5, kEntryNum = 22, kEntryEye = 5 };

    // What the movie shows.
    struct State {
        State() : unknown00(-1), kind(kKindNum), row(-1), current(-1), selected(-1), value14(-1) {}
        int unknown00;
        int kind;      // kKindNum = none
        int row;
        int current;   // selected again when the menu is cancelled
        int selected;  // -1 = none
        int value14;   // Open: the colour that the character has by default, -1 = none
    };

    PartnerCustomizePalette();
    ~PartnerCustomizePalette() override;
    // The code of these four is folded with that of EditList and EditPalette.
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

    static int GetEntryKind(int entry);           // kKindNum = none; the entries 4 and 5 have none, too
    static int GetEntryIndex(int kind, int row);  // -1 behind the last entry
    unsigned int GetRowColor(int kind, int row, unsigned int color);  // 0xrrggbb
    int GetEnabledRowNum(int kind);  // rows up to the last enabled one
    void Open(int kind, int row, int current, const Common::CharaDataFile* file);

private:
    static const int s_entry_kinds[kEntryNum];
    static const int s_first_entries[kKindNum];  // first entry of each kind

    // GUESS: the methods expand what GetEntryIndex does, which also exists as a function.
    static int ToEntry(int kind, int row) {
        int entry = s_first_entries[kind] + row;
        if (entry >= kEntryNum) entry = -1;
        return entry;
    }
    unsigned int GetEntryColor(int entry, unsigned int color);
    unsigned int GetColorNum(int entry) const;
    int FindDefaultColor(int kind, int row, const Common::CharaDataFile* file);
    void Show(const State& state);

    State m_state1f0;
    int m_row_nums208[kKindNum];
    std::vector<EditPaletteEntry> m_entries220;
};
static_assert(sizeof(PartnerCustomizePalette) == 0x240, "observed member end");
}}}  // namespace XG::Game::Menu
