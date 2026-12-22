#include "XG/Heap.h"
#include "Game/Common/Chat/LogWindow.h"

namespace {
// Only the observed argument contracts are modeled; provider bodies stay opaque.
struct WindowManagerABI;
struct WindowManagerVTableABI {
    void* unreviewed_slots0_20[21];
    void* (*slot21)(WindowManagerABI*, void*, int, void*, int);
    void* unreviewed_slots22_24[3];
    void (*slot25)(WindowManagerABI*, void*);
};
struct WindowManagerABI { const WindowManagerVTableABI* table; };
struct WindowObjectABI;
struct WindowObjectVTableABI {
    void* unreviewed_slot0;
    void (*slot1)(WindowObjectABI*);
    void* unreviewed_slots2_34[33];
    void (*slot35)(WindowObjectABI*, void (*)(), void*);
    unsigned __int64 (*slot36)(WindowObjectABI*, const void*);
    void* unreviewed_slot37;
    void (*slot38)(WindowObjectABI*, unsigned __int64, void*, int, const void*);
};
struct WindowObjectABI { const WindowObjectVTableABI* table; };
static_assert(offsetof(WindowManagerVTableABI, slot21) == 0xa8, "owned create slot");
static_assert(offsetof(WindowManagerVTableABI, slot25) == 0xc8, "owned release slot");
static_assert(offsetof(WindowObjectVTableABI, slot35) == 0x118, "owned callback slot");
static_assert(offsetof(WindowObjectVTableABI, slot36) == 0x120, "owned identifier slot");
static_assert(offsetof(WindowObjectVTableABI, slot38) == 0x130, "owned invoke slot");
}

extern "C" void* sub_140790710();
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
        auto* manager = static_cast<WindowManagerABI*>(sub_140790710());
        manager->table->slot25(manager, m_handle);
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
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_open_id, nullptr, 0, nullptr);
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
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_close_id, nullptr, 0, nullptr);
        m_window_state = 3;
    } else {
        m_window_state = 0;
    }
}

void LogWindow::sub_1402a5670(void* context, int value, void* extra, int last_value) {
    Clear();
    auto* manager = static_cast<WindowManagerABI*>(sub_140790710());
    m_handle = manager->table->slot21(manager, context, value, extra, last_value);
    auto* object = static_cast<WindowObjectABI*>(m_handle);
    m_open_id = object->table->slot36(object, dat_140f9f040);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_close_id = object->table->slot36(object, dat_140f9f050);
    object = static_cast<WindowObjectABI*>(m_handle);
    object->table->slot35(object, &sub_1402a54f0, this);
}

void LogWindow::sub_1402a5750() {
    if (m_handle) {
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot1(object);
    }
}

}}}}
