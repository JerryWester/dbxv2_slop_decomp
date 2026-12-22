#pragma once
// The part of the application framework that does not depend on the platform.
// GUESS: the class name and all member names.
#include <windows.h>
#ifndef XG_GE_CMDUNIT_EXPORT_NAMES
#define XG_GE_CMDUNIT_EXPORT_NAMES
#endif
#include "Afx/AppEvent.h"
#include "Afx/IFramework.h"
#include "Afx/Profile.h"
#include "GE/Device.h"

namespace XG {
namespace Afx {

// Time stamps of one point of the frame, for this frame and the last.
struct FrameStamps {
    int index;                    // 0x00
    int count[2];                 // 0x04
    LARGE_INTEGER stamps[2][16];  // 0x10

    void Flip() {
        index = (index + 1) % 2;
        count[index] = 0;
    }
    void Push() {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        stamps[index][count[index]] = now;
        int next = count[index] + 1;
        count[index] = next < 15 ? next : 15;
    }
};

// Table 0x1803544f0; slots 61 to 66 are its own. FrameworkWindows derives from it.
class FrameworkCore : public IFramework {
public:
    virtual ~FrameworkCore();
    virtual ErrorCode vf01(int argc, void* argv, IEvent* event);
    virtual void vf02(void* listener);
    virtual void vf03(void* listener);
    virtual void vf04();
    virtual void DoUpdate();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual AppEvent* GetAppEvent();
    virtual int DoGetState();
    virtual int GetMode();
    virtual int GetModeArg();
    virtual void Exit(int code);
    virtual void ChangeMode(int mode, int arg);
    virtual int vf15();
    virtual void vf16(int push);
    virtual void vf17();
    virtual Profile* DoGetProfile();
    virtual Timer* DoGetTimer();
    virtual Timer* vf20();
    virtual Timer* vf21();
    virtual const DisplayDesc* GetDisplayDesc();
    virtual const DisplayState* GetDisplayState();
    virtual int GetWindowCount();
    virtual const ScreenInfo* DoGetScreenInfo(int window) const;
    virtual const FrameCounter* vf26();
    virtual int vf27(int window);
    virtual int vf28(int window);
    virtual Color GetClearColor(int window);
    virtual void SetRefreshRate(const RefreshRate& rate);
    virtual void SetDisplayDesc(const DisplayDesc& desc);
    virtual void SetDisplayState(const DisplayState& state);
    virtual void DoChangeViewportSize(int window, int width, int height);
    virtual void DoSetAspectMode(int window, AspectMode mode);
    virtual void DoSetScalingMode(int window, ScalingMode mode);
    virtual void DoSetClearColor(int window, Color color);
    virtual int vf37();
    virtual void* GetDevice();
    virtual void* GetCmdUnit();
    virtual void vf40() {}
    virtual void vf41(int value);
    virtual int vf42();
    virtual ErrorCode vf43(IEvent* event);
    virtual void vf44(int) {}
    virtual void vf45(int) {}
    virtual void vf46(wchar_t*) {}
    virtual void vf47() {}
    virtual int vf48() { return 0; }
    virtual int vf58();
    virtual int vf59();
    virtual void vf60(int enable);
    virtual void vf61(int, void*) {}
    virtual void vf62();              // creates the keys of the profile
    virtual void vf63();              // reads the profile
    virtual ErrorCode Create();       // [64]
    virtual void Release();           // [65]
    virtual ErrorCode ResetDevice();  // [66]

    static DWORD WINAPI RenderThread(void* framework);

protected:
    void flipStamps();
    void pushStamp(int point);
    void updateFrameCounter();
    void updateScreens();
    void resetScreen(ScreenInfo& screen);
    int getInt(const char* name) const;

    int m_argc;
    void* m_argv;               // 0x10
    AppEvent m_event;           // 0x18
    HANDLE m_thread;            // 0x40
    HANDLE m_events[3];         // 0x48
    int m_state;                // 0x60 0 before the first mode, 1 running, 2 to 3 resetting, 4 to 5 ending
    int m_mode;                 // 0x64
    int m_mode_arg;             // 0x68 exit code at the end
    int m_next_mode;            // 0x6c
    int m_next_mode_arg;        // 0x70
    Timer m_timers[3];          // 0x78
    int m_paused;               // 0xf0
    int m_pause_count;          // 0xf4
    int m_step;                 // 0xf8
    int m_step_requests;        // 0xfc
    int m_unk100;
    Profile m_profile;          // 0x108
    unsigned char m_unk110[0x518];
    DisplayDesc m_display;      // 0x628
    DisplayState m_display_state;  // 0x6a0
    int m_unk6bc;
    ScreenInfo m_screens[4];    // 0x6c0
    int m_window_count;         // 0x800
    int m_display_changed;      // 0x804
    FrameCounter m_frame;       // 0x808
    float m_refresh_rate;       // 0x810
    float m_frame_rate;         // 0x814
    int m_unk818;
    int m_interval;             // 0x81c
    int m_unk820;
    int m_unk824;
    GE::DeviceWin32Dx11 m_device;  // 0x828
    GE::SharedCmdUnit m_cmd_unit;  // 0x840
    FrameStamps m_stamps[16];   // 0x850
    int m_frames;               // 0x1950 since the last whole frame
    int m_last_frames;          // 0x1954
    int m_double_allowed;       // 0x1958
    int m_doubled;              // 0x195c
};

static_assert(sizeof(DisplayDesc) == 0x78, "DisplayDesc size");
static_assert(sizeof(DisplayState) == 0x1c, "DisplayState size");
static_assert(sizeof(ScreenInfo) == 0x50, "ScreenInfo size");
static_assert(sizeof(FrameStamps) == 0x110, "FrameStamps size");
static_assert(sizeof(FrameworkCore) == 0x1960, "FrameworkCore size");

}  // namespace Afx
}  // namespace XG
