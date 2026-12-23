#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {

// GUESS: names. A colour file: records of 0x50 bytes with four colours each.
struct PartColorRecord {
    float colors[4][4];
    unsigned char unknown40[0x10];
};
static_assert(sizeof(PartColorRecord) == 0x50, "observed record stride");
struct PartColorFile {
    unsigned char unknown00[0x0a];
    unsigned short count;
    unsigned int offset;  // of the records, from the start of the file

    const PartColorRecord* GetRecord(unsigned int index) const {
        if (index >= count) return nullptr;
        const unsigned int position = index * sizeof(PartColorRecord) + offset;
        return position ? reinterpret_cast<const PartColorRecord*>(reinterpret_cast<const char*>(this) + position)
                        : nullptr;
    }
};

// GUESS: names. One colour that can be picked.
struct EditPaletteEntry {
    EditPaletteEntry() : is_enabled(0), file(nullptr) {}
    int is_enabled;
    const PartColorFile* file;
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
