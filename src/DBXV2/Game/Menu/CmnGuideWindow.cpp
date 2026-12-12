#include "XG/Heap.h"
#include "Game/Menu/CmnGuideWindow.h"

// The string buffer allocation is shared out of line (sub_1401c4c10).
namespace std {
extern template wchar_t* allocator<wchar_t>::allocate(size_t);
}

namespace XG { namespace Game { namespace Menu {

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c7810(Common::OggyBase* self);
int sub_14066d5a0(OggyBase* self);  // flag 1: suspended
int sub_14066d590(OggyBase* self);  // flag 2
int sub_14066d580(OggyBase* self);  // flag 4
void sub_14066d830(OggyBase* self, int mask, int enabled);
int sub_1402b9cf0();  // whether dat_141582d04 is 8..10

extern const char* g_guide_window_files[2];  // dat_1414bf940: GUIDEWINDOW.iggy, .iggytex

// 32-byte movie argument. Type 3 carries an integer, type 6 a wide string.
struct GuideUiValue {
    int type;
    int unknown04;
    void* unknown08;
    union {
        int integer;
        const wchar_t* text;
    };
    int length;
};
static_assert(sizeof(GuideUiValue) == 0x20, "UI value size");

CmnGuideWindow::CmnGuideWindow(int system_type, const std::wstring& text)
    : OggyBaseSe(2, 10), m_system_type(system_type), m_start_pending(0), m_text_pending(0),
      m_text(text), m_fn_system_type(0), m_fn_set_text_guide(0), m_fn_start(0), m_fn_end(0),
      m_fn_exit(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_guide_window_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    sub_14066d830(this, 1, 1);
    sub_14066d830(this, 2, 1);
    sub_14066d830(this, 4, 0);
}

inline CmnGuideWindow::~CmnGuideWindow() {
    sub_1402c7810(this);
}

void CmnGuideWindow::vf13(const OggyEventPrefix* event) {
    OggyBase::vf13(event);
    sub_1402c7810(this);
}

void CmnGuideWindow::End() {
    if (sub_14066d5a0(this) || sub_14066d590(this)) {
        return;
    }
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_fn_end, nullptr, 0, nullptr);
    } else {
        sub_14066d830(this, 1, 1);
        sub_14066d830(this, 2, 1);
        sub_14066d830(this, 4, 0);
    }
}

void CmnGuideWindow::Exit() {
    if (sub_14066d5a0(this) || sub_14066d590(this)) {
        return;
    }
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_fn_exit, nullptr, 0, nullptr);
    } else {
        sub_14066d830(this, 1, 1);
        sub_14066d830(this, 2, 1);
        sub_14066d830(this, 4, 1);
    }
}

void CmnGuideWindow::Start() {
    if (sub_14066d590(this) && !sub_14066d5a0(this)) {
        return;
    }
    if (sub_14066d5a0(this) && sub_14066d580(this)) {
        return;
    }
    sub_14066d830(this, 1, 0);
    sub_14066d830(this, 2, 0);
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_fn_start, nullptr, 0, nullptr);
    } else {
        m_start_pending = 1;
    }
}

// Retail expands the same body in SendText and vf09.
__forceinline void CmnGuideWindow::InvokeSetTextGuide() {
    Common::OggyUiPrefix* ui = m_ui40;
    GuideUiValue value;
    value.type = 6;
    value.text = m_text.c_str();
    value.length = static_cast<int>(m_text.size());
    ui->interface->set_member(ui, m_fn_set_text_guide, nullptr, 1, &value);
}

// Not matching: retail inlines the string assignment, including its
// reallocation through allocator::allocate (sub_1401c4c10), while v141 /Ob1
// keeps basic_string::assign(const wchar_t*, size_t) out of line here.
void CmnGuideWindow::SetText(const std::wstring& text) {
    m_text = text;
    if (sub_14066d5a0(this) || sub_14066d590(this)) {
        return;
    }
    if (m_ui40 != nullptr) {
        SendText();
    } else {
        m_text_pending = 1;
    }
}

void CmnGuideWindow::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (sub_14066d590(this) || !OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(0, -1, -1);
        Common::OggyUiPrefix* ui = m_ui40;
        m_fn_system_type = ui->interface->lookup(ui, "SystemType");
        m_fn_set_text_guide = ui->interface->lookup(ui, "SetTextGuide");
        m_fn_start = ui->interface->lookup(ui, "Start");
        m_fn_end = ui->interface->lookup(ui, "End");
        m_fn_exit = ui->interface->lookup(ui, "Exit");
        ui = m_ui40;
        int platform = sub_1402b9cf0();
        GuideUiValue values[3];
        values[0].type = 3;
        values[0].integer = m_system_type;
        values[1].type = 6;
        values[1].text = m_text.c_str();
        values[1].length = static_cast<int>(m_text.size());
        values[2].type = 3;
        values[2].integer = platform;
        ui->interface->set_member(ui, m_fn_system_type, nullptr, 3, values);
        if (m_start_pending) {
            m_ui40->interface->set_member(m_ui40, m_fn_start, nullptr, 0, nullptr);
            m_start_pending = 0;
        }
        if (m_text_pending) {
            InvokeSetTextGuide();
            m_text_pending = 0;
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}

void CmnGuideWindow::SendText() {
    InvokeSetTextGuide();
}
}}}  // namespace XG::Game::Menu
