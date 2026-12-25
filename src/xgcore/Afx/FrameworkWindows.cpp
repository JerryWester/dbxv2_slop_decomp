#include "Afx/FrameworkWindows.h"
#include <dbt.h>
#include <dxgi.h>
#include <limits.h>
#include <shlobj.h>
#include <string>
#include <wchar.h>
#include "AE/EngineImpl.h"
#include "Afx/ProfileKey.h"
#include "Afx/ProfileStream.h"
#include "Afx/SystemSettings.h"
#include "Drv/Drv.h"
#include "GE/FrameImpl.h"

namespace XG {
namespace Drv {
extern ModuleInterface* g_modules[MODULE_COUNT];

namespace Mouse {
extern CursorMode s_cursor_mode;
}
}

namespace GE {
int GetOutputCount();  // sub_1800e8430, the monitors that DXGI knows. GUESS: the name
}

namespace Afx {

namespace {

const __int64 kIntMin = _I64_MIN;
const __int64 kIntMax = _I64_MAX;

inline Drv::Keybd::ModuleBase* keybd() {
    return static_cast<Drv::Keybd::ModuleBase*>(Drv::g_modules[Drv::MODULE_KEYBD]);
}
inline Drv::Mouse::ModuleBase* mouse() {
    return static_cast<Drv::Mouse::ModuleBase*>(Drv::g_modules[Drv::MODULE_MOUSE]);
}

// GUESS: the name. What Engine::GetContext returns on Windows.
struct EngineContextWindows : GE::EngineContext {
    IDXGISwapChain* swap_chain;  // 0x10
};

class ScopedLock {
public:
    explicit ScopedLock(CRITICAL_SECTION& cs) : m_cs(&cs) { EnterCriticalSection(m_cs); }
    ~ScopedLock() { LeaveCriticalSection(m_cs); }

private:
    CRITICAL_SECTION* m_cs;
};

// Messages that keep the thread in a loop of Windows while the button is held.
inline bool isFrameClick(const MSG& msg) {
    return msg.message == WM_NCLBUTTONDOWN || msg.message == WM_NCRBUTTONDOWN ||
           (msg.message == WM_SYSCOMMAND && msg.wParam == SC_MOVE);
}

// ShowCursor counts; this hides the cursor whatever the count is.
inline void hideCursor() {
    ShowCursor(FALSE);
    while (ShowCursor(FALSE) >= 0) {
    }
}

// The buttons a message is about: wparam has the ones that are down.
inline WPARAM getButtons(UINT message, WPARAM wparam) {
    switch (message) {
    case WM_LBUTTONUP: wparam |= MK_LBUTTON; break;
    case WM_RBUTTONUP: wparam |= MK_RBUTTON; break;
    case WM_MBUTTONUP: wparam |= MK_MBUTTON; break;
    }
    return wparam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON);
}

}  // namespace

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

// Handles the messages, then runs a frame.
void FrameworkWindows::vf06() {
    if (m_audio_devices < 0) {
        if (IXAudio2* audio = AE::getXAudio2()) audio->GetDeviceCount(reinterpret_cast<UINT32*>(&m_audio_devices));
    }
    if (!m_external_window) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                Exit(0);
                break;
            }
            if (!m_event.OnPreTranslateMessage(&msg)) {
                if (isFrameClick(msg)) {
                    keybd()->SetActive(false);
                    m_keep_cursor = 1;
                    SetTimer(m_windows[0], 1, 16, nullptr);
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                if (isFrameClick(msg)) {
                    keybd()->SetActive(true);
                    keybd()->JustActivated(true);
                    m_keep_cursor = 0;
                    KillTimer(m_windows[0], 1);
                }
            }
        }
    }
    int error = ResetDevice();
    if (error) Exit(error);
    if (vf37() && m_frame.index == m_frame.count - 1) {
        SetEvent(m_events[1]);
    }
    FrameworkCore::vf06();
    if (vf37() && m_frame.index == m_frame.count - 1) {
        WaitForSingleObject(m_events[2], INFINITE);
    }
    m_stamps[12].Push();
    m_event.OnPostUpdate();
    const DisplayState* state = IFramework::GetInstance()->GetDisplayState();
    const int x = state->x;
    const int y = state->y;
    const int width = state->width;
    const int height = state->height;
    m_device.Begin(0xffffffff);
    m_device.SetViewport(x, y, width, height, 0.0f, 1.0f);
    m_device.End();
    {
        ScopedLock lock(m_cs);
        if (m_restore) {
            DisplayDesc desc = *GetDisplayDesc();
            desc.fullscreen = 1;
            SetDisplayDesc(desc);
            m_minimized = false;
            m_restore = false;
            m_unk1d8e = true;
            m_key_hook.SetFullscreen(1);
            ShowWindow(m_windows[0], SW_RESTORE);
        }
    }
    m_stamps[13].Push();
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
    if (m_key_hook.hook) {
        UnhookWindowsHookEx(m_key_hook.hook);
        m_key_hook.hook = nullptr;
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

void FrameworkWindows::setErrorText(int code) {
    wchar_t text[256];
    switch (code) {
    case -0x30000: wcscpy(text, L"Out of video memory."); break;
    case -0x30001: wcscpy(text, L"Failed creating the Direct3D device."); break;
    case -0x30002: wcscpy(text, L"Failed resetting the Direct3D device."); break;
    case -0x30004: wcscpy(text, L"An error occurred in the Direct3D device."); break;
    case -0x30005: wcscpy(text, L"Shader model 5.0 or higher graphics card is required."); break;
    case -0x30006: wcscpy(text, L"DirectX 11.0 support is required."); break;
    case -0x30007:
        wcscpy(text, L"Only fallback graphics driver \"Microsoft Basic Render Driver\" found. "
                     L"Please install dedicated driver for your graphics card.");
        break;
    case -7: wcscpy(text, L"Can not open file."); break;
    default: swprintf(text, 256, L"An unhandled error occurred. (0x%08x)", code); break;
    case kErrorCode_Failed: wcscpy(text, L"Out of memory."); break;
    }
    vf54(text, nullptr);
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

// Creates the main window, unless the game was given one, and one more for each
// further display.
ErrorCode FrameworkWindows::createWindows() {
    m_instance = GetModuleHandleW(nullptr);
    if (!m_instance) return kErrorCode_InvalidArg;
    m_monitors = GE::GetOutputCount();
    int icon = (int)m_profile.GetImpl()->FindKey("System/Windows/AppIconID").GetInt();
    std::wstring class_name =
        Utf8ToWide(std::string(m_profile.GetImpl()->FindKey("System/Windows/ClassName").GetString()));
    std::wstring title = Utf8ToWide(std::string(m_profile.GetImpl()->FindKey("System/Windows/TitleName").GetString()));

    {
        WNDCLASSEXW window_class = {sizeof(window_class)};
        window_class.lpfnWndProc = windowProc;
        window_class.cbClsExtra = 0;
        window_class.cbWndExtra = 0;
        window_class.hInstance = m_instance;
        if (icon >= 0) window_class.hIcon = LoadIconW(m_instance, MAKEINTRESOURCEW(icon));
        window_class.hIconSm = nullptr;
        window_class.hCursor = (HCURSOR)LoadImageW(nullptr, MAKEINTRESOURCEW(32512), IMAGE_CURSOR, 0, 0,
                                                 LR_DEFAULTSIZE | LR_SHARED);
        window_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        window_class.lpszMenuName = nullptr;
        window_class.lpszClassName = class_name.c_str();
        m_classes[0] = RegisterClassExW(&window_class);
        if (!m_classes[0]) return kErrorCode_InvalidArg;
    }

    DWORD style = getWindowStyle();
    if (!m_external_window) {
        RECT rect;
        SetRect(&rect, 0, 0, m_display.windows[0].width, m_display.windows[0].height);
        AdjustWindowRect(&rect, style, FALSE);
        IWindowHandler* handler = this;
        const int y = (int)m_profile.GetImpl()->FindKey("System/Windows/WindowPosY").GetInt();
        const int x = (int)m_profile.GetImpl()->FindKey("System/Windows/WindowPosX").GetInt();
        m_windows[0] = CreateWindowExW(WS_EX_ACCEPTFILES, class_name.c_str(), title.c_str(), 0, x, y, 0, 0, nullptr,
                                       nullptr, m_instance, handler);
        if (!m_windows[0]) return kErrorCode_InvalidArg;
        if (!registerDeviceNotification(m_windows[0])) return kErrorCode_InvalidArg;
        SetWindowPos(m_windows[0], nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        savePlacement();
        applyWindowStyle(true);
    } else {
        m_windows[0] = m_external_window;
    }

    if ((unsigned int)m_display.window_mode > 1) {
        WNDCLASSEXW window_class = {sizeof(window_class)};
        window_class.style = CS_CLASSDC;
        window_class.lpfnWndProc = windowProc;
        window_class.hInstance = GetModuleHandleW(nullptr);
        window_class.hCursor = (HCURSOR)LoadImageW(nullptr, MAKEINTRESOURCEW(32512), IMAGE_CURSOR, 0, 0,
                                                LR_DEFAULTSIZE | LR_SHARED);
        window_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        window_class.lpszClassName = L"XG Subscreen";
        m_classes[1] = RegisterClassExW(&window_class);
        if (!m_classes[1]) return kErrorCode_InvalidArg;
        for (unsigned int i = 1; i < (unsigned int)m_display.window_mode; ++i) {
            RECT rect;
            SetRect(&rect, 0, 0, m_display.windows[i].width, m_display.windows[i].height);
            AdjustWindowRect(&rect, style, FALSE);
            m_windows[i] = CreateWindowExW(WS_EX_ACCEPTFILES, L"XG Subscreen", title.c_str(), style, 0, 0,
                                           rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr,
                                           m_instance, &m_sub_windows[i]);
            if (!m_windows[i]) return kErrorCode_InvalidArg;
            if (!m_display.fullscreen) {
                // To the right of the one before.
                RECT previous;
                GetWindowRect(m_windows[i - 1], &previous);
                SetWindowPos(m_windows[i], HWND_NOTOPMOST, previous.right, previous.top, 0, 0, SWP_NOSIZE);
            }
        }
    }
    if (!(int)m_profile.GetImpl()->FindKey("System/Windows/CommandLineMode").GetInt()) {
        ShowWindow(m_windows[0], SW_SHOW);
        for (unsigned int i = 1; i < (unsigned int)m_display.window_mode; ++i) {
            ShowWindow(m_windows[i], SW_SHOWNOACTIVATE);
        }
    }
    return kErrorCode_Success;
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

void FrameworkWindows::vf62() {
    FrameworkCore::vf62();
    m_profile.GetImpl()->CreateKey("System/Windows/ClassName").SetString("dummy");
    m_profile.GetImpl()->CreateKey("System/Windows/TitleName").SetString("");
    m_profile.GetImpl()->CreateIntKey("System/Windows/WindowPosX", kIntMin, kIntMax).SetInt(CW_USEDEFAULT);
    m_profile.GetImpl()->CreateIntKey("System/Windows/WindowPosY", kIntMin, kIntMax).SetInt(CW_USEDEFAULT);
    m_profile.GetImpl()->CreateIntKey("System/Windows/AppIconID", kIntMin, kIntMax).SetInt(101);
    m_profile.GetImpl()->CreateIntKey("System/Windows/SingleInstance", kIntMin, kIntMax).SetInt(1);
    m_profile.GetImpl()->CreateIntKey("System/Windows/ExecutablePath", kIntMin, kIntMax).SetInt(1);
    m_profile.GetImpl()->CreateIntKey("System/Windows/Resizable", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Windows/IgnoreClose", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Windows/CommandLineMode", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Windows/SuppressErrorDialog", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Windows/MaxScreenWidth", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Windows/MaxScreenHeight", 0, kIntMax).SetInt(0);

    DWORD_PTR process_mask = 0;
    DWORD_PTR system_mask = 0;
    GetProcessAffinityMask(GetCurrentProcess(), &process_mask, &system_mask);
    int processors = 0;
    for (DWORD_PTR mask = process_mask; mask; mask &= mask - 1) ++processors;
    if (processors > 16) processors = 16;
    m_profile.GetImpl()->CreateIntKey("System/Job/ConcurrencyLevel", 1, processors).SetInt(processors);
    const __int64 affinity = process_mask;
    m_profile.GetImpl()->CreateIntKey("System/Job/AffinityMask", 0, affinity).SetInt(affinity);
    {
        IProfileKey& key = m_profile.GetImpl()->FindKey("System/Profile/RootDir");
        key.SetItem("None", "");
        {
            std::string directory;
            ProfileStream::GetBootDir(directory);
            key.SetItem("Boot", directory.c_str());
        }
        {
            std::string directory;
            ProfileStream::GetCurrentDir(directory);
            key.SetItem("Current", directory.c_str());
        }
        {
            std::string directory;
            ProfileStream::GetAppLocalDir(directory);
            key.SetItem("AppLocal", directory.c_str());
        }
        key.SetString("None");
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/Windows/DisableWindowsKey");
        key.SetItem("None", (__int64)0);
        key.SetItem("Always", (__int64)1);
        key.SetItem("FullScreenOnly", (__int64)2);
        key.SetString("None");
    }
    m_profile.GetImpl()->CreateIntKey("Graphics/Adapter", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/DeviceType", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->FindKey("Graphics/Display/Width").SetInt(800);
    m_profile.GetImpl()->FindKey("Graphics/Display/Height").SetInt(600);
    m_profile.GetImpl()->FindKey("Graphics/FullScreen").SetInt(0);
    m_profile.GetImpl()->FindKey("Graphics/Display/FullScreen").SetInt(0);
}

LRESULT FrameworkWindows::OnMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    const Drv::Mouse::CursorMode cursor_mode = Drv::Mouse::s_cursor_mode;
    if (!m_keep_cursor) {
        Drv::HookWindowMessage(window, message, wparam, lparam);
        m_event.OnWindowMessage(window, message, wparam, lparam);
    }
    switch (message) {
    case WM_CREATE: return DefWindowProcW(window, message, wparam, lparam);
    case WM_DISPLAYCHANGE:
        if (m_display.fullscreen == 1) {
            int monitors = GE::GetOutputCount();
            const unsigned int width = m_display.windows[0].width;
            if (m_width == width && m_height == m_display.windows[0].height && !m_unk1d8e &&
                !m_minimized && monitors == 1 && m_monitors == monitors) {
                m_unk1d8d = true;
            }
            m_width = width;
            m_height = m_display.windows[0].height;
            m_unk1d8e = false;
        }
        break;
    case WM_SETCURSOR:
        if (onSetCursor(wparam, lparam)) return 1;
        break;
    case WM_PAINT:
        if (m_sizing) {
            IDXGISwapChain* swap_chain =
                static_cast<EngineContextWindows*>(GE::Engine::GetInstance()->GetContext())->swap_chain;
            if (swap_chain) swap_chain->Present(0, 0);
        }
        break;
    case WM_ACTIVATE:
        if (wparam <= WA_ACTIVE && m_minimized && !m_display.fullscreen) {
            DisplayDesc desc = *GetDisplayDesc();
            desc.fullscreen = 1;
            SetDisplayDesc(desc);
            m_minimized = false;
            m_unk1d8e = true;
            m_key_hook.SetFullscreen(1);
        }
        m_unk1d8d = false;
        switch (LOWORD(wparam)) {
        case WA_ACTIVE:
            if (cursor_mode == Drv::Mouse::CURSOR_HIDDEN) hideCursor();
            // fall through
        case WA_CLICKACTIVE:
            if (!HIWORD(wparam)) {
                keybd()->JustActivated(true);
                m_app_active = 1;
                keybd()->ResetInput();
                mouse()->ResetInput();
                if (cursor_mode == Drv::Mouse::CURSOR_HIDDEN) hideCursor();
                m_active = 1;
            }
            return 0;
        case WA_INACTIVE:
            if (m_display.fullscreen == 1) {
                DisplayDesc desc = *GetDisplayDesc();
                desc.fullscreen = 0;
                SetDisplayDesc(desc);
                ShowWindow(window, SW_MINIMIZE);
                m_minimized = true;
            }
            keybd()->SetActive(false);
            m_app_active = 0;
            if (cursor_mode == Drv::Mouse::CURSOR_HIDDEN) hideCursor();
            keybd()->ResetInput();
            mouse()->ResetInput();
            m_active = 0;
            break;
        }
        break;
    case WM_SETFOCUS:
    case WM_ACTIVATEAPP:
        if (!m_iconic) {
            m_app_active = 1;
            m_key_hook.SetFullscreen(m_display.fullscreen != 0);
            m_key_hook.SetEnabled(1);
            keybd()->SetActive(true);
            SystemSettings::SetGameMode(1);
        }
        break;
    case WM_KILLFOCUS:
        m_app_active = 0;
        m_key_hook.SetEnabled(0);
        keybd()->SetActive(false);
        SystemSettings::SetGameMode(0);
        break;
    case WM_SIZE:
        switch (wparam) {
        case SIZE_MINIMIZED: m_iconic = 1; break;
        case SIZE_RESTORED:
        case SIZE_MAXIMIZED:
            m_iconic = 0;
            if (!m_sizing) {
                const unsigned int width = LOWORD(lparam);
                const unsigned int height = HIWORD(lparam);
                DisplayDesc desc = *GetDisplayDesc();
                if ((width != desc.windows[0].width || height != desc.windows[0].height) && !desc.fullscreen &&
                    (int)m_profile.GetImpl()->FindKey("System/Windows/Resizable").GetInt()) {
                    desc.windows[0].width = width;
                    desc.windows[0].height = height;
                    SetDisplayDesc(desc);
                }
            }
            break;
        }
        break;
    case WM_GETMINMAXINFO: {
        int width = (int)m_profile.GetImpl()->FindKey("System/Windows/MaxScreenWidth").GetInt();
        int height = (int)m_profile.GetImpl()->FindKey("System/Windows/MaxScreenHeight").GetInt();
        if (!width || !height) {
            width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
            height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        }
        RECT rect = {0, 0, 0, 0};
        AdjustWindowRect(&rect, GetWindowLongW(window, GWL_STYLE), FALSE);
        width += rect.right - rect.left;
        height += rect.bottom - rect.top;
        POINT size;
        size.x = width;
        size.y = height;
        reinterpret_cast<MINMAXINFO*>(lparam)->ptMaxTrackSize = size;
        break;
    }
    case WM_SETTINGCHANGE: SystemSettings::Refresh(); break;
    case WM_CLOSE:
        if ((int)m_profile.GetImpl()->FindKey("System/Windows/IgnoreClose").GetInt()) return 0;
        break;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SYSKEYDOWN:
        switch (wparam) {
        case VK_RETURN:
            // Alt was down and the key was not.
            if ((unsigned int)m_display.window_mode <= 1 && (lparam & 0x60000000) == 0x20000000) {
                DisplayDesc desc = *GetDisplayDesc();
                desc.fullscreen = !desc.fullscreen;
                m_key_hook.SetFullscreen(desc.fullscreen != 0);
                m_key_hook.SetEnabled(1);
                SetDisplayDesc(desc);
                IFramework* framework = IFramework::GetInstance();
                framework->DoGetProfile()->GetImpl()->FindKey("Graphics/Display/FullScreen").SetInt(desc.fullscreen);
                framework->vf40();
            }
            return 0;
        case VK_MENU: return 0;
        case VK_F10: return 0;
        }
        break;
    case WM_SYSCHAR:
        if (wparam == VK_SPACE) return 0;
        break;
    case WM_SYSCOMMAND:
        switch (wparam & 0xfff0) {
        case SC_SCREENSAVE: return 0;
        case SC_MONITORPOWER: return 0;
        }
        break;
    case WM_TIMER:
        if (m_keep_cursor) {
            flipStamps();
            pushStamp(0);
            pushStamp(2);
            vf06();
            GE::Engine::GetInstance()->vf06()->vf03();
            pushStamp(3);
            vf08();
            pushStamp(1);
        }
        break;
    case WM_ENTERSIZEMOVE:
        if (!m_sizing) {
            m_sizing = 1;
            GetClientRect(window, &m_sizing_rect);
        }
        break;
    case WM_EXITSIZEMOVE:
        if (m_sizing) {
            m_sizing = 0;
            if (!m_iconic) {
                RECT rect;
                GetClientRect(window, &rect);
                if (!EqualRect(&m_sizing_rect, &rect)) {
                    DisplayDesc desc = *GetDisplayDesc();
                    if (!desc.fullscreen) {
                        desc.windows[0].width = rect.right;
                        desc.windows[0].height = rect.bottom;
                        SetDisplayDesc(desc);
                    }
                }
            }
        }
        break;
    case WM_DEVICECHANGE: {
        if (wparam == DBT_DEVNODES_CHANGED) {
            int monitors = GE::GetOutputCount();
            if (m_display.fullscreen == 1 && (monitors != m_monitors || (m_unk1d8d && m_monitors == 1))) {
                ScopedLock lock(m_cs);
                ShowWindow(window, SW_MINIMIZE);
                m_restore = true;
                DisplayDesc desc = *GetDisplayDesc();
                desc.fullscreen = 0;
                SetDisplayDesc(desc);
            }
            m_unk1d8d = false;
            m_monitors = monitors;
        } else if ((wparam == DBT_DEVICEARRIVAL || wparam == DBT_DEVICEREMOVECOMPLETE) &&
                   reinterpret_cast<DEV_BROADCAST_HDR*>(lparam)->dbch_devicetype == DBT_DEVTYP_DEVICEINTERFACE) {
            Sleep(500);
            m_event.OnChangeInputDevice(wparam == DBT_DEVICEREMOVECOMPLETE);
        }
        UINT32 audio_devices = 0;
        if (IXAudio2* audio = AE::getXAudio2()) audio->GetDeviceCount(&audio_devices);
        if (audio_devices != (UINT32)m_audio_devices) {
            if (AE::s_engine) AE::s_engine->ResetDevice();
            m_audio_devices = audio_devices;
        }
        return 1;
    }
    case WM_CAPTURECHANGED:
        if (m_sizing) PostMessageW(window, WM_EXITSIZEMOVE, 0, 0);
        break;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MOUSEWHEEL: {
        // Captured from the first button that goes down to the last one that goes up.
        const WPARAM buttons = getButtons(message, wparam);
        switch (message) {
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            if (!m_buttons) SetCapture(window);
            m_buttons |= buttons;
            break;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            m_buttons &= ~buttons;
            if (!m_buttons) ReleaseCapture();
            break;
        }
        break;
    }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT SubWindow::OnMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    Drv::HookWindowMessage(window, message, wparam, lparam);
    switch (message) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_MOUSEWHEEL: {
        // Captured from the first button that goes down to the last one that goes up.
        const WPARAM buttons = getButtons(message, wparam);
        switch (message) {
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            if (!m_buttons) SetCapture(window);
            m_buttons |= buttons;
            break;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            m_buttons &= ~buttons;
            if (!m_buttons) ReleaseCapture();
            break;
        }
        break;
    }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

}  // namespace Afx
}  // namespace XG
