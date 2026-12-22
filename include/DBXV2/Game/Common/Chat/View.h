#pragma once
#include "ao/CProcBase.h"
#include "Game/Common/Chat/LogView.h"
#include "Game/Common/Chat/LogWindow.h"
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Chat {
class View;
struct ViewLayoutChecks;
}}}}

// C665 folds this callback with the already-matched no-argument SaveIcon
// dispatcher. Owned View state bodies use only this; the virtual Proc(int)
// argument is deliberately ignored at this new specialization boundary.
namespace XG { namespace ao {
template <> class CProc<Game::Common::Chat::View> : public CProcBase {
public:
    typedef void (Game::Common::Chat::View::*ProcFunc)();
    CProc() : m_func(nullptr) { ResetCount(); ResetTime(); ResetCount(); }
    ~CProc() override {}
    void Proc(int) override;
    void SetProc(ProcFunc func) { m_func = func; ResetCount(); ResetTime(); }
private:
    ProcFunc m_func;
};
}}

namespace XG { namespace Game { namespace Common { namespace Chat {
// C665/C666: CProc<View> state controller containing two polymorphic log members.
// Method names are GUESS; member implementations and complete APIs remain external.
class View : public ao::CProc<View> {
public:
    View();
    ~View() override;
    void Initialize(void* log_context, int log_value, void* window_context,
                    int window_value, void* window_extra, int window_last_value,
                    void* log_extra);
    void Update(void* context);
    void Reset();
    void Open();
    void Close();
    int IsClosed() const;
    int IsOpened() const;
private:
    void StateClosed();
    void StateClosing();
    void StateOpening();
    void StateOpened();
    int m_view_state;          // +0x60: 0 closed, 1 opening, 2 opened, 3 closing
    LogView m_log_view;        // +0x68
    LogWindow m_log_window;    // +0xd0
    friend struct ViewLayoutChecks;
};
struct ViewLayoutChecks {
    static_assert(offsetof(View, m_view_state) == 0x60, "C665 state offset");
    static_assert(offsetof(View, m_log_view) == 0x68, "C665 LogView offset");
    static_assert(offsetof(View, m_log_window) == 0xd0, "C665 LogWindow offset");
};
static_assert(sizeof(ao::CProc<View>::ProcFunc) == 0x18, "C665 native state PMF");
static_assert(sizeof(ao::CProc<View>) == 0x60, "C665 procedure prefix");
static_assert(sizeof(View) == 0xf8, "C666 three native allocation sites");
static_assert(alignof(View) == 8, "C666 native alignment");
}}}}
