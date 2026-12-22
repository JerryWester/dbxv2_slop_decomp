#include "XG/Heap.h"
#include "Game/Common/Chat/View.h"

namespace XG { namespace ao {
void CProc<Game::Common::Chat::View>::Proc(int) {
    if (m_func) (static_cast<Game::Common::Chat::View*>(this)->*m_func)();
}
}}
namespace XG { namespace Game { namespace Common { namespace Chat {

View::View() {
    Reset();
}

inline View::~View() {
    Reset();
}

void View::Reset() {
    m_view_state = 0;
    m_log_view.sub_1402a27b0();
    m_log_window.sub_1402a5560();
    SetProc(nullptr);
}

void View::Initialize(void* log_context, int log_value, void* window_context,
                      int window_value, void* window_extra, int window_last_value,
                      void* log_extra) {
    Reset();
    m_view_state = 0;
    m_log_view.sub_1402a2ad0(log_context, log_value, log_extra);
    m_log_window.sub_1402a5670(window_context, window_value, window_extra,
                             window_last_value);
}

void View::Update(void* context) {
    if (m_view_state != 0) {
        m_log_window.sub_1402a2680(context);
        m_log_view.sub_1402a2710(context);
    }
}

void View::Open() {
    m_view_state = 1;
    SetProc(&View::StateOpening);
}

void View::Close() {
    m_view_state = 3;
    SetProc(&View::StateClosing);
}

int View::IsClosed() const {
    return m_view_state == 0;
}

int View::IsOpened() const {
    return m_view_state == 2;
}

void View::StateClosed() {
    m_log_view.sub_1402a3790(0.0f);
    m_log_window.sub_1402a5750();
}

void View::StateOpened() {
    m_log_view.sub_1402a3790(1.0f);
    m_log_window.sub_1402a5750();
}

void View::StateClosing() {
    // Existing GetCount declaration is the folded +0x08 previous-frame getter,
    // as independently bound by the matched SaveIcon caller and C669.
    if (GetCount() == 0) m_log_window.sub_1402a5620();
    float transition;
    if (GetCount() < 2) {
        transition = 1.0f - static_cast<float>(GetCount() + 1) / 3.0f;
    } else {
        transition = 0.0f;
    }
    m_log_view.sub_1402a3790(transition);
    m_log_window.sub_1402a5750();
    if (m_log_window.sub_1402a5610() != 0) {
        m_view_state = 0;
        SetProc(&View::StateClosed);
    }
}

void View::StateOpening() {
    if (GetCount() == 0) m_log_window.sub_1402a55c0();
    float transition;
    if (GetCount() < 1) {
        transition = 0.0f;
    } else if (GetCount() < 7) {
        transition = static_cast<float>(GetCount()) / 7.0f;
    } else {
        transition = 1.0f;
    }
    m_log_view.sub_1402a3790(transition);
    m_log_window.sub_1402a5750();
    if (m_log_window.sub_1402a55b0() != 0) {
        m_view_state = 2;
        SetProc(&View::StateOpened);
    }
}

}}}}
