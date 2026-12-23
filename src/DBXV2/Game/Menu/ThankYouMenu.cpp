#include "XG/Heap.h"
#include "Game/Menu/ThankYouMenu.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
extern void* g_1415681d0;                                     // dat_1415681d0: menu service
void* sub_140668cb0(void* service);                           // item-text table
const wchar_t* sub_140678a00(void* table, int category, int item);
void* sub_14061aa00(int category, int item);                  // item lookup
int sub_140616b80(int category, int item, int count, int flags);  // grants an item

ThankYouMenu::ThankYouMenu()
    : OggyBase(0, 0), m_dialog(nullptr), m_state(&ThankYouMenu::StateInit), m_result(0), m_quit(0) {
}

void ThankYouMenu::Quit() {
    m_quit = 1;
    CallQuitMenu();
}

void ThankYouMenu::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_state != nullptr && (this->*m_state)()) {
        return;
    }
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
    }
}

int ThankYouMenu::StateFinish() {
    sub_14066d830(this, 4, m_result);
    sub_14066d830(this, 1, 1);
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    m_state = nullptr;
    return 0;
}

int ThankYouMenu::StateInit() {
    m_dialog = XG_NEW CmnDialog();
    // "A player who helped you earlier is here. Send a thank-you?"
    m_dialog->Open(2,
                   L"\x5148\x307b\x3069\x52a9\x3051\x3066\x304f\x308c\x305f\x30d7\x30ec\x30a4\x30e4\x30fc\x304c"
                   L"\x3044\x307e\x3059\x3002\n\x30b5\x30f3\x30ad\x30e5\x30fc\x3057\x307e\x3059\x304b\xff1f",
                   0, nullptr, nullptr, 0, -1, -1);
    m_state = &ThankYouMenu::StateAsk;
    return 0;
}

int ThankYouMenu::StateWait() {
    if (m_dialog == nullptr) {
        return 0;
    }
    if (!m_dialog->IsSuspended()) {
        if (m_quit) {
            CallQuitMenu();
        }
    } else {
        m_state = &ThankYouMenu::StateFinish;
    }
    return 0;
}

int ThankYouMenu::StateAsk() {
    if (m_dialog == nullptr || !m_dialog->IsSuspended()) {
        return 0;
    }
    m_result = m_dialog->GetMenuFlag2();
    if (m_result) {
        const wchar_t* name = L"";
        if (sub_14061aa00(6, 25)) {
            name = sub_140678a00(sub_140668cb0(g_1415681d0), 6, 25);
            sub_140616b80(6, 25, 1, 0);
        }
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        wchar_t text[256] = {};
        // "As thanks for your thank-you, you received the following item.\n\n%s x %d"
        sub_1402ab5d0(text, 256,
                      L"\x30b5\x30f3\x30ad\x30e5\x30fc\x3057\x305f\x304a\x793c\x306b\x4ee5\x4e0b\x306e\x30a2\x30a4"
                      L"\x30c6\x30e0\x3092\x53d6\x5f97\x3057\x307e\x3057\x305f\x3002\n\n%s \x00d7 %d",
                      name, 1);
        m_dialog = XG_NEW CmnDialog();
        m_dialog->Open(1, text, 0, nullptr, nullptr, 0, -1, -1);
        m_state = &ThankYouMenu::StateWait;
    } else {
        m_state = &ThankYouMenu::StateFinish;
    }
    return 0;
}
}}}  // namespace XG::Game::Menu
