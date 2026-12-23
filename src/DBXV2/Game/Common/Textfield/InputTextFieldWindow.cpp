#include "XG/Heap.h"
#include "Game/Common/Textfield/InputTextFieldWindow.h"
#include "Game/Menu/TextInputPopup.h"

namespace std {
extern template char* allocator<char>::allocate(size_t);  // 0x140020af0
}

namespace XG { namespace Game {
namespace Menu {
void sub_1402c7560(OggyBase* self, int index, int value);  // shared by the menus
}

namespace Common { namespace Textfield {

InputTextFieldWindow::InputTextFieldWindow() : m_result08(kEditing), m_text10(""), m_type30(0), m_popup38(nullptr) {}

InputTextFieldWindow::~InputTextFieldWindow() {
    if (m_popup38 != nullptr) {
        delete m_popup38;
        m_popup38 = nullptr;
    }
}

void InputTextFieldWindow::Open(int type) {
    m_type30 = type;
    m_popup38 = XG_NEW Menu::TextInputPopup(0, 0);
}

int InputTextFieldWindow::IsLoaded() {
    if (m_popup38 != nullptr && !m_popup38->vf07()) return 0;
    return 1;
}

void InputTextFieldWindow::Start() {
    if (m_popup38 != nullptr && m_popup38->IsReady()) {
        Menu::sub_1402c7560(m_popup38, 0x17, 3);
        m_popup38->Start(m_type30);
    }
}

int InputTextFieldWindow::Update(float elapsed) {
    m_result08 = kEditing;
    if (m_popup38 == nullptr) return kEditing;
    if (m_popup38->IsSuspended()) {
        if (m_popup38->GetMenuFlag2()) {
            m_text10 = m_popup38->GetText();
            m_result08 = kEntered;
        } else {
            m_result08 = kCancelled;
        }
        m_popup38->Close();
        m_popup38->ClearJob1();
    } else {
        m_popup38->vf09(elapsed);
    }
    return m_result08;
}

std::string InputTextFieldWindow::GetText() {
    return m_text10;
}

}}}}  // namespace XG::Game::Common::Textfield
