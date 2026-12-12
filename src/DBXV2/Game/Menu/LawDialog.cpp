#include "XG/Heap.h"
#include "Game/Menu/LawDialog.h"
#include "Game/Menu/StpDialog.h"
#include "Eva/EmDrawContext.h"
#include <string>

// Shared out of line string members.
namespace std {
extern template basic_string<char>::~basic_string();
extern template basic_string<char>& basic_string<char>::assign(const char*);
extern template void basic_string<wchar_t>::_Tidy_deallocate();
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*, size_t);
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
int sub_14066d590(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d850(OggyBase* self, int value);
int sub_1402b9920();                         // current text language
const char* sub_1402b9930(int language);     // language name
int sub_140788790();                         // store service exists

// GUESS: name. Text record filled by the store service.
struct LawText {
    LawText() : name(""), text(L"") {}
    std::string name;
    std::wstring text;
};

// GUESS: name. Store service returned by sub_140788630.
class LawStoreService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;                      // +0x20: acknowledge the last result
    virtual void vf05() = 0;                      // +0x28
    virtual int vf06() = 0;                       // +0x30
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
    virtual int vf22(const char* language) = 0;   // +0xb0: request the notice
    virtual int vf23() = 0;                       // +0xb8: notice received
    virtual int vf24(LawText* text) = 0;          // +0xc0: copy the notice
    virtual void vf25() = 0;
    virtual void vf26(int enable) = 0;            // +0xd0
};
LawStoreService* sub_140788630();

extern const int g_law_dialog_messages[2];  // dat_1410ba500: StpDialog messages 1 and 3

LawDialog::LawDialog() : m_type(0), m_state(kStateIdle), m_dialog(nullptr) {
    sub_14066d620(this, "data/msg/menu_stp", 1);
    OggyBase::vf05();
    m_text.clear();
}

inline LawDialog::~LawDialog() {
    m_text.clear();
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
}

void LawDialog::vf11(Eva::EmDrawContext* ctx) {
    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    unsigned int priority = device->GetPriorityUser();
    device->PushPriority();
    device->SetPriorityUser(priority + 10);
    device->ApplyPriority();
    CmnDialog::vf11(ctx);
    if (m_dialog != nullptr) {
        m_dialog->vf11(ctx);
    }
    device->PopPriority();
}

void LawDialog::Close() {
    m_state = kStateEnd;
}

void LawDialog::Start(int type) {
    m_type = type;
    m_state = kStateBegin;
}

__forceinline int LawDialog::IsServiceReady(int type) {
    if (type == 1) {
        return sub_140788630()->vf06();
    }
    return 0;
}

__forceinline int LawDialog::RequestText(int type) {
    if (type == 1) {
        int language = sub_1402b9920() != 0;
        if (sub_140788790()) {
            return sub_140788630()->vf22(sub_1402b9930(language));
        }
    }
    return 0;
}

__forceinline int LawDialog::IsTextReceived(int type) {
    if (type == 1 && sub_140788790()) {
        return sub_140788630()->vf23();
    }
    return 0;
}

__forceinline const wchar_t* LawDialog::ReceiveText(int type) {
    if (type == 1) {
        LawText text;
        if (sub_140788790() && sub_140788630()->vf24(&text)) {
            m_text = text.text;
            return m_text.c_str();
        }
    }
    return L" ";
}

void LawDialog::vf09(float elapsed) {
    if (sub_14066d5a0(this) || !OggyBase::vf07()) {
        return;
    }
    if (m_dialog != nullptr && !m_dialog->vf07()) {
        return;
    }
    switch (m_state) {
    case kStateBegin:
        if (m_dialog != nullptr) {
            if (sub_14066d590(m_dialog)) {
                m_state = kStateEnd;
                if (m_dialog != nullptr) {
                    m_dialog->RequestClose();
                }
            } else if (IsServiceReady(m_type)) {
                if (RequestText(m_type)) {
                    m_state = kStateRequest;
                } else {
                    m_state = kStateError;
                    OpenMessage(1);
                }
            } else if (m_dialog->IsClosed()) {
                m_state = kStateError;
                OpenMessage(1);
                EndService(m_type);
            }
        } else if (m_type != 1) {
            m_state = kStateError;
            OpenMessage(1);
        } else {
            sub_140788630()->vf04();
            sub_140788630()->vf05();
            OpenMessage(0);
        }
        break;
    case kStateRequest:
        if (m_dialog != nullptr) {
            if (sub_14066d590(m_dialog)) {
                m_state = kStateEnd;
                if (m_dialog != nullptr) {
                    m_dialog->RequestClose();
                }
                EndService(m_type);
            } else if (IsTextReceived(m_type)) {
                if (m_dialog != nullptr) {
                    m_dialog->RequestClose();
                }
                m_state = kStateShow;
                Open(6, ReceiveText(m_type), 0, nullptr, nullptr, 0, -1, -1);
            } else if (m_dialog->IsClosed()) {
                m_state = kStateError;
                OpenMessage(1);
                EndService(m_type);
            }
        } else {
            m_state = kStateEnd;
            EndService(m_type);
        }
        break;
    case kStateShow:
        if (sub_14066d5a0(this)) {
            m_state = kStateEnd;
        }
        break;
    case kStateError:
        if (m_dialog != nullptr) {
            if (sub_14066d590(m_dialog) || sub_14066d5a0(m_dialog)) {
                m_state = kStateEnd;
                if (m_dialog != nullptr) {
                    m_dialog->RequestClose();
                }
            }
        } else {
            OpenMessage(1);
        }
        break;
    case kStateEnd:
        sub_14066d830(this, 1, 1);
        if (m_dialog != nullptr) {
            m_dialog->RequestClose();
        }
        break;
    }
    CmnDialog::vf09(elapsed);
    if (m_dialog != nullptr) {
        if (sub_14066d5a0(m_dialog)) {
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
        } else {
            m_dialog->vf09(elapsed);
        }
    }
}

void LawDialog::EndService(int type) {
    if (type == 1 && sub_140788790()) {
        sub_140788630()->vf26(1);
    }
}

void LawDialog::OpenMessage(int index) {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    int message = g_law_dialog_messages[index];
    if (message != 0) {
        m_dialog = XG_NEW StpDialog();
        m_dialog->Open(message, 0, 0);
        if (index == 1) {
            sub_14066d850(this, 0);
        }
    }
}
}}}  // namespace XG::Game::Menu
