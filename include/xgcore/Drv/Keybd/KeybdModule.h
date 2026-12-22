#pragma once
// The keyboard module. GUESS: the class names and all member names.
#include <map>
#include "Drv/Drv.h"

namespace XG {
namespace Drv {
namespace Keybd {

enum EventType {
    EVENT_KEY_DOWN,
    EVENT_KEY_UP,
    EVENT_CHAR,
};

struct Event {
    Event() : type(0), virtual_key(0), character(0) {}

    int type;                // EventType
    int virtual_key;         // not set for EVENT_CHAR
    unsigned int character;  // only for EVENT_CHAR
};
static_assert(sizeof(Event) == 0xc, "Event size");

// 0x80 is the left key, 1 the right one.
struct ModifierKey {
    unsigned char control;
    unsigned char shift;
    unsigned char alt;
    unsigned char unk03;
};

// A keyboard without keys, table 0x180355a40.
class KeybdModule : public ModuleBase {
public:
    KeybdModule() : m_status(ModuleStatus()), m_device_num(0), m_app_active(1), m_just_activated(0) {}
    virtual ~KeybdModule() {}
    virtual ErrorCode vf01(int) { return kErrorCode_Success; }
    virtual void vf02() {}
    virtual ErrorCode vf03(float) { return kErrorCode_Success; }
    virtual ModuleType GetModuleType() { return MODULE_KEYBD; }
    virtual ModuleStatus GetModuleStatus() { return m_status; }
    virtual int GetDeviceNum() { return m_device_num; }
    virtual LRESULT HookWindowMessage(HWND, UINT, WPARAM, LPARAM) { return 0; }
    virtual int GetEventNum(unsigned int) { return 0; }
    virtual const Event& GetEvent(unsigned int device, int index);
    virtual int GetKeyState(int) { return 0; }
    virtual int IsKeyDown(int) { return 0; }
    virtual int IsKeyDownRepeat(int) { return 0; }
    virtual int IsKeyUp(int) { return 0; }
    virtual const ModifierKey& GetModifier();
    virtual std::string GetKeyLabel(unsigned int key, int unused, int flags);
    virtual DeviceStatus GetStatus(unsigned int) { return DeviceStatus(); }
    virtual void ResetInput() {}
    virtual void JustActivated(bool activated);
    virtual int IsJustActivated() { return m_just_activated; }
    virtual int IsAppActive() { return m_app_active; }
    virtual void SetActive(bool active);
    virtual unsigned int GetScanFromVirtual(unsigned int) { return 0; }
    virtual unsigned int GetVirtualFromScan(unsigned int) { return 0; }

protected:
    ModuleStatus m_status;  // 0x08
    int m_device_num;       // 0x0c
    int m_app_active;       // 0x10
    int m_just_activated;   // 0x14
};
static_assert(sizeof(KeybdModule) == 0x18, "KeybdModule size");

// The events of one window: those of the last update, and those that arrive
// until the next one.
struct EventQueue {
    EventQueue();
    ~EventQueue();
    void Swap();

    std::vector<Event> buffers[2];
    std::vector<Event>* current;  // 0x30
    std::vector<Event>* next;     // 0x38
};
static_assert(sizeof(EventQueue) == 0x40, "EventQueue size");

// The Windows keyboard, table 0x180355db0. Keys are scan codes, with 0x80
// added to the extended ones; the mouse buttons have codes from 0xee.
class DeviceKeybdModule : public KeybdModule {
public:
    enum { MAX_DEVICES = 4, KEY_COUNT = 0x100 };

    DeviceKeybdModule();
    virtual ~DeviceKeybdModule();
    virtual ErrorCode vf01(int param);
    virtual void vf02();
    virtual ErrorCode vf03(float seconds);
    virtual LRESULT HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    virtual int GetEventNum(unsigned int device);
    virtual const Event& GetEvent(unsigned int device, int index);
    virtual int GetKeyState(int key);
    virtual int IsKeyDown(int key);
    virtual int IsKeyDownRepeat(int key);
    virtual int IsKeyUp(int key);
    virtual const ModifierKey& GetModifier();
    virtual void ResetInput();
    virtual unsigned int GetScanFromVirtual(unsigned int vk);
    virtual unsigned int GetVirtualFromScan(unsigned int scan);

private:
    // The other one of the two states.
    int next() const { return m_index == 0 ? 1 : 0; }

    int m_index;                             // 0x18 of the current state in the next two
    unsigned char m_keys[2][KEY_COUNT];      // 0x1c
    float m_timers[2][KEY_COUNT];            // 0x21c seconds to the next repeat, counted up to 0
    int m_repeated[KEY_COUNT];               // 0xa1c pressed, or held long enough
    ModifierKey m_modifier;                  // 0xe1c
    EventQueue m_queues[MAX_DEVICES];        // 0xe20
    std::map<HWND, EventQueue*> m_windows;   // 0xf20
};
static_assert(sizeof(DeviceKeybdModule) == 0xf30, "DeviceKeybdModule size");

}  // namespace Keybd
}  // namespace Drv
}  // namespace XG
