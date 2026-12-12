#include "XG/Heap.h"
#include "Game/Menu/CSZenyWindow.h"
#include "Game/Menu/LawDialog.h"

// The wide string constructor and append are shared out of line.
namespace std {
extern template basic_string<wchar_t>::basic_string(const wchar_t*);
extern template basic_string<wchar_t>& basic_string<wchar_t>::append(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);
int sub_14066d5d0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_140556c20(LawDialog* dialog);
void sub_140556c30(LawDialog* dialog, int mode);
int sub_1402b9ad0();
std::wstring sub_1402e4830(int button);  // button icon text
int sub_1402eef80(unsigned int button);  // pad button triggered
int sub_1402ed9e0(unsigned int key);     // key triggered
void* sub_14004b9b0(void* system);
unsigned int sub_140833ff0(void* state);
unsigned int sub_140832700(void* state);
unsigned int sub_1408327b0(void* state);
unsigned int sub_140832540(void* state);

extern const char* g_zeny_window_files[2];  // dat_1414bef48: ZENY.iggy, .iggytex
extern void* g_141568310;                   // save data system
// GUESS: input state view; +0x8cc is set when the button icons must be redrawn.
struct ZenyInputState {
    unsigned char opaque000[0x8cc];
    int refresh_icons;
};
extern ZenyInputState* g_141568158;

// GUESS: name. Store service returned by sub_140788630.
class ZenyStoreService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual int vf25() = 0;  // +0xc8
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual int vf28() = 0;  // +0xe0
};
ZenyStoreService* sub_140788630();

CSZenyWindow::CSZenyWindow(int show_on_load, int first_kind, int second_kind)
    : OggyBase(2, 7), m_state(kStateLoading), m_show_on_load(show_on_load), m_close_requested(0),
      m_law_dialog(nullptr), m_text200(L" "), m_button_guide(L"") {
    m_kinds[0] = first_kind;
    m_kinds[1] = second_kind;
    sub_1402c8040(this, 0, g_zeny_window_files[0], 1, 0);
    sub_1402c8040(this, 1, g_zeny_window_files[1], 1, 0);
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_stp", 1);
    OggyBase::vf05();
}

inline CSZenyWindow::~CSZenyWindow() {
    if (m_law_dialog != nullptr) {
        delete m_law_dialog;
        m_law_dialog = nullptr;
    }
}

void CSZenyWindow::vf13(const OggyEventPrefix* event) {
    if (event->value_count >= 1) {
        sub_14066d830(this, 1, 1);
    }
}

void CSZenyWindow::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1) {
        const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
        OnEvent(static_cast<int>(numbers->first.first_number), static_cast<int>(numbers->second_number));
    }
}

void CSZenyWindow::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (m_law_dialog != nullptr) {
        m_law_dialog->vf11(ctx);
    }
}

void CSZenyWindow::vf12() {
    m_close_requested = 1;
}

int CSZenyWindow::IsLawDialogOpen() const {
    return m_state == kStateLawDialog;
}

// Retail expands these two bodies in Show and vf09 as well.
__forceinline int CSZenyWindow::UpdateAmountsImpl() {
    void* save = sub_14004b9b0(g_141568310);
    for (int i = 0; i < 2; ++i) {
        unsigned int amount = 0;
        switch (m_kinds[i]) {
        case 0:
            amount = sub_140833ff0(save);
            break;
        case 1:
            amount = sub_140832700(save);
            break;
        case 2:
            amount = sub_1408327b0(save);
            if (amount > 999999999) {
                amount = 999999999;
            }
            break;
        case 3:
            amount = sub_140832540(save);
            break;
        }
        sub_1402c82a0(this, 1 + i, amount);
    }
    return 1;
}

__forceinline int CSZenyWindow::ShowImpl() {
    if (m_state != kStateReady) {
        return 0;
    }
    for (int i = 0; i < 2; ++i) {
        sub_1402c82a0(this, 3 + i, m_kinds[i]);
    }
    UpdateButtonGuide();
    UpdateAmountsImpl();
    m_state = kStateShown;
    return 1;
}

int CSZenyWindow::Show() {
    return ShowImpl();
}

void CSZenyWindow::UpdateButtonGuide() {
    if (sub_1402b9ad0() != 0) {
        return;
    }
    m_button_guide = sub_1402e4830(0x20);
    m_button_guide += L" ";
    m_button_guide += sub_14066d170(this, L"STP_TXT_00_012", 0, 0);
    sub_1402c8340(this, 5, m_button_guide.c_str());
    sub_1402c8340(this, 6, m_text200.c_str());
}

void CSZenyWindow::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    switch (m_state) {
    case kStateLoading:
        if (!OggyBase::vf07()) {
            break;
        }
        OggyBase::vf08(1, -1, -1);
        m_refresh_guide = m_ui40->interface->lookup(m_ui40, "RefreshButtonGuide");
        m_state = kStateReady;
        // fall through
    case kStateReady:
        if (m_show_on_load) {
            ShowImpl();
            m_show_on_load = 0;
            m_state = kStateShown;
        }
        break;
    case kStateLawDialog:
        if (m_law_dialog != nullptr && sub_14066d5a0(m_law_dialog)) {
            m_state = kStateShown;
            if (m_law_dialog != nullptr) {
                delete m_law_dialog;
                m_law_dialog = nullptr;
            }
        }
        if (m_close_requested) {
            if (m_law_dialog != nullptr) {
                sub_140556c20(m_law_dialog);
                if (m_law_dialog != nullptr) {
                    delete m_law_dialog;
                    m_law_dialog = nullptr;
                }
            }
            sub_1402c82a0(this, 0, 0);
            m_state = kStateClosing;
        }
        break;
    case kStateShown:
        if (g_141568158->refresh_icons != 0) {
            UpdateButtonGuide();
        }
        if (m_close_requested) {
            sub_1402c82a0(this, 0, 0);
            m_state = kStateClosing;
        }
        break;
    }
    OggyBase::vf09(elapsed);
    if (m_state == kStateShown && g_141568158->refresh_icons != 0) {
        m_ui40->interface->set_member(m_ui40, m_refresh_guide, nullptr, 0, nullptr);
    }
    if (sub_14066d5d0(this) && (sub_1402eef80(0x800000) || sub_1402ed9e0(0x39))) {
        OnEvent(0, 1);
    }
    if (m_law_dialog != nullptr) {
        m_law_dialog->vf09(elapsed);
    }
}

int CSZenyWindow::UpdateAmounts() {
    return UpdateAmountsImpl();
}

void CSZenyWindow::OnEvent(int type, int value) {
    switch (type) {
    case 0:
        if (sub_1402b9ad0() != 0 || sub_140788630()->vf28() || sub_140788630()->vf25()) {
            break;
        }
        if (value == 1 && (m_kinds[0] == 2 || m_kinds[1] == 2)) {
            if (m_law_dialog == nullptr) {
                m_law_dialog = XG_NEW LawDialog();
                sub_140556c30(m_law_dialog, 1);
            }
            m_state = kStateLawDialog;
        }
        break;
    }
}
}}}  // namespace XG::Game::Menu
