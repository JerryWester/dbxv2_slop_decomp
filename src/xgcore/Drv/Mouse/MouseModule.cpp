#include "Drv/Mouse/MouseModule.h"
#include <limits.h>
#include "XG/Heap.h"

namespace XG {
namespace Drv {

extern HWND g_window_handles[];

namespace Mouse {

extern const Input s_no_input;
extern CursorMode s_cursor_mode;

void Cursor::Update(Input& input, float seconds) {
    if (m_force_visible) {
        m_visible = 1;
        m_changed = 0;
        m_elapsed = 0.0f;
        return;
    }
    switch (s_cursor_mode) {
        case CURSOR_NORMAL: UpdateNormal(input, seconds); break;
        case CURSOR_HIDDEN: UpdateHidden(input); break;
        case CURSOR_LOCKED: UpdateLocked(input); break;
    }
    m_changed = 0;
}

void Cursor::UpdateNormal(Input& input, float seconds) {
    m_visible = 1;
    m_position.x = m_position.y = 0;
    if (input.movement.x || input.movement.y || input.pressed || input.released || m_changed) {
        m_elapsed = 0.0f;
    } else if (m_timeout > 0.0f) {
        m_elapsed += seconds;
        if (m_elapsed > m_timeout) m_visible = 0;
    }
}

void Cursor::UpdateHidden(Input&) { m_visible = 0; }

void Cursor::UpdateLocked(Input& input) {
    m_visible = 0;
    if (m_changed) {
        m_position = input.position;
    } else {
        input.position = m_position;
    }
}

inline void Cursor::SetMode(CursorMode mode) {
    if (s_cursor_mode != mode) {
        s_cursor_mode = mode;
        m_changed = 1;
    }
}

inline void Cursor::SetTimeout(float timeout) {
    if (m_timeout != timeout) {
        m_timeout = timeout;
        m_elapsed = 0.0f;
        m_changed = 1;
    }
}

MouseModule::MouseModule()
    : m_status(ModuleStatus()), m_device_num(0), m_callback(nullptr), m_callback_user(nullptr),
      m_min_x(0), m_min_y(0), m_max_x(INT_MAX), m_max_y(INT_MAX) {}

MouseModule::~MouseModule() {}

void MouseModule::vf02() {
    for (std::map<ULONG_PTR, Device>::iterator device = m_devices.begin(); device != m_devices.end(); ++device) {
        std::list<EventSource*>& sources = device->second.sources;
        for (std::list<EventSource*>::iterator it = sources.begin(); it != sources.end(); ++it) {
            (*it)->Finalize();
            delete *it;
        }
    }
    m_devices.clear();
}

ErrorCode MouseModule::vf03(float seconds) {
    for (std::map<ULONG_PTR, Device>::iterator device = m_devices.begin(); device != m_devices.end(); ++device) {
        std::list<EventSource*>& sources = device->second.sources;
        for (std::list<EventSource*>::iterator it = sources.begin(); it != sources.end(); ++it) {
            (*it)->Update(seconds);
        }
        UpdateDevice(device->second);
    }
    UpdateCursor(seconds);
    if (m_callback) {
        for (std::map<ULONG_PTR, Device>::iterator device = m_devices.begin(); device != m_devices.end(); ++device) {
            m_callback((unsigned int)device->first, device->second.input, m_callback_user);
        }
    }
    return kErrorCode_Success;
}

void MouseModule::SetScreenSize(int width, int height) {
    m_max_x = width;
    m_max_y = height;
}

Device* MouseModule::GetDevice(ULONG_PTR device) {
    std::map<ULONG_PTR, Device>::iterator it = m_devices.find(device);
    return it != m_devices.end() ? &it->second : nullptr;
}

Device* MouseModule::AddDevice(ULONG_PTR device) {
    if (!m_devices.count(device)) ++m_device_num;
    return &m_devices[device];
}

void MouseModule::vf13(float seconds) { UpdateCursor(seconds); }

const Input& MouseModule::GetWInput() { return s_no_input; }

void MouseModule::SetInputCallback(InputCallback callback, void* user) {
    m_callback = callback;
    m_callback_user = user;
}

static inline void addEvent(std::vector<Event>& events, int type, unsigned int buttons, POINT position, int wheel) {
    events.emplace_back();
    Event& event = events.back();
    event.type = type;
    event.buttons = buttons;
    event.position = position;
    event.wheel = wheel;
}

void MouseModule::UpdateDevice(Device& device) {
    Input& input = device.input;
    input = device.last_input;
    input.movement.x = input.movement.y = 0;
    input.wheel = 0;
    device.events = std::vector<Event>();

    for (std::list<RawEvent>::iterator it = device.raw_events.begin(); it != device.raw_events.end(); ++it) {
        switch (it->type) {
            case RawEvent::MOVE_BY:
                input.movement.x += it->x;
                input.movement.y += it->y;
                break;
            case RawEvent::MOVE_TO:
                input.position.x = it->x;
                input.position.y = it->y;
                addEvent(device.events, EVENT_MOVE, input.buttons, input.position, 0);
                break;
            case RawEvent::MOVE_CURSOR_BY:
                input.movement.x += it->x;
                input.movement.y += it->y;
                input.position.x += it->x;
                input.position.y += it->y;
                if (input.position.x < m_min_x) input.position.x = m_min_x;
                if (input.position.x > m_max_x) input.position.x = m_max_x;
                if (input.position.y < m_min_y) input.position.y = m_min_y;
                if (input.position.y > m_max_y) input.position.y = m_max_y;
                addEvent(device.events, EVENT_MOVE, input.buttons, input.position, 0);
                break;
            case RawEvent::SET_BUTTONS: {
                unsigned int changed = it->x ^ input.buttons;
                unsigned int released = changed & input.buttons;
                input.buttons = it->x;
                unsigned int pressed = changed & it->x;
                if (pressed) {
                    if (pressed & BUTTON_LEFT) addEvent(device.events, EVENT_BUTTON_DOWN, BUTTON_LEFT, input.position, 0);
                    if (pressed & BUTTON_RIGHT) addEvent(device.events, EVENT_BUTTON_DOWN, BUTTON_RIGHT, input.position, 0);
                    if (pressed & BUTTON_MIDDLE) addEvent(device.events, EVENT_BUTTON_DOWN, BUTTON_MIDDLE, input.position, 0);
                    if (pressed & BUTTON_X1) addEvent(device.events, EVENT_BUTTON_DOWN, BUTTON_X1, input.position, 0);
                    if (pressed & BUTTON_X2) addEvent(device.events, EVENT_BUTTON_DOWN, BUTTON_X2, input.position, 0);
                }
                if (released) {
                    if (released & BUTTON_LEFT) addEvent(device.events, EVENT_BUTTON_UP, BUTTON_LEFT, input.position, 0);
                    if (released & BUTTON_RIGHT) addEvent(device.events, EVENT_BUTTON_UP, BUTTON_RIGHT, input.position, 0);
                    if (released & BUTTON_MIDDLE) addEvent(device.events, EVENT_BUTTON_UP, BUTTON_MIDDLE, input.position, 0);
                    if (released & BUTTON_X1) addEvent(device.events, EVENT_BUTTON_UP, BUTTON_X1, input.position, 0);
                    if (released & BUTTON_X2) addEvent(device.events, EVENT_BUTTON_UP, BUTTON_X2, input.position, 0);
                }
                break;
            }
            case RawEvent::TURN_WHEEL:
                input.wheel += it->x;
                addEvent(device.events, EVENT_WHEEL, input.buttons, input.position, it->x);
                break;
        }
    }

    unsigned int changed = device.last_input.buttons ^ input.buttons;
    input.pressed = changed & input.buttons;
    input.released = changed & device.last_input.buttons;
    device.last_input = input;
    device.raw_events = std::list<RawEvent>();
}

void MouseModule::UpdateCursor(float seconds) {
    Device* device = GetDevice(0);
    if (device) {
        m_cursor.SetMode(device->cursor_mode);
        m_cursor.SetTimeout(device->cursor_timeout);
        m_cursor.Update(device->input, seconds);
    }
}

void WindowsCursor::Update(Input& input, float seconds) {
    if (s_cursor_mode == CURSOR_HIDDEN) {
        int count = ShowCursor(FALSE);
        while (count >= 0) count = ShowCursor(FALSE);
    } else {
        Cursor::Update(input, seconds);
    }
}

void WindowsCursor::UpdateHidden(Input&) { m_visible = !isOver(m_window); }

void WindowsCursor::UpdateLocked(Input& input) {
    HWND window = m_window;
    m_visible = 0;
    RECT rect;
    GetClientRect(window, &rect);
    ClientToScreen(window, reinterpret_cast<POINT*>(&rect.left));
    ClientToScreen(window, reinterpret_cast<POINT*>(&rect.right));
    ClipCursor(&rect);
    if (m_changed) {
        GetCursorPos(&m_position);
    } else {
        SetCursorPos(m_position.x, m_position.y);
        input.position = m_position;
    }
    ClipCursor(nullptr);
}

int WindowsCursor::isOver(HWND window) {
    RECT rect;
    GetClientRect(window, &rect);
    ClientToScreen(window, reinterpret_cast<POINT*>(&rect.left));
    ClientToScreen(window, reinterpret_cast<POINT*>(&rect.right));
    POINT cursor;
    GetCursorPos(&cursor);
    return PtInRect(&rect, cursor) ? 1 : 0;
}

inline void WindowsCursor::SetWindow(HWND window) {
    if (m_window != window) {
        m_window = window;
        m_changed = 1;
    }
}

InputQueue::InputQueue() : window(nullptr) {
    events = &event_buffers[0];
    next_events = &event_buffers[1];
    input = &input_buffers[0];
    next_input = &input_buffers[1];
    event_buffers[0].reserve(8);
    event_buffers[1].reserve(8);
    memset(input_buffers, 0, sizeof(input_buffers));
}

InputQueue::~InputQueue() {}

LRESULT WindowSource::HookWindowMessage(HWND, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_INPUT: {
            RAWINPUT raw;
            UINT size = sizeof(raw);
            GetRawInputData((HRAWINPUT)lp, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));
            if (raw.header.dwType != RIM_TYPEMOUSE) break;
            if (raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {
                int width, height;
                if (raw.data.mouse.usFlags & MOUSE_VIRTUAL_DESKTOP) {
                    width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
                    height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
                } else {
                    width = GetSystemMetrics(SM_CXSCREEN);
                    height = GetSystemMetrics(SM_CYSCREEN);
                }
                float x = raw.data.mouse.lLastX / 65535.0f * width;
                float y = raw.data.mouse.lLastY / 65535.0f * height;
                if (m_last_x >= 0.0f || m_last_y >= 0.0f) {
                    m_device->raw_events.emplace_back(RawEvent::MOVE_BY);
                    RawEvent& event = m_device->raw_events.back();
                    event.x = (int)(x - m_last_x);
                    event.y = (int)(y - m_last_y);
                }
                m_last_x = x;
                m_last_y = y;
            } else {
                m_device->raw_events.emplace_back(RawEvent::MOVE_BY);
                RawEvent& event = m_device->raw_events.back();
                event.x = raw.data.mouse.lLastX;
                event.y = raw.data.mouse.lLastY;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            m_device->raw_events.emplace_back(RawEvent::MOVE_TO);
            RawEvent& event = m_device->raw_events.back();
            event.x = (short)LOWORD(lp);
            event.y = (short)HIWORD(lp);
            break;
        }
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_XBUTTONDOWN:
        case WM_XBUTTONUP: {
            m_device->raw_events.emplace_back(RawEvent::SET_BUTTONS);
            RawEvent& event = m_device->raw_events.back();
            event.x = 0;
            if (wp & MK_LBUTTON) event.x |= BUTTON_LEFT;
            if (wp & MK_RBUTTON) event.x |= BUTTON_RIGHT;
            if (wp & MK_MBUTTON) event.x |= BUTTON_MIDDLE;
            if (wp & MK_XBUTTON1) event.x |= BUTTON_X1;
            if (wp & MK_XBUTTON2) event.x |= BUTTON_X2;
            break;
        }
        case WM_MOUSEWHEEL: {
            m_device->raw_events.emplace_back(RawEvent::TURN_WHEEL);
            m_device->raw_events.back().x = GET_WHEEL_DELTA_WPARAM(wp);
            break;
        }
    }
    return 0;
}

DeviceMouseModule::DeviceMouseModule() {}

DeviceMouseModule::~DeviceMouseModule() {}

void DeviceMouseModule::ResetInput() {
    for (int i = 0; i < MAX_DEVICES; ++i) {
        InputQueue& queue = m_queues[i];
        queue.events->clear();
        queue.next_events->clear();
        queue.input_buffers[0].Clear();
        queue.input_buffers[1].Clear();
    }
}

ErrorCode DeviceMouseModule::vf01(int) {
    for (unsigned int i = 0; i < MAX_DEVICES; ++i) {
        HWND window = g_window_handles[i];
        if (!window) continue;
        Device* device = AddDevice((ULONG_PTR)window);
        EventSource* source = XG_NEW_ALIGNED(16) WindowSource(device, window);
        if (source) device->sources.push_back(source);
    }
    if (m_device_num >= 1) {
        RAWINPUTDEVICE mouse;
        mouse.usUsagePage = 1;
        mouse.usUsage = 2;
        if (m_device_num == 1) {
            mouse.dwFlags = RIDEV_INPUTSINK;
            mouse.hwndTarget = g_window_handles[0];
        } else {
            mouse.dwFlags = 0;
            mouse.hwndTarget = nullptr;
        }
        RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
    }
    m_status = ModuleStatus(1);
    return kErrorCode_Success;
}

void DeviceMouseModule::vf02() { MouseModule::vf02(); }

Device* DeviceMouseModule::GetDevice(ULONG_PTR device) {
    if (device < MAX_DEVICES) {
        HWND window = g_window_handles[(unsigned int)device];
        return GetDevice((ULONG_PTR)window);
    }
    return MouseModule::GetDevice(device);
}

const Input& DeviceMouseModule::GetWInput() { return *m_queues[0].next_input; }

LRESULT DeviceMouseModule::HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Device* device = GetDevice((ULONG_PTR)hwnd);
    if (!device || device->sources.empty()) return 0;
    return static_cast<WindowSource*>(device->sources.front())->HookWindowMessage(hwnd, msg, wp, lp);
}

void DeviceMouseModule::UpdateCursor(float seconds) {
    HWND window = GetForegroundWindow();
    Device* device = GetDevice((ULONG_PTR)window);
    if (device) {
        m_cursor.SetWindow(window);
        m_cursor.SetMode(device->cursor_mode);
        m_cursor.SetTimeout(device->cursor_timeout);
        m_cursor.Update(device->input, seconds);
    } else {
        m_cursor.SetWindow(nullptr);
        m_cursor.SetMode(CURSOR_NORMAL);
        m_cursor.SetTimeout(0.0f);
        Input input;
        m_cursor.Update(input, seconds);
    }
}

}  // namespace Mouse
}  // namespace Drv
}  // namespace XG
