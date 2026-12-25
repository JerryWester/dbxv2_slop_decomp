#pragma once
// The application framework on Windows: windows, cursor, profile file.
// GUESS: the class names and all member names.
#include "Afx/FrameworkCore.h"

namespace XG {
namespace Afx {

// Receives the messages of a window. Table 0x180340f60.
class IWindowHandler {
public:
    virtual ~IWindowHandler() {}
    virtual LRESULT OnMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) = 0;
};

// One of the further windows. Table 0x180355820.
class SubWindow : public IWindowHandler {
public:
    virtual LRESULT OnMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    WPARAM m_buttons;  // 0x08 MK_LBUTTON, MK_RBUTTON and MK_MBUTTON while the mouse is captured
};

// Keeps the Windows key from leaving the game (System/Windows/DisableWindowsKey).
// Table 0x180355830.
struct WindowsKeyHook {
    void Update();  // 0x1800ceba0

    void SetEnabled(int value) {
        enabled = value;
        Update();
    }
    void SetFullscreen(int value) {
        fullscreen = value;
        Update();
    }

    void* table;     // 0x00
    HHOOK hook;      // 0x08
    int mode;        // 0x10 GUESS
    int enabled;     // 0x14
    int fullscreen;  // 0x18
};

// Tables 0x1803553c8 and, for IWindowHandler, 0x180355710.
class FrameworkWindows : public FrameworkCore, public IWindowHandler {
public:
    virtual ~FrameworkWindows();
    virtual void vf06();
    virtual void vf07();
    virtual void vf40();
    virtual void vf41(int value);
    virtual void vf44(int show);
    virtual void vf45(int show);
    virtual void vf46(wchar_t* path);
    virtual void vf47();
    virtual int vf48();
    virtual void* vf49();
    virtual void* vf50();
    virtual void vf51(const char* title);
    virtual int vf52();
    virtual int IsAppActive();
    virtual void vf54(const wchar_t* message, const wchar_t* title);
    virtual void vf55(void* window);
    virtual void vf56(void* unk0, void* unk1);
    virtual void vf57();
    virtual void vf62();
    virtual void vf63();
    virtual ErrorCode Create();
    virtual void Release();
    virtual ErrorCode ResetDevice();
    virtual LRESULT OnMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

protected:
    void setErrorText(int code);  // 0x1800cbfa0
    void resizeWindow(int width, int height);
    ErrorCode createWindows();
    void savePlacement();
    DWORD getWindowStyle();
    void applyWindowStyle(bool restore);
    void destroyWindows();
    void updateCursor();
    LRESULT onSetCursor(WPARAM wparam, LPARAM lparam);
    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    static bool registerDeviceNotification(HWND window);

    HWND m_external_window;       // 0x1968
    void* m_unk1970;
    void* m_unk1978;
    HINSTANCE m_instance;         // 0x1980
    HANDLE m_mutex;               // 0x1988 held while only one instance may run
    HWND m_windows[4];            // 0x1990
    ATOM m_classes[2];            // 0x19b0
    SubWindow m_sub_windows[4];   // 0x19b8 the first one is not used
    WINDOWPLACEMENT m_placement;  // 0x19f8
    LONG m_style;                 // 0x1a24
    LONG m_ex_style;              // 0x1a28
    int m_unk1a2c;
    WPARAM m_buttons;             // 0x1a30 like SubWindow::m_buttons
    int m_active;                 // 0x1a38
    int m_app_active;             // 0x1a3c
    int m_iconic;                 // 0x1a40 from WM_SIZE
    int m_sizing;                 // 0x1a44 while the user moves or sizes the window
    RECT m_sizing_rect;           // 0x1a48 before that
    WindowsKeyHook m_key_hook;    // 0x1a58
    int m_has_error_text;         // 0x1a78
    wchar_t m_error_text[256];    // 0x1a7c
    wchar_t m_error_title[128];   // 0x1c7c
    int m_show_cursor;            // 0x1d7c
    int m_show_cursor2;           // 0x1d80
    int m_keep_cursor;            // 0x1d84 while a click on the frame is handled; a timer runs the game
    int m_audio_devices;          // 0x1d88 how many there are, negative: not counted yet
    bool m_minimized;             // 0x1d8c a full screen that lost the focus
    bool m_unk1d8d;               // 0x1d8d the display changed although nothing here did it
    bool m_unk1d8e;               // 0x1d8e the change of the display is our own
    unsigned int m_width;         // 0x1d90 of the display at the last change
    unsigned int m_height;        // 0x1d94
    bool m_restore;               // 0x1d98 a monitor came or went: back to full screen
    CRITICAL_SECTION m_cs;        // 0x1da0
    int m_monitors;               // 0x1dc8
};

static_assert(sizeof(FrameworkWindows) == 0x1dd0, "FrameworkWindows size");

}  // namespace Afx
}  // namespace XG
