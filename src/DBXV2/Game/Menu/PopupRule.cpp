#include "XG/Heap.h"
#include "Game/Menu/PopupRule.h"
#include "Game/Menu/PopupRuleUI.h"
#include "Game/Common/FrameTiming.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::operator=(const basic_string<wchar_t>&);  // 0x14058d6c0
}

namespace XG { namespace Job {
inline Helper::~Helper() { Clear(); }
}}

namespace XG { namespace Game { namespace Menu {
int sub_1406195a0();  // cancel is pressed
int sub_1406195d0();  // decide is pressed

PopupRule::PopupRule(const std::wstring& title, const std::vector<Entry>& entries) {
    m_title60 = title;
    m_entries80 = entries;
    m_is_finished98 = 0;
    m_is_decided9c = 0;
    m_uia0 = nullptr;
    SetState(&PopupRule::StateLoad);
}

PopupRule::~PopupRule() {
    Clear();
    DeleteUi();
}

inline void PopupRule::DeleteUi() {
    if (m_uia0) {
        delete m_uia0;
        m_uia0 = nullptr;
    }
}

void PopupRule::Draw(Eva::EmDrawContext* context) {
    if (m_uia0) m_uia0->vf11(context);
}

void PopupRule::StateLoad() {
    if (GetPrevCount() == 0) {
        DeleteUi();
        m_uia0 = new (nullptr, -1, nullptr) PopupRuleUI();
        m_uia0->Load();
    }
    if (m_uia0->IsLoaded()) {
        m_uia0->Create();
        m_uia0->SetTitle(m_title60.c_str());
        m_uia0->SetContentCount(static_cast<unsigned int>(m_entries80.size()));
        for (unsigned int i = 0; i < static_cast<unsigned int>(m_entries80.size()); ++i) {
            m_uia0->SetContent(i, m_entries80[i].first00.c_str(), m_entries80[i].second20.c_str());
        }
        SetState(&PopupRule::StateStart);
    }
}

void PopupRule::StateEnd() {
    if (GetPrevCount() == 0) m_uia0->End();
    if (m_uia0->IsEnded()) {
        DeleteUi();
        m_is_finished98 = 1;
        SetState(nullptr);
    }
}

void PopupRule::StateInput() {
    if (sub_1406195d0()) {
        m_is_decided9c = 1;
        SetState(&PopupRule::StateEnd);
    } else if (sub_1406195a0()) {
        m_is_decided9c = 0;
        SetState(&PopupRule::StateEnd);
    }
}

void PopupRule::StateStart() {
    if (GetPrevCount() == 0) m_uia0->Start();
    if (m_uia0->IsStarted()) SetState(&PopupRule::StateInput);
}

void PopupRule::Update() {
    SingleBase::Update();
    if (m_uia0) m_uia0->vf09(Common::GetFrameDelta());
}
}}}  // namespace XG::Game::Menu
