#include "XG/Heap.h"
#include "Game/Menu/EditPalette.h"
#include "Game/Common/Chara.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
const char* g_edit_palette_files[2] = {"data/ui/iggy/AVATAR_PALLET.iggy", "data/ui/iggy/AVATAR_PALLET.iggytex"};

const int EditPalette::s_first_entries[kKindNum] = {0, 4, 5, 6, 10, 14, 18, 22};

EditPalette::EditPalette()
    : OggyBaseSe(2, 115),
      m_value1f0(-1),
      m_kind1f4(kKindNum),
      m_value1f8(-1),
      m_current1fc(-1),
      m_selected200(-1),
      m_value204(-1) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_edit_palette_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBaseSe::vf05();
    std::memset(m_row_nums208, 0, sizeof(m_row_nums208));
    m_entries228.clear();
    m_entries228.reserve(kEntryNum);
    for (int i = 0; i < kEntryNum; ++i) m_entries228.push_back(EditPaletteEntry());
}

inline EditPalette::~EditPalette() {}

void EditPalette::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_ui40 == nullptr) {
        if (!OggyBaseSe::vf07()) return;
        OggyBaseSe::vf08(0, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
    } else {
        OggyBaseSe::vf09(elapsed);
    }
}

void EditPalette::vf15(const OggyEventPrefix* event) {
    OggyBaseSe::vf15(event);
    m_selected200 = m_current1fc;
}

void EditPalette::vf14(const OggyEventPrefix* event) {
    OggyBaseSe::vf14(event);
    m_selected200 = static_cast<int>(event->first_number);
}

// Movie event 0 moves the cursor.
void EditPalette::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_selected200 = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
        break;
    }
}

int EditPalette::GetEntryIndex(int kind, int row) {
    return ToEntry(kind, row);
}

unsigned int EditPalette::GetRowColor(int kind, int row, unsigned int color) {
    return GetEntryColor(ToEntry(kind, row), color);
}

int EditPalette::GetEnabledRowNum(int kind) {
    for (int i = m_row_nums208[kind] - 1; i >= 0; --i) {
        int entry = ToEntry(kind, i);
        if (entry >= 0 && m_entries228[entry].is_enabled) return i + 1;
    }
    return 0;
}

int EditPalette::GetKind() { return m_kind1f4; }

int EditPalette::HasSelected() { return 0 <= m_selected200; }

void EditPalette::ClearSelected() { m_selected200 = -1; }

void EditPalette::SetValue204(int value) {
    m_value204 = value;
    SetIntegerSlotValue(114, value);
}

unsigned int EditPalette::GetEntryColor(int entry, unsigned int color) {
    if (entry >= 0) {
        if (!m_entries228[entry].is_enabled) return 0x40000000;
        if (const Common::CharaColorSet* colors = m_entries228[entry].colors) {
            if (const Common::CharaColor* record = colors->GetColor(color)) {
                const float* rgb = entry == kEntryEye ? &record->lines[3].r : &record->lines[0].r;
                return ((static_cast<unsigned char>(rgb[1] * 255.0f) |
                         static_cast<unsigned char>(rgb[0] * 255.0f) << 8) << 8) |
                       static_cast<unsigned char>(rgb[2] * 255.0f);
            }
        }
    }
    return 0xffffff;
}
}}}  // namespace XG::Game::Menu
