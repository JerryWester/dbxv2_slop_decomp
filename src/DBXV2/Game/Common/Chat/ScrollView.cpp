#include "XG/Heap.h"
#include "Game/Common/Chat/ScrollView.h"

namespace XG { namespace Game { namespace Sound {
// Existing game-owned contract, as used by TtlSoundUtil; provider stays opaque.
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity,
                     void* listener, void* forward, float maximum,
                     int attack_ms, int bypass, int flags);
}}}

namespace XG { namespace ao {
void CProc<Game::Common::Chat::ScrollView>::Proc(int) {
    if (m_func) (static_cast<Game::Common::Chat::ScrollView*>(this)->*m_func)();
}
}}

namespace XG { namespace Game { namespace Common { namespace Chat {
// Opaque input predicates, declared only from this owned caller's argument flow.
int sub_1402ef020(unsigned int mask);
int sub_1402ed9e0(unsigned int key);
int sub_1402ef370();
int sub_1402edd80();
int sub_1402ef1e0();
int sub_1402edaf0();

ScrollView::ScrollView() { Reset(); }
inline ScrollView::~ScrollView() { Reset(); }

void ScrollView::Reset() {
    m_view_state = 0;
    m_log_view.sub_1402a2720();
    m_log_window.sub_1402a5910();
    SetProc(nullptr);
}

void ScrollView::Initialize(void* log_context, int log_value, void* window_context,
                            int window_value, void* window_extra,
                            int window_last_value, void* window_more,
                            ScrollContext* scroll_context) {
    Reset();
    m_view_state = 0;
    m_log_view.sub_1402a2a70(log_context, log_value, scroll_context, -1);
    m_log_window.sub_1402a5980(window_context, window_value, window_extra,
                             window_last_value, window_more);
    m_log_window.sub_1402a5f30(0, 0, scroll_context->sub_1400431a0());
}

void ScrollView::Update(void* context) {
    if (m_view_state != 0) {
        m_log_window.sub_1402a5900(context);
        m_log_view.sub_1402a2700(context);
    }
}

void ScrollView::Open() {
    m_view_state = 1;
    SetProc(&ScrollView::StateOpening);
}

void ScrollView::Close() {
    m_view_state = 3;
    SetProc(&ScrollView::StateClosing);
}

void ScrollView::StateClosed() {
    m_log_view.sub_1402a3640(0);
    m_log_window.sub_1402a6200();
}

void ScrollView::StateClosing() {
    if (GetCount() == 0) {
        m_log_window.sub_1402a5620();
        Sound::CreateAndPlayCue(0, 1, -1, nullptr, nullptr, nullptr, nullptr,
                               -1.0f, 0, 0, 0);
    }
    m_log_view.sub_1402a3640(0);
    m_log_window.sub_1402a6200();
    if (m_log_window.sub_1402a5610() != 0) {
        m_log_window.sub_1402a5ad0(0);
        m_view_state = 0;
        SetProc(&ScrollView::StateClosed);
    }
}

void ScrollView::StateOpening() {
    if (GetCount() == 0) {
        m_log_window.sub_1402a55c0();
        Sound::CreateAndPlayCue(0, 7, -1, nullptr, nullptr, nullptr, nullptr,
                               -1.0f, 0, 0, 0);
    }
    m_log_view.sub_1402a2d10();
    m_log_view.sub_1402a3640(0);
    m_log_window.sub_1402a6200();
    if (m_log_window.sub_1402a55b0() != 0) {
        m_view_state = 2;
        SetProc(&ScrollView::StateOpened);
    }
}

void ScrollView::StateOpened() {
    int direction = 0;
    if (sub_1402ef020(0x100000) != 0 || sub_1402ed9e0(0xd3) != 0) {
        direction = -1;
    } else if (sub_1402ef020(0x200000) != 0 || sub_1402ed9e0(0xd1) != 0) {
        direction = 1;
    }
    if (direction != 0) {
        int position = m_log_window.sub_1402a5fe0(direction);
        m_log_view.sub_1402a2d80(position, 1);
        Sound::CreateAndPlayCue(0, 4, -1, nullptr, nullptr, nullptr, nullptr,
                               -1.0f, 0, 0, 0);
    }
    if (m_log_view.m_flag_a8 == 0) {
        if (sub_1402ef370() != 0 || sub_1402ed9e0(0xc8) != 0 ||
            sub_1402edd80() != 0) {
            if (m_log_view.sub_1400ada10() != 0) {
                m_log_view.sub_1402a2da0(m_log_view.sub_1400ada10() - 1);
            }
        } else if (sub_1402ef1e0() != 0 || sub_1402ed9e0(0xd0) != 0 ||
                   sub_1402edaf0() != 0) {
            unsigned int position = m_log_view.sub_1400ada10();
            unsigned int limit = m_log_view.sub_1402a28e0();
            if (position < limit) {
                m_log_view.sub_1402a2da0(m_log_view.sub_1400ada10() + 1);
            }
        }
    }
    m_log_view.sub_1402a3640(1);
    m_log_window.sub_1402a6200();
    int value = m_log_view.sub_1402a2cc0();
    m_log_window.sub_1402a5ad0(value);
    if (value != 0) {
        const void* second = m_log_view.sub_1402a2880();
        const void* first = m_log_view.sub_1402a2820();
        m_log_window.sub_1402a5b30(first, second);
    }
}

}}}}
