#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudHint.h"

#include "Game/Common/Pad/CSystem.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/TtlMessageData.h"

// assign(const wchar_t*) is the shared out-of-line copy (0x140158980).
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {
namespace Battle {

int sub_1402eda30();  // whether the second key of the player is held
int sub_1402eda50();  // whether the first key of the player is held

enum { GUIDE_CLOSE = 91, MESSAGE_HINT = 9 };

std::wstring TtlBtlHudHint::s_label;

TtlBtlHudHint::TtlBtlHudHint() : m_dialog08(nullptr), m_guide10(nullptr) {
    m_guide10 = new (nullptr, -1, nullptr) Menu::ButtonGuide();
    m_guide10->SetGuide(0, 0, 0);
}

TtlBtlHudHint::~TtlBtlHudHint() {
    Reset();
    if (m_guide10 != nullptr) {
        delete m_guide10;
        m_guide10 = nullptr;
    }
}

void TtlBtlHudHint::ClearMessage() {
    s_label.clear();
}

void TtlBtlHudHint::Draw(Eva::EmDrawContext* context) {
    if (m_dialog08 != nullptr) m_dialog08->vf11(context);
    if (m_guide10 != nullptr) m_guide10->vf11(context);
}

void TtlBtlHudHint::Reset() {
    if (m_dialog08 != nullptr) {
        delete m_dialog08;
        m_dialog08 = nullptr;
    }
    if (m_guide10 != nullptr) m_guide10->SetGuide(0, 0, 0);
}

void TtlBtlHudHint::SetMessage(const wchar_t* label) {
    if (label != nullptr) {
        ClearMessage();
        s_label = label;
    }
}

int TtlBtlHudHint::Open() {
    if (Event::g_141581440->Func918710() || s_label.empty()) return 0;
    if (m_dialog08 != nullptr) {
        delete m_dialog08;
        m_dialog08 = nullptr;
    }
    m_dialog08 = new (nullptr, -1, nullptr) Menu::CmnDialog();
    TtlMessageData* data = Event::g_141581440->GetMessageData();
    const wchar_t* text = data->GetTextW(MESSAGE_HINT, s_label.c_str());
    m_dialog08->Open(0, text, 1, nullptr, nullptr, 0, -1, -1);
    if (m_guide10 != nullptr) m_guide10->SetGuide(GUIDE_CLOSE, 0, 0);
    return 1;
}

void TtlBtlHudHint::Update(float seconds) {
    if (m_dialog08 != nullptr) {
        m_dialog08->vf09(0.0f);
        if (Common::Pad::IsDecidePressed() || Common::Pad::IsCancelPressed() || sub_1402eda50() || sub_1402eda30()) {
            m_dialog08->Close();
            if (m_guide10 != nullptr) m_guide10->SetGuide(0, 0, 0);
        }
        if (m_dialog08->IsSuspended() && m_dialog08 != nullptr) {
            delete m_dialog08;
            m_dialog08 = nullptr;
        }
    }
    if (m_guide10 != nullptr) m_guide10->vf09(seconds);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
