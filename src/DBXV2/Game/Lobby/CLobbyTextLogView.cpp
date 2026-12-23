#include "Game/Lobby/CLobbyTextLogView.h"

#include "Eva/EmDrawContext.h"
#include "Game/Lobby/LobbyPhotoArt.h"
#include "XG/OggyManager.h"

namespace XG {
namespace Game {
namespace Lobby {

extern void* g_1415880a0;  // exists while the matching lobby runs

CLobbyTextLogView::CLobbyTextLogView()
    : m_view08(nullptr), m_scrollView10(nullptr), m_scrollViewVisible1c(0), m_unk20(0) {
    m_viewVisible18 = 0;
}

inline CLobbyTextLogView::~CLobbyTextLogView() {
    if (m_view08 != nullptr) {
        delete m_view08;
        m_view08 = nullptr;
    }
    if (m_scrollView10 != nullptr) {
        delete m_scrollView10;
        m_scrollView10 = nullptr;
    }
    m_viewVisible18 = 0;
    m_scrollViewVisible1c = 0;
}

void CLobbyTextLogView::Draw(Eva::EmDrawContext* context) {
    sub_140790710()->BeginDraw(context->GetGeDevice());
    if (m_scrollView10 != nullptr && m_scrollViewVisible1c && !m_scrollView10->IsClosed()) {
        m_scrollView10->Update(context);
    } else if (m_view08 != nullptr && m_viewVisible18 && !m_view08->IsClosed()) {
        m_view08->Update(context);
    }
    sub_140790710()->SetDevice(context->GetGeDevice());
}

int CLobbyTextLogView::IsScrollViewClosed() const {
    return m_scrollView10 != nullptr ? m_scrollView10->IsClosed() : 0;
}

int CLobbyTextLogView::IsViewOpened() const {
    if (m_view08 == nullptr) {
        return 0;
    }
    return m_view08->IsOpened();
}

int CLobbyTextLogView::IsScrollViewOpened() const {
    if (m_scrollView10 == nullptr) {
        return 0;
    }
    return m_scrollView10->IsOpened();
}

// Not matching: the game stores -2 for an exception frame that no handler reads; the other instructions
// are the same.
void CLobbyTextLogView::ShowView() {
    if (g_1415880a0 == nullptr && (!LobbyPhotoArt::HasInstance() || LobbyPhotoArt::GetInstance()->sub_14040da40())) {
        return;
    }
    if (!HasInstance()) {
        return;
    }
    if (!s_instance->IsViewOpened()) {
        GetInstance()->OpenView();
    }
    GetInstance()->ResetIdleTime();
}

void CLobbyTextLogView::CloseView() {
    if (m_view08 != nullptr) {
        m_view08->Close();
    }
}

void CLobbyTextLogView::CloseScrollView() {
    if (m_scrollView10 != nullptr) {
        m_scrollView10->Close();
    }
}

void CLobbyTextLogView::OpenScrollView() {
    if (m_scrollView10 != nullptr) {
        m_scrollView10->Open();
    }
}

void CLobbyTextLogView::SetViewVisible(const int& visible) { m_viewVisible18 = visible; }

void CLobbyTextLogView::SetScrollViewVisible(const int& visible) { m_scrollViewVisible1c = visible; }

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
