#include "XG/Heap.h"
#include "Game/Menu/TtlMenuTopMenu.h"
#include <cstddef>

// Normal teardown inlines the public destructor around this existing SDK
// cleanup provider; the constructor's unwind uses the public wrapper.
namespace std {
extern template void vector<unsigned int>::_Tidy();
extern template vector<unsigned short>::~vector();
}

namespace XG { namespace Game { namespace Menu {
namespace {
// Borrowed access prefixes only, not complete object or middleware layouts.
struct ChildDrawPrefix { unsigned char unknown00[0x228]; int state228; };
struct EventNumbersPrefix {
    OggyEventPrefix first;
    unsigned char unknown30[0x18];
    double second_number;
};
static_assert(offsetof(EventNumbersPrefix, second_number) == 0x48, "second event number");
}
struct TopMenuManagerPrefix { unsigned char unknown00[0x630]; void* controller630; };
extern TopMenuManagerPrefix* g_top_menu_manager;
extern const char g_top_menu_dialog_key[];
void sub_1402c7810(Common::OggyBase* self);
int sub_14066d5a0(OggyBase* self);
int sub_14066d580(OggyBase* self);
void sub_1408d4810(void* self, int enabled);
void sub_14066d830(OggyBase* self, int mask, int enabled);
const char* sub_140668d10(TopMenuManagerPrefix* self, const char* key, int flags);
void sub_14065f550(OggyBase* self);
void sub_1402c82a0(Common::OggyBase* self, int index, int enabled);
void sub_1408cd760(TtlMenuTopMenu* self, int first, int second);
void sub_14062c9f0(OggyBase* self);
void sub_1408bbe90(OggyBase* self);

TtlMenuTopMenu::~TtlMenuTopMenu() {
    if (m_child1f8 != nullptr) {
        delete m_child1f8;
        m_child1f8 = nullptr;
    }
    if (m_child200 != nullptr) {
        delete m_child200;
        m_child200 = nullptr;
    }
    if (m_child210 != nullptr) {
        delete m_child210;
        m_child210 = nullptr;
    }
    if (m_dialog220 != nullptr) {
        delete m_dialog220;
        m_dialog220 = nullptr;
    }
    if (m_child228 != nullptr) {
        delete m_child228;
        m_child228 = nullptr;
    }
    if (m_child230 != nullptr) {
        delete m_child230;
        m_child230 = nullptr;
    }
    if (m_child238 != nullptr) {
        delete m_child238;
        m_child238 = nullptr;
    }
    if (m_child208 != nullptr) {
        delete m_child208;
        m_child208 = nullptr;
    }
    if (m_child240 != nullptr) {
        delete m_child240;
        m_child240 = nullptr;
    }
    if (m_child248 != nullptr) {
        delete m_child248;
        m_child248 = nullptr;
    }
    if (m_child2b0 != nullptr) {
        delete m_child2b0;
        m_child2b0 = nullptr;
    }
    if (m_child2d8 != nullptr) {
        delete m_child2d8;
        m_child2d8 = nullptr;
    }
    if (m_child258 != nullptr) {
        delete m_child258;
        m_child258 = nullptr;
    }
    sub_1402c7810(this);
    if (sub_14066d5a0(this) && !sub_14066d580(this)) {
        if (g_top_menu_manager->controller630 != nullptr)
            sub_1408d4810(g_top_menu_manager->controller630, 0);
    }
    Battle::ReleaseCharacterFiles(&m_files2b8);
}

void TtlMenuTopMenu::vf15() {
    if (m_state1f0 == 21) return;
    sub_14066d830(this, 2, 1);
    sub_14066d830(this, 4, 0);
    if (m_dialog220 != nullptr) {
        delete m_dialog220;
        m_dialog220 = nullptr;
    }
    m_dialog220 = XG_NEW CmnDialog();
    m_dialog220->Open(2, sub_140668d10(g_top_menu_manager, g_top_menu_dialog_key, 0),
                      0, nullptr, nullptr, 1, -1, -1);
    m_state1f0 = 20;
}

void TtlMenuTopMenu::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_selection1f4 = static_cast<int>(event->first_number);
        sub_14066d830(this, 2, 1);
        sub_14066d830(this, 4, 1);
        sub_14065f550(m_child200);
        sub_1402c82a0(this, 13, 0);
        m_state1f0 = 21;
    }
}

void TtlMenuTopMenu::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1) {
        const auto* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
        sub_1408cd760(this, static_cast<int>(event->first_number),
                      static_cast<int>(numbers->second_number));
    }
}

void TtlMenuTopMenu::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    m_child200->vf11(context);
    if (m_child228 != nullptr) m_child228->vf11(context);
    if (m_child230 != nullptr && !sub_14066d5a0(m_child230)) m_child230->vf11(context);
    if (m_child238 != nullptr && !sub_14066d5a0(m_child238)) m_child238->vf11(context);
    if (m_child210 != nullptr) m_child210->vf11(context);
    if (m_child208 != nullptr) m_child208->vf11(context);
    if (m_child260 != nullptr) m_child260->vf11(context);
    if (m_child240 != nullptr) m_child240->vf11(context);
    if (m_child248 != nullptr) m_child248->vf11(context);
    if (m_child2b0 != nullptr) m_child2b0->vf11(context);
    if (m_child260 == nullptr ||
        reinterpret_cast<const ChildDrawPrefix*>(m_child260)->state228 != 0)
        m_child1f8->vf11(context);
    if (m_child258 != nullptr) m_child258->vf11(context);
    if (m_dialog220 != nullptr) m_dialog220->vf11(context);
    if (m_child2d8 != nullptr) {
        m_child2d8->vf11(context);
        m_child1f8->vf11(context);
    }
    if (m_child4a0 != nullptr) m_child4a0->vf11(context);
}

void TtlMenuTopMenu::vf09(float elapsed) {
    m_child200->vf09(elapsed);
    m_child1f8->vf09(elapsed);
    const TopMenuCallbackPrefix& callback = m_callbacks2e0[m_state1f0];
    if (callback.call(reinterpret_cast<unsigned char*>(this) + callback.receiver_delta,
                      elapsed)) return;
    OggyBase::vf09(elapsed);
    if (m_child228 != nullptr) {
        if (sub_14066d5a0(m_child228)) {
            if (m_child228 != nullptr) {
                delete m_child228;
                m_child228 = nullptr;
            }
        } else {
            m_child228->vf09(elapsed);
        }
    }
    if (m_child230 != nullptr) {
        if (sub_14066d5a0(m_child230)) {
            if (m_child230 != nullptr) {
                delete m_child230;
                m_child230 = nullptr;
            }
        } else {
            sub_14062c9f0(m_child230);
            m_child230->vf09(elapsed);
        }
    }
    if (m_child238 != nullptr) {
        if (sub_14066d5a0(m_child238)) {
            if (m_child238 != nullptr) {
                delete m_child238;
                m_child238 = nullptr;
            }
        } else {
            sub_1408bbe90(m_child238);
            m_child238->vf09(elapsed);
        }
    }
    if (m_child2d8 != nullptr) {
        if (sub_14066d5a0(m_child2d8)) {
            if (m_child2d8 != nullptr) {
                delete m_child2d8;
                m_child2d8 = nullptr;
            }
        } else {
            m_child2d8->vf09(elapsed);
        }
    }
    if (m_child258 != nullptr) {
        if (sub_14066d5a0(m_child258)) {
            if (m_child258 != nullptr) {
                delete m_child258;
                m_child258 = nullptr;
            }
        } else {
            m_child258->vf09(elapsed);
        }
    }
}
}}}
