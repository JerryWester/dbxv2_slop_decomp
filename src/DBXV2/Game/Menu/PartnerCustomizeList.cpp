#include "XG/Heap.h"
#include "Game/Menu/PartnerCustomizeList.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/CSDetailWindow.h"
#include "Game/Menu/KeyboardLayout.h"
#include "Game/Menu/StpDialog.h"

namespace std {
extern template vector<wstring>::~vector();  // 0x1402f5e10
}

namespace XG { namespace Game { namespace Menu {
void sub_14066dbd0(OggyBase* self);
void sub_14066d890(OggyBase* self, int first, int second, int third);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);  // text of a message
void sub_1404f5780(CSDetailWindow* detail, int mode, int first, int second);
KeyboardLayout* sub_140698980();  // the only object

// GUESS: name. The title menu and the photo mode ask the same object.
struct PartnerNotifier {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int vf05();
};
PartnerNotifier* sub_1402d6fc0();

PartnerCustomizeList::~PartnerCustomizeList() {
    if (m_detail228) {
        delete m_detail228;
        m_detail228 = nullptr;
    }
    if (m_dialog230) {
        delete m_dialog230;
        m_dialog230 = nullptr;
    }
    if (m_window238) {
        delete m_window238;
        m_window238 = nullptr;
    }
    if (m_window240) {
        delete m_window240;
        m_window240 = nullptr;
    }
    sub_14066dbd0(this);
    Common::OggyBase::vf04();
}

void PartnerCustomizeList::vf09(float elapsed) {
    if (Common::OggyUiPrefix* ui = m_ui40) sub_140698980()->UpdateIcons(ui, &m_keyboard_kind250);
    if (m_detail228) {
        m_detail228->vf09(elapsed);
        if (GetMenuFlag1()) sub_1404f5780(m_detail228, 5, 0, 0);
    }
    if (m_dialog230) m_dialog230->vf09(elapsed);
    if (m_window238) {
        if (m_window238->IsSuspended()) {
            if (m_window238) {
                delete m_window238;
                m_window238 = nullptr;
            }
        } else {
            m_window238->vf09(elapsed);
        }
    }
    if (m_window240) {
        if (m_window240->IsSuspended()) {
            if (m_window240) {
                delete m_window240;
                m_window240 = nullptr;
            }
        } else {
            m_window240->vf09(elapsed);
        }
    }
    if (!m_ui40) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
            sub_14066d890(this, 4, 0, 0);
            if (!m_detail228) {
                m_detail228 = XG_NEW CSDetailWindow(m_text218, 0);
                m_detail228->m_unk29c = 1;
                m_detail228->SubmitDrawJob(0x17, 2);
            }
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}

int PartnerCustomizeList::OpenError() {
    if (m_dialog230) {
        delete m_dialog230;
        m_dialog230 = nullptr;
    }
    StpDialog* dialog = XG_NEW StpDialog();
    dialog->Open(2, 0, 0);
    m_dialog230 = dialog;
    dialog->SubmitDrawJob(0x17, 3);
    return 1;
}

int PartnerCustomizeList::OpenMessage(int message) {
    if (m_dialog230) return 0;
    StpDialog* dialog = XG_NEW StpDialog();
    dialog->Open(message, 0, 0);
    m_dialog230 = dialog;
    dialog->SubmitDrawJob(0x17, 3);
    return 1;
}

int PartnerCustomizeList::OpenQuestion() {
    if (m_dialog230) return 0;
    const wchar_t* key = !m_window240 ? L"ACL_DLG_12_002"
                         : m_window240->m_mode20c == PartnerCustomizeListWindow::kMode2 ? L"ACL_DLG_00_014"
                                                                                         : L"ACL_DLG_12_002";
    m_dialog230 = XG_NEW CmnDialog();
    const wchar_t* text = sub_14066d170(this, key, 0, 0);
    m_dialog230->Open(1, text, 0, nullptr, nullptr, 0, -1, -1);
    m_dialog230->SubmitDrawJob(0x17, 3);
    return 1;
}

int PartnerCustomizeList::CloseDialog() {
    if (m_dialog230) {
        if (m_dialog230->IsSuspended()) {
            if (m_dialog230) {
                delete m_dialog230;
                m_dialog230 = nullptr;
            }
            if (m_window238) m_window238->vf12();
        } else {
            return 0;
        }
    }
    return 1;
}

int PartnerCustomizeList::IsNotifierIdle() { return sub_1402d6fc0()->vf05() == 0; }
}}}  // namespace XG::Game::Menu
