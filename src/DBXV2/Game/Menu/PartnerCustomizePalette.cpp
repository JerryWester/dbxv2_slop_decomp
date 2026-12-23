#include "XG/Heap.h"
#include "Game/Menu/PartnerCustomizePalette.h"
#include "Game/Common/Chara.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
const char* g_partner_palette_files[2] = {"data/ui/iggy/AVATAR_PALLET.iggy", "data/ui/iggy/AVATAR_PALLET.iggytex"};

const int PartnerCustomizePalette::s_entry_kinds[kEntryNum] = {0, 0, 0, 0, -1, -1, 1, 1, 1, 1, 2,
                                                               2, 2, 2, 3, 3,  3,  3, 4, 4, 4, 4};
const int PartnerCustomizePalette::s_first_entries[kKindNum] = {0, 6, 10, 14, 18};

PartnerCustomizePalette::PartnerCustomizePalette() : OggyBaseSe(2, 115) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_partner_palette_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBaseSe::vf05();
    std::memset(m_row_nums208, 0, sizeof(m_row_nums208));
    m_entries220.clear();
    m_entries220.reserve(kEntryNum);
    for (int i = 0; i < kEntryNum; ++i) m_entries220.push_back(EditPaletteEntry());
}

inline PartnerCustomizePalette::~PartnerCustomizePalette() {}

void PartnerCustomizePalette::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_ui40 == nullptr) {
        if (!OggyBaseSe::vf07()) return;
        OggyBaseSe::vf08(0, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
    } else {
        OggyBaseSe::vf09(elapsed);
    }
}

void PartnerCustomizePalette::vf15(const OggyEventPrefix* event) {
    OggyBaseSe::vf15(event);
    m_state1f0.selected = m_state1f0.current;
}

void PartnerCustomizePalette::vf14(const OggyEventPrefix* event) {
    OggyBaseSe::vf14(event);
    m_state1f0.selected = static_cast<int>(event->first_number);
}

// Movie event 0 moves the cursor.
void PartnerCustomizePalette::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_state1f0.selected = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
        break;
    }
}

int PartnerCustomizePalette::GetEntryKind(int entry) {
    if (entry < 0 || static_cast<unsigned int>(entry) >= kEntryNum) return kKindNum;
    return s_entry_kinds[entry];
}

int PartnerCustomizePalette::GetEntryIndex(int kind, int row) { return ToEntry(kind, row); }

inline unsigned int PartnerCustomizePalette::GetEntryColor(int entry, unsigned int color) {
    if (entry >= 0) {
        if (!m_entries220[entry].is_enabled) return 0x40000000;
        if (const Common::CharaColorSet* colors = m_entries220[entry].colors) {
            if (const Common::CharaColor* record = colors->GetColor(color)) {
                const Eva::EmColor& rgb = entry == kEntryEye ? record->lines[3] : record->lines[0];
                return ((static_cast<unsigned char>(rgb.r * 255.0f) << 8 |
                         static_cast<unsigned char>(rgb.g * 255.0f)) << 8) |
                       static_cast<unsigned char>(rgb.b * 255.0f);
            }
        }
    }
    return 0xffffff;
}

inline unsigned int PartnerCustomizePalette::GetColorNum(int entry) const {
    if (entry < 0) return 0;
    if (!m_entries220[entry].is_enabled) return 0;
    if (!m_entries220[entry].colors) return 0;
    return m_entries220[entry].colors->count;
}

unsigned int PartnerCustomizePalette::GetRowColor(int kind, int row, unsigned int color) {
    return GetEntryColor(ToEntry(kind, row), color);
}

int PartnerCustomizePalette::GetEnabledRowNum(int kind) {
    for (int i = m_row_nums208[kind] - 1; i >= 0; --i) {
        int entry = ToEntry(kind, i);
        if (entry >= 0 && m_entries220[entry].is_enabled) return i + 1;
    }
    return 0;
}

void PartnerCustomizePalette::Open(int kind, int row, int current, const Common::CharaDataFile* file) {
    SetMenuFlagMask(1, 0);
    SetMenuFlagMask(2, 0);
    SetMenuFlagMask(4, 0);
    m_state1f0.kind = kind;
    m_state1f0.row = row;
    m_state1f0.current = current;
    m_state1f0.selected = -1;
    m_state1f0.value14 = FindDefaultColor(kind, row, file);
    Show(m_state1f0);
}

// The colour that the parts of set 50 take from the colours of the entry.
int PartnerCustomizePalette::FindDefaultColor(int kind, int row, const Common::CharaDataFile* file) {
    enum { kPartSet = 50, kPartNum = 10 };
    if (file) {
        if (const Common::CharaDataPartSet* set = file->GetPartSet(kPartSet)) {
            const int entry = ToEntry(kind, row);
            for (unsigned int i = 0; i < kPartNum; ++i) {
                const Common::CharaDataPart* part = set->GetPart(i);
                if (part == nullptr) continue;
                const unsigned int num = part->color_count;
                for (unsigned int j = 0; j < num; ++j) {
                    if (part->GetColorSet(j) == entry) return part->GetColor(j);
                }
            }
        }
    }
    return -1;
}

void PartnerCustomizePalette::Show(const State& state) {
    enum { kColorNum = 112 };
    const int entry = ToEntry(state.kind, state.row);
    const int current = state.current;
    unsigned int num = GetColorNum(entry);
    if (num > kColorNum) num = kColorNum;
    const int color_num = num;
    for (int i = 0; i < color_num; ++i) SetIntegerSlotValue(i + 2, GetEntryColor(entry, i));
    SetIntegerSlotValue(1, color_num);
    SetIntegerSlotValue(0, current);
    if (state.value14 >= 0) SetIntegerSlotValue(114, state.value14);
}
}}}  // namespace XG::Game::Menu
