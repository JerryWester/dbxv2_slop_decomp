#pragma once
#include "ao/CProcBase.h"
#include "Game/Common/Chat/LogScrollView.h"
#include "Game/Common/Chat/LogWindowEx.h"
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Chat {
class ScrollView;
}}}}

// C665: the same folded no-argument dispatcher as View and SaveIcon.
// Keep the native direct CProcBase inheritance and the existing units intact.
namespace XG { namespace ao {
template <> class CProc<Game::Common::Chat::ScrollView> : public CProcBase {
public:
    typedef void (Game::Common::Chat::ScrollView::*ProcFunc)();
    CProc() : m_func(nullptr) { ResetCount(); ResetTime(); ResetCount(); }
    ~CProc() override {}
    void Proc(int) override;
    void SetProc(ProcFunc func) { m_func = func; ResetCount(); ResetTime(); }
private:
    ProcFunc m_func;
};
}}

namespace XG { namespace Game { namespace Common { namespace Chat {
// C665/C666 controller layout. API names are GUESS; member bodies are external.
class ScrollView : public ao::CProc<ScrollView> {
public:
    ScrollView();
    ~ScrollView() override;
    void Initialize(void* log_context, int log_value, void* window_context,
                    int window_value, void* window_extra, int window_last_value,
                    void* window_more, ScrollContext* scroll_context);
    void Update(void* context);
    void Reset();
    void Open();
    void Close();
    int IsClosed() const;  // ICF View::IsClosed, 0x1402a4d20; no duplicate credit
    int IsOpened() const;  // ICF View::IsOpened, 0x1402a4d30; no duplicate credit
private:
    void StateClosed();
    void StateClosing();
    void StateOpening();
    void StateOpened();
    int m_view_state;               // +0x60
    LogScrollView m_log_view;         // +0x68
    LogWindowEx m_log_window;         // +0x118
    friend struct ScrollViewLayoutChecks;
};
struct ScrollViewLayoutChecks {
    static_assert(offsetof(ScrollView, m_view_state) == 0x60, "C665 state");
    static_assert(offsetof(ScrollView, m_log_view) == 0x68, "C665 log member");
    static_assert(offsetof(ScrollView, m_log_window) == 0x118, "C665 window member");
    static_assert(offsetof(LogScrollView, m_flag_a8) == 0xa8, "owned caller flag");
};
static_assert(sizeof(ao::CProc<ScrollView>::ProcFunc) == 0x18, "C665 native PMF");
static_assert(sizeof(ao::CProc<ScrollView>) == 0x60, "C665 procedure prefix");
static_assert(sizeof(ScrollView) == 0x220, "C666 native allocation");
static_assert(alignof(ScrollView) == 8, "C666 native alignment");
}}}}
