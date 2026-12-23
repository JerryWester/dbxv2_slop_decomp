#include "XG/Heap.h"
#include "Game/Menu/PopupCombo.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/Message/File.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
extern template basic_string<wchar_t> operator+(basic_string<wchar_t>&&, const wchar_t*);  // 0x14051db40
}

namespace XG { namespace Game { namespace Menu {
extern Common::InputMgr* g_141568158;
extern const char* g_popup_combo_files_1414bc8c0[2];  // movie and textures

std::wstring sub_1402e4870(int button, int size);  // markup of a button of the current device

enum { kGuide = 30 };

// The lookup by narrow name returns the raw text of the table, UTF-16 here.
inline const wchar_t* ResolveText(const Common::Message::MsgData* messages, const char* name, unsigned int sub_index) {
    return reinterpret_cast<const wchar_t*>(Common::Message::MsgData::ResolveTextA(messages, name, sub_index));
}

PopupCombo::PopupCombo() : OggyBaseSe(2, 9), m_guide2b0(nullptr) {
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_popup_combo_files_1414bc8c0[i], 1, 0);
    SetFileIndices(0, 1);
    OggyBase::vf05();
    m_guide2b0 = new (nullptr, -1, nullptr) ButtonGuide();
}

PopupCombo::~PopupCombo() {
    if (m_guide2b0) {
        delete m_guide2b0;
        m_guide2b0 = nullptr;
    }
}

void PopupCombo::SetTexts(const Common::Message::MsgData* messages, int unused2, int unused3, int value) {
    SetIntegerSlotValue(0, value);
    m_texts1f0[0].assign(ResolveText(messages, "BHD_BTN_00_006", 0));
    SetWideStringSlotValue(1, m_texts1f0[0].c_str());
    m_texts1f0[1].assign(ResolveText(messages, "BHD_STR_02_000", 0));
    SetWideStringSlotValue(2, m_texts1f0[1].c_str());
    m_texts1f0[2].assign(ResolveText(messages, "BHD_BTN_00_014", 0));
    SetWideStringSlotValue(3, m_texts1f0[2].c_str());
    m_texts1f0[3].assign(ResolveText(messages, "BHD_BTN_00_015", 0));
    SetWideStringSlotValue(4, m_texts1f0[3].c_str());
    m_texts1f0[kTextButton1] = sub_1402e4870(5, 1) + L" ";
    SetWideStringSlotValue(5, m_texts1f0[kTextButton1].c_str());
    m_texts1f0[kTextButton2] = sub_1402e4870(6, 1) + L" ";
    SetWideStringSlotValue(6, m_texts1f0[kTextButton2].c_str());
    SetIntegerSlotValue(7, 0);
    SetIntegerSlotValue(8, 1);
}

void PopupCombo::vf09(float elapsed) {
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        if (m_guide2b0 && !m_guide2b0->vf07()) return;
        OggyBase::vf08(1, -1, -1);
        m_guide2b0->SetGuide(kGuide, 0, 0);
        return;
    }
    if (g_141568158->IsChanged()) {
        m_texts1f0[kTextButton1] = sub_1402e4870(5, 1) + L" ";
        SetWideStringSlotValue(5, m_texts1f0[kTextButton1].c_str());
        m_texts1f0[kTextButton2] = sub_1402e4870(6, 1) + L" ";
        SetWideStringSlotValue(6, m_texts1f0[kTextButton2].c_str());
    }
    OggyBase::vf09(elapsed);
    if (m_guide2b0) {
        if (GetMenuFlag1()) m_guide2b0->SetGuide(0, 0, 0);
        m_guide2b0->vf09(elapsed);
    }
}

void PopupCombo::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended()) return;
    OggyBase::vf11(context);
    if (m_guide2b0) m_guide2b0->vf11(context);
}
}}}  // namespace XG::Game::Menu
