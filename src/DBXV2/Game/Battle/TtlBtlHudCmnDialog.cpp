#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudCmnDialog.h"

#include "Game/Event/TtlBattleCommon.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/TtlMessageData.h"

namespace XG {
namespace Game {
namespace Battle {

const TtlBtlHudCmnDialog::Question TtlBtlHudCmnDialog::s_questions[] = {
    {2, 4, L"TB_SET_PARA_004"},
};

inline void TtlBtlHudCmnDialog::Release() {
    if (m_dialog08 != nullptr) {
        delete m_dialog08;
        m_dialog08 = nullptr;
    }
}

TtlBtlHudCmnDialog::TtlBtlHudCmnDialog() : m_dialog08(nullptr), m_is_accepted10(0) {}

TtlBtlHudCmnDialog::~TtlBtlHudCmnDialog() {
    Reset();
}

void TtlBtlHudCmnDialog::Close() {
    m_dialog08->Close();
}

void TtlBtlHudCmnDialog::Reset() {
    Release();
    m_is_accepted10 = 0;
}

void TtlBtlHudCmnDialog::Open(int question) {
    const Question& entry = s_questions[question];
    Release();
    m_dialog08 = new (nullptr, -1, nullptr) Menu::CmnDialog();
    TtlMessageData* data = Event::g_141581440->GetMessageData();
    const wchar_t* text = data->GetTextW(entry.message04, entry.label08);
    m_dialog08->Open(entry.mode00, text, 1, nullptr, nullptr, 0, -1, -1);
    m_is_accepted10 = 0;
}

void TtlBtlHudCmnDialog::Update(float) {
    if (m_dialog08 == nullptr) return;
    m_dialog08->vf09(0.0f);
    if (m_dialog08->IsSuspended()) {
        m_is_accepted10 = m_dialog08->GetMenuFlag2();
        Release();
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
