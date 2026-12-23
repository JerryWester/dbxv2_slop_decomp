#include "Drv/Keybd/KeybdModule.h"
#include <string.h>

namespace XG {
namespace Drv {

extern HWND g_window_handles[];

namespace Keybd {

extern const Event s_no_event;
extern const ModifierKey s_no_modifier;

const Event& KeybdModule::GetEvent(unsigned int, int) { return s_no_event; }
const ModifierKey& KeybdModule::GetModifier() { return s_no_modifier; }
std::string KeybdModule::GetKeyLabel(unsigned int, int, int) { return "ErrorUndefined"; }
void KeybdModule::JustActivated(bool activated) { m_just_activated = activated; }
void KeybdModule::SetActive(bool active) { m_app_active = active; }

EventQueue::EventQueue() {
    current = &buffers[0];
    next = &buffers[1];
    buffers[0].reserve(8);
    buffers[1].reserve(8);
}

EventQueue::~EventQueue() {}

inline void EventQueue::Swap() {
    std::vector<Event>* last = current;
    current = next;
    next = last;
    next->clear();
}

DeviceKeybdModule::DeviceKeybdModule() : m_index(0), m_timers{0}, m_repeated{0} {
    memset(&m_modifier, 0, sizeof(m_modifier));
}

DeviceKeybdModule::~DeviceKeybdModule() {}

ErrorCode DeviceKeybdModule::vf01(int) {
    memset(m_keys, 0, sizeof(m_keys));
    m_status = ModuleStatus(1);
    m_device_num = 0;
    for (unsigned int i = 0; i < MAX_DEVICES; ++i) {
        HWND hwnd = g_window_handles[i];
        if (hwnd) {
            m_windows[hwnd] = &m_queues[i];
            ++m_device_num;
        }
    }
    return kErrorCode_Success;
}

void DeviceKeybdModule::ResetInput() {
    for (int i = 0; i < MAX_DEVICES; ++i) {
        EventQueue& queue = m_queues[i];
        queue.current->clear();
        queue.next->clear();
    }
    memset(&m_modifier, 0, sizeof(m_modifier));
    memset(m_keys, 0, sizeof(m_keys));
}

void DeviceKeybdModule::vf02() {
    m_windows.clear();
    m_status = ModuleStatus();
    m_device_num = 0;
}

ErrorCode DeviceKeybdModule::vf03(float seconds) {
    for (unsigned int i = 0; i < KEY_COUNT; ++i) {
        unsigned int vk = GetVirtualFromScan(i);
        if (!vk) continue;
        const unsigned char& last = m_keys[m_index][i];
        unsigned char& now = m_keys[next()][i];
        now = (::GetKeyState(vk) & 0x8000) ? 1 : 0;
        m_repeated[i] = 0;
        const float& last_timer = m_timers[m_index][i];
        float& timer = m_timers[next()][i];
        timer = last_timer;
        if (last != now) {
            timer = -0.5f;
            if (now) m_repeated[i] = 1;
        }
        if (now) {
            timer += seconds;
            if (timer >= 0.0f && last_timer < 0.0f) {
                m_repeated[i] = 1;
                timer = -0.125f;
            }
        }
    }

    const unsigned char* keys = m_keys[next()];
    m_modifier.control = 0;
    m_modifier.shift = 0;
    m_modifier.alt = 0;
    if (keys[0x1d]) m_modifier.control |= 0x80;
    if (keys[0x9d]) m_modifier.control |= 1;
    if (keys[0x2a]) m_modifier.shift |= 0x80;
    if (keys[0x36]) m_modifier.shift |= 1;
    if (keys[0x38]) m_modifier.alt |= 0x80;
    if (keys[0xb8]) m_modifier.alt |= 1;

    for (int i = 0; i < MAX_DEVICES; ++i) m_queues[i].Swap();
    m_index = next();
    return kErrorCode_Success;
}

int DeviceKeybdModule::GetEventNum(unsigned int device) {
    if (device >= MAX_DEVICES) return 0;
    return (int)m_queues[device].current->size();
}

const Event& DeviceKeybdModule::GetEvent(unsigned int device, int index) {
    if (device >= MAX_DEVICES || index >= GetEventNum(device)) return s_no_event;
    return (*m_queues[device].current)[index];
}

int DeviceKeybdModule::GetKeyState(int key) { return m_keys[m_index][key] ? 1 : 0; }

int DeviceKeybdModule::IsKeyDown(int key) {
    return m_keys[m_index][key] && !m_keys[next()][key];
}

int DeviceKeybdModule::IsKeyDownRepeat(int key) { return m_repeated[key]; }

int DeviceKeybdModule::IsKeyUp(int key) {
    return !m_keys[m_index][key] && m_keys[next()][key];
}

const ModifierKey& DeviceKeybdModule::GetModifier() { return m_modifier; }

LRESULT DeviceKeybdModule::HookWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg >= WM_KEYFIRST && msg <= WM_KEYLAST) {
        EventQueue* queue = m_windows.find(hwnd)->second;
        switch (msg) {
            case WM_KEYDOWN:
            case WM_KEYUP:
            case WM_SYSKEYDOWN:
            case WM_SYSKEYUP: {
                int key = (int)wp;
                // The enter key of the number pad.
                if (key == VK_RETURN && (HIWORD(lp) & KF_EXTENDED)) key = VK_SEPARATOR;
                Event event;
                event.type = msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN ? EVENT_KEY_DOWN : EVENT_KEY_UP;
                event.virtual_key = key;
                queue->next->push_back(event);
                break;
            }
            case WM_CHAR:
            case WM_SYSCHAR: {
                Event event;
                event.type = EVENT_CHAR;
                event.character = (unsigned int)wp;
                queue->next->push_back(event);
                break;
            }
        }
    }
    return 0;
}

unsigned int DeviceKeybdModule::GetScanFromVirtual(unsigned int vk) {
    unsigned int scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    switch (vk) {
        case VK_LBUTTON: return 0xee;
        case VK_RBUTTON: return 0xef;
        case VK_MBUTTON: return 0xf0;
        case VK_XBUTTON1: return 0xf1;
        case VK_XBUTTON2: return 0xf2;
        case VK_LCONTROL: return 0x1d;
        case VK_LSHIFT: return 0x2a;
        case VK_LMENU: return 0x38;
        case VK_LWIN: return 0xdb;
        case VK_RCONTROL: return 0x9d;
        case VK_RSHIFT: return 0x36;
        case VK_RMENU: return 0xb8;
        case VK_RWIN: return 0xdc;
        case VK_NUMPAD0: return 0x52;
        case VK_INSERT: return 0xd2;
        case VK_NUMPAD1: return 0x4f;
        case VK_END: return 0xcf;
        case VK_NUMPAD2: return 0x50;
        case VK_DOWN: return 0xd0;
        case VK_NUMPAD3: return 0x51;
        case VK_NEXT: return 0xd1;
        case VK_NUMPAD4: return 0x4b;
        case VK_LEFT: return 0xcb;
        case VK_NUMPAD6: return 0x4d;
        case VK_RIGHT: return 0xcd;
        case VK_NUMPAD7: return 0x47;
        case VK_HOME: return 0xc7;
        case VK_NUMPAD8: return 0x48;
        case VK_UP: return 0xc8;
        case VK_NUMPAD9: return 0x49;
        case VK_PRIOR: return 0xc9;
        case VK_DIVIDE: return 0xb5;
        case VK_DELETE: return 0xd3;
        case VK_NUMPAD5: return 0x4c;
        case VK_OEM_102: return 0x56;
        case VK_SHIFT:
        case VK_CONTROL:
        case VK_MENU:
        case VK_PAUSE:
        case VK_CAPITAL:
        case VK_SNAPSHOT:
        case VK_APPS:
        case VK_NUMLOCK:
        case VK_SCROLL: return 0;
    }
    return scan;
}

unsigned int DeviceKeybdModule::GetVirtualFromScan(unsigned int scan) {
    unsigned int vk = MapVirtualKeyW(scan, MAPVK_VSC_TO_VK);
    switch (scan) {
        case 0xee: return VK_LBUTTON;
        case 0xef: return VK_RBUTTON;
        case 0xf0: return VK_MBUTTON;
        case 0xf1: return VK_XBUTTON1;
        case 0xf2: return VK_XBUTTON2;
        case 0x1d: return VK_LCONTROL;
        case 0x2a: return VK_LSHIFT;
        case 0x38: return VK_LMENU;
        case 0xdb: return VK_LWIN;
        case 0x9d: return VK_RCONTROL;
        case 0x36: return VK_RSHIFT;
        case 0xb8: return VK_RMENU;
        case 0xdc: return VK_RWIN;
        case 0x45:
        case 0x46:
        case 0x54:
        case 0xb7:
        case 0xc5:
        case 0xdd: return 0;
        case 0x52: return VK_NUMPAD0;
        case 0xd2: return VK_INSERT;
        case 0x4f: return VK_NUMPAD1;
        case 0xcf: return VK_END;
        case 0x50: return VK_NUMPAD2;
        case 0xd0: return VK_DOWN;
        case 0x51: return VK_NUMPAD3;
        case 0xd1: return VK_NEXT;
        case 0x4b: return VK_NUMPAD4;
        case 0xcb: return VK_LEFT;
        case 0x4d: return VK_NUMPAD6;
        case 0xcd: return VK_RIGHT;
        case 0x47: return VK_NUMPAD7;
        case 0xc7: return VK_HOME;
        case 0x48: return VK_NUMPAD8;
        case 0xc8: return VK_UP;
        case 0x49: return VK_NUMPAD9;
        case 0xc9: return VK_PRIOR;
        case 0xb5: return VK_DIVIDE;
        case 0xd3: return VK_DELETE;
        case 0x4c: return VK_NUMPAD5;
        case 0x3a: return VK_CAPITAL;
        case 0x56: return VK_OEM_102;
    }
    return vk;
}

}  // namespace Keybd
}  // namespace Drv
}  // namespace XG
