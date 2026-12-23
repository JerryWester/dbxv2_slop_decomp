#include "XG/Heap.h"
#include "Game/Common/Chat/LogWindow.h"

namespace XG { namespace Game { namespace Common { namespace Chat {
// GUESS: interfaces of the provider. Only the slots used here have a signature;
// no body behind them was read.
class WindowObject {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;  // one step
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35(void (*callback)(), void* owner) = 0;
    virtual unsigned __int64 vf36(const void* name) = 0;
    virtual void vf37() = 0;
    virtual void vf38(unsigned __int64 id, void* arguments, int count, const void* result) = 0;
};
class WindowManager {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual WindowObject* vf21(void* context, int value, void* extra, int last_value) = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25(WindowObject* window) = 0;
};
WindowManager* sub_140790710();
}}}}

// This function's address is registered only; its callable signature is unknown.
extern "C" void sub_1402a54f0();

namespace XG { namespace Game { namespace Common { namespace Chat {
// Address identities only; original contents and encoding have not been read.
extern const unsigned char dat_140f9f040[];
extern const unsigned char dat_140f9f050[];

LogWindow::LogWindow()
    : m_handle(nullptr), m_open_id(0), m_close_id(0), m_window_state(0) {}

inline void LogWindow::Clear() {
    if (m_handle) {
        sub_140790710()->vf25(static_cast<WindowObject*>(m_handle));
        m_handle = nullptr;
    }
    m_open_id = 0;
    m_close_id = 0;
    m_window_state = 0;
}

inline LogWindow::~LogWindow() {
    Clear();
}

void LogWindow::sub_1402a5560() {
    Clear();
}

int LogWindow::sub_1402a55b0() {
    return m_window_state == 2;
}

void LogWindow::sub_1402a55c0() {
    if (m_handle) {
        static_cast<WindowObject*>(m_handle)->vf38(m_open_id, nullptr, 0, nullptr);
        m_window_state = 1;
    } else {
        m_window_state = 2;
    }
}

int LogWindow::sub_1402a5610() {
    return m_window_state == 0;
}

void LogWindow::sub_1402a5620() {
    if (m_handle) {
        static_cast<WindowObject*>(m_handle)->vf38(m_close_id, nullptr, 0, nullptr);
        m_window_state = 3;
    } else {
        m_window_state = 0;
    }
}

void LogWindow::sub_1402a5670(void* context, int value, void* extra, int last_value) {
    Clear();
    m_handle = sub_140790710()->vf21(context, value, extra, last_value);
    m_open_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f040);
    m_close_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f050);
    static_cast<WindowObject*>(m_handle)->vf35(&sub_1402a54f0, this);
}

void LogWindow::sub_1402a5750() {
    if (m_handle) {
        static_cast<WindowObject*>(m_handle)->vf01();
    }
}

}}}}
