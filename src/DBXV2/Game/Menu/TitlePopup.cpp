#include "XG/Heap.h"
#include "Game/Menu/TitlePopup.h"

namespace XG { namespace Game { namespace Menu {
extern const char* g_title_popup_files_1414be380[2];  // POPUP_TITLE_INFO.iggy, .iggytex

TitlePopup::TitlePopup() : OggyBaseSe(2, 8), m_is_closed1f0(1), m_type1f4(0), m_guide2a8(nullptr) {
    Common::OggyBase::vf03();
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_title_popup_files_1414be380[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBaseSe::vf05();
}

TitlePopup::~TitlePopup() {
    Common::OggyBase::vf04();
    if (m_guide2a8) {
        delete m_guide2a8;
        m_guide2a8 = nullptr;
    }
}

void TitlePopup::vf13(const OggyEventPrefix* event) {
    if (m_guide2a8) m_guide2a8->SetGuide(0, 0, 0);
    m_is_closed1f0 = 1;
}

// The movie tells which entry is shown.
void TitlePopup::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (static_cast<int>(event->first_number) != 0) return;
    if (!m_guide2a8) return;
    switch (static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number)) {
    case 0:
        m_guide2a8->SetGuide(104, 0, 0);
        break;
    case 1:
        m_guide2a8->SetGuide(167, 0, 0);
        break;
    }
}

void TitlePopup::vf11(Eva::EmDrawContext* context) {
    if (m_is_closed1f0) return;
    if (!m_ui40) return;
    OggyBaseSe::vf11(context);
    if (m_guide2a8) m_guide2a8->vf11(context);
}

void TitlePopup::Open(const Content& content) {
    if (!m_is_closed1f0) return;
    m_is_closed1f0 = 0;
    m_content1f8 = content;
    m_type1f4 = m_content1f8.type;
    if (m_content1f8.count < 1) {
        m_content1f8.count = 1;
    } else if (m_content1f8.count > kEntryNum) {
        m_content1f8.count = kEntryNum;
    }
    if (!m_guide2a8) m_guide2a8 = new (nullptr, -1, nullptr) ButtonGuide();
}

void TitlePopup::vf09(float elapsed) {
    if (m_is_closed1f0) return;
    if (!m_ui40) {
        if (!OggyBaseSe::vf07()) return;
        OggyBaseSe::vf08(1, -1, -1);
        SetIntegerSlotValue(0, m_content1f8.type);
        SetIntegerSlotValue(1, m_content1f8.value04);
        SetWideStringSlotValue(2, m_content1f8.header.c_str());
        SetIntegerSlotValue(3, m_content1f8.count);
        for (int i = 0; i < kEntryNum; ++i) {
            SetWideStringSlotValue(i + 4, m_content1f8.titles[i].c_str());
            SetWideStringSlotValue(i + 6, m_content1f8.infos[i].c_str());
        }
    }
    if (m_guide2a8) m_guide2a8->vf09(elapsed);
    OggyBaseSe::vf09(elapsed);
}

}}}  // namespace XG::Game::Menu
