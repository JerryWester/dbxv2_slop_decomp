#include "Afx/FrameworkWindows.h"
#include <dbt.h>
#include <shlobj.h>
#include <string>
#include <wchar.h>
#include "Afx/ProfileKey.h"
#include "Afx/ProfileStream.h"
#include "Afx/SystemSettings.h"
#include "Drv/Drv.h"
#include "GE/Device.h"

namespace XG {
namespace Drv {
extern ModuleInterface* g_modules[MODULE_COUNT];
}

namespace Afx {

// GUESS: the name.
std::wstring Utf8ToWide(const std::string& text) {
    int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0) - 1;
    std::wstring wide(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &wide[0], length);
    return wide;
}

// The window procedure of all windows.
LRESULT CALLBACK FrameworkWindows::windowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    IWindowHandler* handler = reinterpret_cast<IWindowHandler*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!handler) {
        switch (message) {
        case WM_CREATE:
        case WM_INITDIALOG:
            handler = static_cast<IWindowHandler*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
            if (handler) SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(handler));
            break;
        }
    }
    if (handler) return handler->OnMessage(window, message, wparam, lparam);
    return DefWindowProcW(window, message, wparam, lparam);
}

int FrameworkWindows::vf48() { return m_show_cursor || m_show_cursor2; }

void FrameworkWindows::vf07() {
    if (m_frame.index == m_frame.count - 1) {
        if (vf37()) {
            WaitForSingleObject(m_events[1], INFINITE);
        }
        FrameworkCore::vf07();
        if (vf37()) {
            SetEvent(m_events[2]);
            WaitForSingleObject(m_events[0], INFINITE);
        }
    }
}

void FrameworkWindows::vf41(int value) {
    m_unk100 = value;
    updateCursor();
}

void FrameworkWindows::vf44(int show) {
    if (m_show_cursor != show) {
        m_show_cursor = show;
        ShowCursor(m_show_cursor2 || m_show_cursor);
    }
}

void FrameworkWindows::vf45(int show) {
    if (m_show_cursor2 != show) {
        m_show_cursor2 = show;
        ShowCursor(m_show_cursor2 || m_show_cursor);
    }
}

int FrameworkWindows::vf52() { return m_active && !m_minimized; }
int FrameworkWindows::IsAppActive() { return m_app_active; }

void FrameworkWindows::vf47() {
    if (!IFramework::GetInstance()->IsAppActive() || m_keep_cursor) return;
    Drv::Mouse::Device* device =
        static_cast<Drv::Mouse::ModuleBase*>(Drv::g_modules[Drv::MODULE_MOUSE])->GetDevice(0);
    int mode = device ? device->cursor_mode : 0;
    if ((!(int)m_profile.GetImpl()->FindKey("XGUI/FreeMouse").GetInt() || mode == 1) &&
        !m_show_cursor && !m_show_cursor2 && vf52()) {
        POINT center;
        center.x = DoGetScreenInfo(0)->screen_width / 2;
        center.y = DoGetScreenInfo(0)->screen_height / 2;
        if (ClientToScreen(m_windows[0], &center)) {
            SetCursorPos(center.x, center.y);
        }
    }
}

void* FrameworkWindows::vf49() { return m_instance; }
void* FrameworkWindows::vf50() { return m_windows[0]; }

// Only the thread of the window may change the title.
void FrameworkWindows::vf51(const char* title) {
    if (GetWindowThreadProcessId(m_windows[0], nullptr) != GetCurrentThreadId()) return;
    SetWindowTextW(m_windows[0], Utf8ToWide(std::string(title)).c_str());
    m_profile.GetImpl()->FindKey("System/Windows/TitleName").SetString(title);
}

void FrameworkWindows::vf54(const wchar_t* message, const wchar_t* title) {
    if (message && !m_has_error_text) {
        m_has_error_text = 1;
        wcsncpy(m_error_text, message, 255);
        wcsncpy(m_error_title, title ? title : L"Fatal Error", 127);
    }
}

void FrameworkWindows::vf55(void* window) { m_external_window = static_cast<HWND>(window); }

void FrameworkWindows::vf56(void* unk0, void* unk1) {
    m_unk1970 = unk0;
    m_unk1978 = unk1;
}

void FrameworkWindows::vf40() {
    if (m_state > 4 || m_state == 1) {
        m_event.OnSaveProfile(m_profile);
        ProfileStream stream(m_profile);
        const IProfileKey& path = m_profile.GetImpl()->FindKey("System/Profile/Path");
        const IProfileKey& root = m_profile.GetImpl()->FindKey("System/Profile/RootDir");
        const char* filename = path.GetString();
        stream.Write(root.GetString(), filename);
    }
}

void FrameworkWindows::Release() {
    destroyWindows();
    SystemSettings::Restore();
    if (m_hook) {
        UnhookWindowsHookEx(m_hook);
        m_hook = nullptr;
    }
    if (m_mutex) {
        ReleaseMutex(m_mutex);
        CloseHandle(m_mutex);
        m_mutex = nullptr;
    }
    CoUninitialize();
    if (!(int)m_profile.GetImpl()->FindKey("System/Windows/SuppressErrorDialog").GetInt() &&
        !(int)m_profile.GetImpl()->FindKey("System/Windows/CommandLineMode").GetInt()) {
        int code = m_mode_arg;
        if (code != -0x10001 && code != -0x10000 && code != 0) {
            setErrorText(code);
            MessageBoxW(nullptr, m_error_text, m_error_title, MB_SYSTEMMODAL | MB_ICONERROR);
        }
    }
}

// Follows a change of the display; a full screen that cannot be set falls
// back to a window.
ErrorCode FrameworkWindows::ResetDevice() {
    DisplayDesc before = *GE::Engine::GetInstance()->GetDisplayDesc();
    DisplayDesc wanted = m_display;
    int changed = m_display_changed;
    ErrorCode error = FrameworkCore::ResetDevice();
    if (error && error != (ErrorCode)0xfffcfffd) {
        if (error != kErrorCode_NotFound) return error;
        applyWindowStyle(true);
        DisplayDesc desc = *GetDisplayDesc();
        desc.fullscreen = 0;
        SetDisplayDesc(desc);
    }
    if (changed) {
        if (!before.fullscreen && !wanted.fullscreen) {
            if (before.windows[0].width != wanted.windows[0].width || before.windows[0].height != wanted.windows[0].height) {
                resizeWindow(wanted.windows[0].width, wanted.windows[0].height);
            }
        } else if (before.fullscreen != wanted.fullscreen) {
            applyWindowStyle(false);
            if (!(int)m_profile.GetImpl()->FindKey("System/Windows/CommandLineMode").GetInt()) {
                ShowWindow(m_windows[0], SW_SHOW);
            }
        }
        if (wanted.fullscreen) {
            SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
        } else {
            SetThreadExecutionState(ES_CONTINUOUS);
        }
    }
    return kErrorCode_Success;
}

void FrameworkWindows::resizeWindow(int width, int height) {
    RECT rect;
    SetRect(&rect, 0, 0, width, height);
    AdjustWindowRect(&rect, GetWindowLongW(m_windows[0], GWL_STYLE), FALSE);
    SetWindowLongW(m_windows[0], GWL_STYLE, GetWindowLongW(m_windows[0], GWL_STYLE) | WS_VISIBLE);
    SetWindowPos(m_windows[0], HWND_NOTOPMOST, 0, 0, rect.right - rect.left,
                 rect.bottom - rect.top, SWP_NOMOVE);
}

void FrameworkWindows::savePlacement() {
    memset(&m_placement, 0, sizeof(m_placement));
    HWND window = m_windows[0];
    m_placement.length = sizeof(m_placement);
    GetWindowPlacement(window, &m_placement);
    m_style = GetWindowLongW(m_windows[0], GWL_STYLE);
    m_ex_style = GetWindowLongW(m_windows[0], GWL_EXSTYLE);
}

// Creates the directory when it is missing.
void FrameworkWindows::vf46(wchar_t* path) {
    path[0] = 0;
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, path);
    size_t length = wcslen(path);
    if (length && path[length - 1] != L'\\') {
        wcscpy(path + length, L"\\");
    }
    wcscat(path, L"BANDAI NAMCO Entertainment\\DB Xenoverse 2\\");
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {
        SHCreateDirectoryExW(nullptr, path, nullptr);
    }
}

// The profile key is 0 for a window, 1 for full screen and 2 for a window
// without a border that covers the screen.
DWORD FrameworkWindows::getWindowStyle() {
    DWORD style =
        m_profile.GetImpl()->FindKey("Graphics/Display/FullScreen").GetInt() != 1 ? WS_CAPTION : 0;
    style |= WS_SYSMENU | WS_MINIMIZEBOX;
    if ((int)m_profile.GetImpl()->FindKey("System/Windows/Resizable").GetInt()) {
        style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
    }
    if (m_profile.GetImpl()->FindKey("Graphics/Display/FullScreen").GetInt() == 2) {
        style = WS_POPUP;
    }
    return style;
}

void FrameworkWindows::applyWindowStyle(bool restore) {
    DWORD style = getWindowStyle();
    SetWindowLongW(m_windows[0], GWL_STYLE, style);
    RECT rect;
    SetRect(&rect, 0, 0, m_display.windows[0].width, m_display.windows[0].height);
    AdjustWindowRect(&rect, style, FALSE);
    if (m_profile.GetImpl()->FindKey("Graphics/Display/FullScreen").GetInt() == 2) {
        rect.right = GetSystemMetrics(SM_CXSCREEN);
        rect.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    if (m_profile.GetImpl()->FindKey("Graphics/Display/FullScreen").GetInt() != 1 || restore) {
        MONITORINFO info;
        info.rcWork.top = 0;
        info.rcWork.left = 0;
        if (!restore) {
            HMONITOR monitor = MonitorFromWindow(m_windows[0], MONITOR_DEFAULTTONEAREST);
            info.cbSize = sizeof(info);
            GetMonitorInfoW(monitor, &info);
        }
        SetWindowPos(m_windows[0], HWND_TOP, info.rcWork.left, info.rcWork.top,
                     rect.right - rect.left, rect.bottom - rect.top, SWP_FRAMECHANGED);
    }
    savePlacement();
}

void FrameworkWindows::destroyWindows() {
    if (!m_external_window) {
        for (unsigned int i = 0; i < (unsigned int)m_display.window_mode; ++i) {
            DestroyWindow(m_windows[i]);
        }
    }
    for (unsigned int i = 0; i < 2; ++i) {
        if (m_classes[i]) {
            UnregisterClassA((LPCSTR)(ULONG_PTR)m_classes[i], m_instance);
            m_classes[i] = 0;
        }
    }
}

void FrameworkWindows::updateCursor() {
    POINT point;
    GetCursorPos(&point);
    LRESULT hit = DefWindowProcW(m_windows[0], WM_NCHITTEST, 0, MAKELPARAM(point.x, point.y));
    HWND window = m_windows[0];
    LPARAM lparam = MAKELPARAM(hit, WM_MOUSEMOVE);
    if (!onSetCursor((WPARAM)window, lparam)) {
        DefWindowProcW(m_windows[0], WM_SETCURSOR, (WPARAM)window, lparam);
    }
}

LRESULT FrameworkWindows::onSetCursor(WPARAM, LPARAM lparam) {
    if (LOWORD(lparam) == HTCLIENT) {
        LPCWSTR name = MAKEINTRESOURCEW(32512);  // the arrow
        switch (m_unk100) {
            case 1: name = MAKEINTRESOURCEW(32646); break;  // all directions
            case 2: name = MAKEINTRESOURCEW(32644); break;  // west and east
            case 3: name = MAKEINTRESOURCEW(32645); break;  // north and south
            case 4: name = MAKEINTRESOURCEW(32642); break;  // northwest and southeast
            case 5: name = MAKEINTRESOURCEW(32643); break;  // northeast and southwest
        }
        SetCursor((HCURSOR)LoadImageW(nullptr, name, IMAGE_CURSOR, 0, 0,
                                      LR_DEFAULTSIZE | LR_SHARED));
        return 1;
    }
    return 0;
}

// Asks for a message whenever an input device comes or goes.
bool FrameworkWindows::registerDeviceNotification(HWND window) {
    const GUID hid = {0x4d1e55b2, 0xf16f, 0x11cf, {0x88, 0xcb, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};
    DEV_BROADCAST_DEVICEINTERFACE_W filter = {};
    filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    filter.dbcc_size = sizeof(filter);
    filter.dbcc_classguid = hid;
    return RegisterDeviceNotificationW(window, &filter, DEVICE_NOTIFY_WINDOW_HANDLE) != nullptr;
}

}  // namespace Afx
}  // namespace XG
