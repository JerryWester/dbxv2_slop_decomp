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
    __int64 m_unk19b8[4][2];      // window handlers of the further windows
    WINDOWPLACEMENT m_placement;  // 0x19f8
    LONG m_style;                 // 0x1a24
    LONG m_ex_style;              // 0x1a28
    int m_unk1a2c[3];
    int m_active;                 // 0x1a38
    int m_app_active;             // 0x1a3c
    unsigned char m_unk1a40[0x18];
    __int64 m_unk1a58;            // start of an object with the table 0x180355830
    HHOOK m_hook;                 // 0x1a60
    __int64 m_unk1a68[2];
    int m_has_error_text;         // 0x1a78
    wchar_t m_error_text[256];    // 0x1a7c
    wchar_t m_error_title[128];   // 0x1c7c
    int m_show_cursor;            // 0x1d7c
    int m_show_cursor2;           // 0x1d80
    int m_keep_cursor;            // 0x1d84
    int m_unk1d88;
    bool m_minimized;             // 0x1d8c GUESS: only read as "not audible"
    __int64 m_unk1d90[2];
    CRITICAL_SECTION m_cs;        // 0x1da0
    int m_unk1dc8;
};

static_assert(sizeof(FrameworkWindows) == 0x1dd0, "FrameworkWindows size");

}  // namespace Afx
}  // namespace XG
