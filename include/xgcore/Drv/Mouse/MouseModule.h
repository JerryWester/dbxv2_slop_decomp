#pragma once
// The mouse module. GUESS: the class names and all member names.
#include <map>
#include "Drv/Drv.h"

namespace XG {
namespace Drv {
namespace Mouse {

// Shows, hides or holds the cursor. Table 0x180355b40.
class Cursor {
public:
    Cursor() {
        m_visible = 0;
        m_changed = 0;
        m_force_visible = 0;
        m_position.x = 0;
        m_position.y = 0;
        m_elapsed = 0.0f;
        m_timeout = 0.0f;
    }
    virtual ~Cursor() {}
    virtual void Update(Input& input, float seconds);        // [1]
    virtual void UpdateNormal(Input& input, float seconds);  // [2]
    virtual void UpdateHidden(Input& input);                 // [3]
    virtual void UpdateLocked(Input& input);                 // [4]

    int IsVisible() const { return m_visible; }
    void ForceVisible(int force) { m_force_visible = force; }
    void SetMode(CursorMode mode);
    void SetTimeout(float timeout);

protected:
    int m_visible;        // 0x08
    int m_changed;        // 0x0c a setting, since the last update
    int m_force_visible;  // 0x10
    POINT m_position;     // 0x14 where a locked cursor stays
    float m_elapsed;      // 0x1c seconds without input
    float m_timeout;      // 0x20 after which the cursor disappears; 0 is never
};

// Table 0x180355e70.
class WindowsCursor : public Cursor {
public:
    WindowsCursor() : m_window(nullptr) {}
    virtual void Update(Input& input, float seconds);
    virtual void UpdateHidden(Input& input);
    virtual void UpdateLocked(Input& input);

    void SetWindow(HWND window);

private:
    int isOver(HWND window);

    HWND m_window;  // 0x28
};
static_assert(sizeof(WindowsCursor) == 0x30, "WindowsCursor size");

// Fills the raw events of a device.
class EventSource {
public:
    EventSource(Device* device) : m_device(device) {}
    virtual ~EventSource() {}
    virtual int Initialize() { return 0; }
    virtual void Finalize() {}
    virtual void Update(float) {}
    virtual Device* GetDevice() { return m_device; }

protected:
    Device* m_device;  // 0x08
};

// The messages of a window. Table 0x180355f38.
class WindowSource : public EventSource {
public:
    WindowSource(Device* device, HWND window)
        : EventSource(device), m_window(window), m_last_x(-1.0f), m_last_y(-1.0f) {}
    LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

private:
    HWND m_window;            // 0x10
    float m_last_x, m_last_y;  // 0x18 of a device with absolute positions
};
static_assert(sizeof(WindowSource) == 0x20, "WindowSource size");

typedef void (*InputCallback)(unsigned int device, Input& input, void* user);

// The part that does not depend on Windows messages. Table 0x180355b68.
class MouseModule : public ModuleBase {
public:
    MouseModule();
    virtual ~MouseModule();
    virtual ErrorCode vf01(int) { return kErrorCode_Success; }
    virtual void vf02();
    virtual ErrorCode vf03(float seconds);
    virtual ModuleType GetModuleType() { return MODULE_MOUSE; }
    virtual ModuleStatus GetModuleStatus() { return m_status; }
    virtual int GetDeviceNum() { return m_device_num; }
    virtual LRESULT HookWindowMessage(HWND, UINT, WPARAM, LPARAM) { return 0; }
    virtual void ResetInput() {}
    virtual int IsCursorVisible() { return m_cursor.IsVisible(); }
    virtual void SetScreenSize(int width, int height);
    virtual Device* GetDevice(ULONG_PTR device);
    virtual Device* AddDevice(ULONG_PTR device);
    virtual void vf13(float seconds);
    virtual const Input& GetWInput();
    virtual DeviceStatus GetStatus(unsigned int) { return DeviceStatus(); }
    virtual void SetInputCallback(InputCallback callback, void* user);       // [16]
    virtual void ForceCursorVisible(int force) { m_cursor.ForceVisible(force); }  // [17]
    virtual void UpdateDevice(Device& device);                               // [18]
    virtual void UpdateCursor(float seconds);                                // [19]

protected:
    ModuleStatus m_status;               // 0x08
    int m_device_num;                    // 0x0c
    InputCallback m_callback;            // 0x10
    void* m_callback_user;               // 0x18
    int m_min_x, m_min_y;                // 0x20 limits of the position
    int m_max_x, m_max_y;                // 0x28
    WindowsCursor m_cursor;              // 0x30
    std::map<ULONG_PTR, Device> m_devices;  // 0x60 by window
};
static_assert(sizeof(MouseModule) == 0x70, "MouseModule size");

// The input of one window: the last update, and what arrives until the next
// one. Nothing here fills it.
struct InputQueue {
    InputQueue();
    ~InputQueue();

    HWND window;
    std::vector<Event> event_buffers[2];  // 0x08
    Input input_buffers[2];               // 0x38
    std::vector<Event>* events;           // 0x78
    std::vector<Event>* next_events;      // 0x80
    Input* input;                         // 0x88
    Input* next_input;                    // 0x90
};
static_assert(sizeof(InputQueue) == 0x98, "InputQueue size");

// The mouse of Windows. Table 0x180355e98.
class DeviceMouseModule : public MouseModule {
public:
    enum { MAX_DEVICES = 4 };

    DeviceMouseModule();
    virtual ~DeviceMouseModule();
    virtual ErrorCode vf01(int param);
    virtual void vf02();
    virtual LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    virtual void ResetInput();
    virtual Device* GetDevice(ULONG_PTR device);
    virtual const Input& GetWInput();
    virtual void UpdateCursor(float seconds);

private:
    InputQueue m_queues[MAX_DEVICES];        // 0x70
    std::map<HWND, InputQueue*> m_windows;   // 0x2d0
};
static_assert(sizeof(DeviceMouseModule) == 0x2e0, "DeviceMouseModule size");

}  // namespace Mouse
}  // namespace Drv
}  // namespace XG
