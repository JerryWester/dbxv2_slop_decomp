#include "Game/Menu/EditChara.h"

namespace XG {
namespace Game {
namespace Menu {

EditChara::~EditChara() {
    if (m_obj6b8 != nullptr) { delete m_obj6b8; m_obj6b8 = nullptr; }
    if (m_obj6c0 != nullptr) { delete m_obj6c0; m_obj6c0 = nullptr; }
    if (m_obj6c8 != nullptr) { delete m_obj6c8; m_obj6c8 = nullptr; }
    if (m_obj6d0 != nullptr) { delete m_obj6d0; m_obj6d0 = nullptr; }
    if (m_obj6d8 != nullptr) { delete m_obj6d8; m_obj6d8 = nullptr; }
    if (m_obj6e0 != nullptr) { delete m_obj6e0; m_obj6e0 = nullptr; }
    if (m_obj6e8 != nullptr) { delete m_obj6e8; m_obj6e8 = nullptr; }
    if (m_sub718 != nullptr) { delete m_sub718; m_sub718 = nullptr; }
    if (m_obj6f0 != nullptr) { delete m_obj6f0; m_obj6f0 = nullptr; }
    if (m_objb70 != nullptr) { delete m_objb70; m_objb70 = nullptr; }
    if (m_char_files_ptr != nullptr) {
        delete m_char_files_ptr;
        m_char_files_ptr = nullptr;
    }

    Func66DBD0();
    Func4FDED0();

    sub_140363bf0(m_snd708);
    m_snd708 = nullptr;
}


void sub_1402c83f0(OggyBase* self, int index, int value);

void EditChara::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    m_obj6b8->Draw(ctx);
    if (m_obj6c0 != nullptr) m_obj6c0->Draw(ctx);
    if (m_obj6c8 != nullptr) m_obj6c8->Draw(ctx);
    if (m_obj6d0 != nullptr) m_obj6d0->Draw(ctx);
    if (m_obj6d8 != nullptr) m_obj6d8->Draw(ctx);
    if (m_obj6e0 != nullptr) m_obj6e0->Draw(ctx);
    if (m_obj6e8 != nullptr) m_obj6e8->Draw(ctx);
    if (m_objb70 != nullptr) m_objb70->Draw(ctx);
    if (m_obj6f0 != nullptr) m_obj6f0->Draw(ctx);
}

void EditChara::vf13(const OggyEventPrefix*) {
    sub_1402c83f0(this, 4, 1);
    m_obj6b8->Func56490(0, 0, 0);
}

void EditChara::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    OnEvent(static_cast<int>(event->first_number), static_cast<int>(numbers->second_number));
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
