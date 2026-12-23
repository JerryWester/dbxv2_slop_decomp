#include "XG/Heap.h"
#include "Game/Menu/Radio.h"
#include <algorithm>
#include "Game/Common/FileSystemAccess.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/CSZenyWindow.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Menu/TitleCmn.h"

// 0x1405ab720: used by StateOpen (0x1405ac570), which is not written.
template XG::Game::Menu::RadioEntry* std::vector<XG::Game::Menu::RadioEntry>::_Emplace_reallocate(
    XG::Game::Menu::RadioEntry* const, const XG::Game::Menu::RadioEntry&);

namespace XG { namespace Game { namespace Menu {

TitleCmn* sub_140668cc0(void* service);
extern void* g_1415681d0;  // menu service

namespace {
const char* s_files[2] = {
    "data/ui/iggy/RADIO_MENU.iggy",
    "data/ui/iggy/RADIO_MENU.iggytex",
};
}  // namespace

// Index of the voice, 0 without one.
inline int RadioUI::FindVoice(int chara, int variant) const {
    for (int i = 0; i < m_voices208.size(); ++i) {
        if (m_voices208[i].chara == chara && m_voices208[i].variant == variant) return i;
    }
    return 0;
}

inline RadioUI::~RadioUI() {
    if (m_dialog12c8) {
        delete m_dialog12c8;
        m_dialog12c8 = nullptr;
    }
    if (m_itemTexts12d8) {
        delete m_itemTexts12d8;
        m_itemTexts12d8 = nullptr;
    }
    sub_14066dbd0(this);
    OggyBase::vf04();
}

inline Radio::~Radio() {
    if (m_ui240) {
        delete m_ui240;
        m_ui240 = nullptr;
    }
    if (m_money248) {
        delete m_money248;
        m_money248 = nullptr;
    }
    if (m_guide250) {
        delete m_guide250;
        m_guide250 = nullptr;
    }
    if (m_window258) {
        delete m_window258;
        m_window258 = nullptr;
    }
    if (m_file238) {
        Common::ReleaseFile(m_file238);
        m_file238 = nullptr;
    }
    OggyBase::vf04();
}

Radio::Radio()
    : OggyBaseSe(0, 0), m_file238(nullptr), m_ui240(nullptr), m_money248(nullptr), m_guide250(nullptr),
      m_window258(nullptr), m_unknown278(-1), m_unknown27c(0) {
    OggyBase::vf03();
    SetMessageSourceFile("data/msg/broadcast_text", 1);
    OggyBase::vf05();
    m_file238 = Common::RequestFile("data/system/item/radio_item.idb", 1, 0x80);
    SetState(&Radio::StateOpen);
}

void Radio::vf11(Eva::EmDrawContext* context) {
    if (m_ui240) m_ui240->vf11(context);
    if (m_money248) m_money248->vf11(context);
    if (m_guide250) m_guide250->vf11(context);
    if (m_window258) m_window258->vf11(context);
}

void Radio::StateLoad() {
    if (!OggyBase::vf07()) return;
    if (m_ui240 && !m_ui240->vf07()) return;
    if (m_guide250 && !m_guide250->vf07()) return;
    SetState(&Radio::StateStart);
}

void Radio::StateShow() {
    if (m_ui240 == nullptr || !m_ui240->GetMenuFlag1()) return;
    sub_140668cc0(g_1415681d0)->SetTitleEnd();
    if (m_money248) m_money248->vf12();
    if (m_guide250) m_guide250->SetGuide(0, 0, 0);
    SetState(&Radio::StateSelect);
}

void Radio::StateStart() {
    sub_140668cc0(g_1415681d0)->SetValueAndTitle(35, 134);
    if (m_guide250) m_guide250->SetGuide(161, 0, 0);
    SetState(&Radio::StateShow);
}

void Radio::vf09(float elapsed) {
    SingleBase::Update();
    if (m_ui240) m_ui240->vf09(elapsed);
    if (m_window258) m_window258->vf09(elapsed);
    if (m_money248) m_money248->vf09(elapsed);
    if (m_guide250) m_guide250->vf09(elapsed);
}

RadioUI::RadioUI(std::vector<RadioEntry> entries)
    : OggyBaseSe(2, 180), m_entries1f0(entries), m_index220(0), m_unknown224(-1), m_dialog12c8(nullptr),
      m_unknown12d0(0), m_itemTexts12d8(nullptr) {
    OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, s_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/broadcast_text", 1);
    OggyBase::vf05();
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(2, 0);

    m_voices208.clear();
    for (auto entry = m_entries1f0.begin(); entry != m_entries1f0.end(); ++entry) {
        for (auto voice = entry->m_voices10.begin(); voice != entry->m_voices10.end(); ++voice) {
            m_voices208.push_back(*voice);
        }
    }
    std::sort(m_voices208.begin(), m_voices208.end());
    if (m_voices208.size() >= 2) {
        auto last = m_voices208.begin();
        for (auto voice = last + 1; voice != m_voices208.end(); ++voice) {
            if (*last == *voice) {
                m_voices208.erase(voice);
                voice = last;
            } else {
                last = voice;
            }
        }
    }
    for (auto entry = m_entries1f0.begin(); entry != m_entries1f0.end(); ++entry) {
        entry->m_icons70.clear();
        for (auto voice = entry->m_voices10.begin(); voice != entry->m_voices10.end(); ++voice) {
            entry->m_icons70.push_back(FindVoice(voice->chara, voice->variant));
        }
    }
    m_textures1228.RequestTextures(1, 0, 0);
    m_itemTexts12d8 = XG_NEW LoginBonusTextState(32, 4, 1.0f, 0);
}

void RadioUI::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    OnShow(static_cast<int>(event->first_number),
           static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number));
}

void RadioUI::vf11(Eva::EmDrawContext* context) {
    if (m_ui40 == nullptr) return;
    OggyBaseSe::vf11(context);
    if (m_dialog12c8) m_dialog12c8->vf11(context);
}

std::vector<RadioEntry> RadioUI::GetEntries() const { return m_entries1f0; }

// The movie asks for a page of the list (0) or the details of an entry (1).
void RadioUI::OnShow(int kind, int index) {
    switch (kind) {
    case 1:
        m_index220 = index;
        SetWideStringSlotValue(1, m_entries1f0[index].m_title28.c_str());
        SetWideStringSlotValue(2, m_entries1f0[index].m_outline48.c_str());
        for (int i = 0; i < DETAIL_ICONS; ++i) {
            int icon = -1;
            if (m_entries1f0[index].m_icons70.size() > i) icon = m_entries1f0[index].m_icons70[i];
            SetIntegerSlotValue(3 + i, icon);
        }
        m_entries1f0[index].m_isNew00 = 0;
        break;
    case 0:
        for (int i = 0; i < LIST_ROWS; ++i) {
            if (i >= m_entries1f0.size() - index) break;
            SetIntegerSlotValue(9 + i * 4, m_entries1f0[index + i].m_isNew00);
            SetIntegerSlotValue(10 + i * 4, m_entries1f0[index + i].m_unknown04);
            SetWideStringSlotValue(11 + i * 4, m_entries1f0[index + i].m_title28.c_str());
            SetIntegerSlotValue(12 + i * 4, m_entries1f0[index + i].m_number08);
        }
        break;
    }
}
} } }
