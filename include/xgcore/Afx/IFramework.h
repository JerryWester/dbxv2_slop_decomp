#pragma once
#include "../XG/Api.h"
#include "../XG/ErrorCode.h"
#include "../XG/Math.h"
#include "../XG/Timer.h"

namespace XG {
namespace Afx {

class Profile;
class AppEvent;
class IEvent;

// Size and refresh rate of one window; 0 is the current one. GUESS: field names.
struct WindowMode {
    unsigned int width;
    unsigned int height;
    int refresh_numerator;
    int refresh_denominator;

    WindowMode() : width(0), height(0), refresh_numerator(0), refresh_denominator(0) {}
};

struct FrameCounter {
    int index;
    int count;
};
// The values are those of System/AspectMode and System/ScalingMode. GUESS: names.
enum AspectMode {
    ASPECT_SCREEN = 0,
    ASPECT_4_3 = 1,
    ASPECT_16_9 = 2,
    ASPECT_16_10 = 3,
    ASPECT_21_9 = 4,
};
enum ScalingMode {
    SCALING_FIXED = 0,
    SCALING_FULL_SCREEN = 1,
    SCALING_LETTER_BOX = 2,
};

// Sizes of one window. GUESS: field names.
struct ScreenInfo {
    int unk00[2];
    void* color_surface;  // 0x08 back buffer and depth buffer of this frame
    void* depth_surface;  // 0x10
    int screen_width;      // 0x18
    int screen_height;    // 0x1c
    int client_x;         // 0x20
    int client_y;         // 0x24
    int client_width;     // 0x28
    int client_height;    // 0x2c
    int viewport_x;       // 0x30
    int viewport_y;       // 0x34
    int viewport_width;   // 0x38
    int viewport_height;  // 0x3c
    AspectMode aspect_mode;    // 0x40
    ScalingMode scaling_mode;  // 0x44
    Color clear_color;         // 0x48
    float aspect_ratio;   // 0x4c
};

// Indices into a table of 60 and 30 frames per second.
struct RefreshRate {
    int refresh_index;
    int frame_index;
    int unk08;
};

// How the swap chain is set up. GUESS: field names.
struct DisplayDesc {
    float refresh_rate;  // 0x00 twice frame_rate while the framework doubles it
    float frame_rate;    // 0x04
    int drop_frames;     // 0x08
    int unk0c;           // vsync
    int unk10;
    int window_mode;     // 0x14 above 1: every window has its own surfaces
    WindowMode windows[4];    // 0x18 1 to 3 are used with Graphics/MultiDisplay
    int multisample_count;    // 0x58
    int multisample_quality;  // 0x5c
    int has_size;        // 0x60 width and height were set
    int scaling;         // 0x64 1 for System/ScalingMode LetterBox, else 0
    float gamma;         // 0x68
    int vsync_threshold; // 0x6c
    int fullscreen;      // 0x70
    int unk74;

    DisplayDesc();
    void SetRefreshRate(RefreshRate rate);
    // Refreshes per frame, 1 unless the rates divide evenly.
    int GetInterval() const;
};

struct DisplayState {
    int x;       // 0x00
    int y;       // 0x04
    int width;   // 0x08
    int height;  // 0x0c
    int split;     // 0x10 System/SplitScreenMode, 0 to 7
    float split_x; // 0x14 position of the split, -1 to 1
    float split_y; // 0x18
};

// Application framework. GUESS: the names of the virtual slots (only the
// ones the exported wrappers call are named; overloads of the wrappers'
// names would hide them, so the virtuals carry a "Do" prefix).
class XGCORE_API IFramework {
public:
    IFramework();
    virtual ~IFramework();
    virtual ErrorCode vf01(int argc, void* argv, IEvent* event) = 0;  // GUESS: names; starts everything
    virtual void vf02(void* listener) = 0;  // GUESS: adds a listener (HudCockpit ctor)
    virtual void vf03(void* listener) = 0;
    virtual void vf04() = 0;
    virtual void DoUpdate() = 0;  // [5]
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual AppEvent* GetAppEvent() = 0;  // [9]
    virtual int DoGetState() = 0;  // [10]
    virtual int GetMode() = 0;     // [11] GUESS: Mode of the listeners' events
    virtual int GetModeArg() = 0;  // [12]
    virtual void Exit(int code) = 0;                // [13]
    virtual void ChangeMode(int mode, int arg) = 0;  // [14] starts mode 0 or 1 or resets to it
    virtual int vf15() = 0;           // 1 while paused, unless one step is due
    virtual void vf16(int push) = 0;  // counts pause requests
    virtual void vf17() = 0;          // while paused: one step
    virtual Profile* DoGetProfile() = 0;  // [18]
    virtual Timer* DoGetTimer() = 0;  // [19]
    virtual Timer* vf20() = 0;
    virtual Timer* vf21() = 0;
    virtual const DisplayDesc* GetDisplayDesc() = 0;  // [22]
    virtual const DisplayState* GetDisplayState() = 0;  // [23]
    virtual int GetWindowCount() = 0;                  // [24]
    virtual const ScreenInfo* DoGetScreenInfo(int window) const = 0;  // [25]
    virtual const FrameCounter* vf26() = 0;
    virtual int vf27(int window) = 0;  // GUESS: gets the aspect mode (ContontoTV::Screen)
    virtual int vf28(int window) = 0;
    virtual Color GetClearColor(int window) = 0;  // [29]
    virtual void SetRefreshRate(const RefreshRate& rate) = 0;    // [30]
    virtual void SetDisplayDesc(const DisplayDesc& desc) = 0;    // [31]
    virtual void SetDisplayState(const DisplayState& state) = 0;  // [32]
    virtual void DoChangeViewportSize(int window, int width, int height) = 0;  // [33]
    virtual void DoSetAspectMode(int window, AspectMode mode) = 0;  // [34]
    virtual void DoSetScalingMode(int window, ScalingMode mode) = 0;  // [35]
    virtual void DoSetClearColor(int window, Color color) = 0;  // [36]
    virtual int vf37() = 0;
    virtual void* GetDevice() = 0;   // [38] GE::DeviceWin32Dx11
    virtual void* GetCmdUnit() = 0;  // [39] GE::SharedCmdUnit
    virtual void vf40() = 0;            // saves the profile
    virtual void vf41(int value) = 0;   // shape of the mouse cursor, 0 to 5
    virtual int vf42() = 0;
    virtual ErrorCode vf43(IEvent* event) = 0;  // adds a listener unless the list is locked
    virtual void vf44(int show) = 0;  // two independent requests to show the cursor
    virtual void vf45(int show) = 0;
    virtual void vf46(wchar_t* path) = 0;  // GUESS: the directory of the settings files
    virtual void vf47() = 0;      // centers the hidden cursor
    virtual int vf48() = 0;       // whether the cursor is shown
    virtual void* vf49() = 0;     // HINSTANCE
    virtual void* vf50() = 0;     // HWND of the main window
    virtual void vf51(const char* title) = 0;
    virtual int vf52() = 0;  // GUESS: nonzero while the app should be audible (AE::Engine::Sync)
    virtual int IsAppActive() = 0;  // [53]
    virtual void vf54(const wchar_t* message, const wchar_t* title) = 0;  // text shown at the end, the first one stays
    virtual void vf55(void* window) = 0;               // uses a window of the caller
    virtual void vf56(void* unk0, void* unk1) = 0;
    virtual void vf57() = 0;
    virtual int vf58() = 0;
    virtual int vf59() = 0;
    virtual void vf60(int enable) = 0;

    static IFramework* GetInstance();

    void Run();
    void ChangeViewportSize(int width, int height);
    void SetAspectMode(AspectMode mode);
    void SetScalingMode(ScalingMode mode);
    void SetClearColor(Color color);
    int GetScreenWidth() const;
    int GetScreenHeight() const;
    int GetClientX() const;
    int GetClientY() const;
    int GetClientWidth() const;
    int GetClientHeight() const;
    int GetViewportX() const;
    int GetViewportY() const;
    int GetViewportWidth() const;
    int GetViewportHeight() const;
    float GetAspectRatio() const;
};

}  // namespace Afx
}  // namespace XG
