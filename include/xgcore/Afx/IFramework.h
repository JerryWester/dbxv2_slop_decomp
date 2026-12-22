#pragma once
#include "../XG/Api.h"
#include "../XG/ErrorCode.h"
#include "../XG/Math.h"
#include "../XG/Timer.h"

namespace XG {
namespace Afx {

class Profile;
struct FrameCounter {
    int index;
    int count;
};
enum AspectMode { };
enum ScalingMode { };

// Sizes of one window. GUESS: field names.
struct ScreenInfo {
    unsigned char unk00[0x18];
    int screen_width;     // 0x18
    int screen_height;    // 0x1c
    int client_x;         // 0x20
    int client_y;         // 0x24
    int client_width;     // 0x28
    int client_height;    // 0x2c
    int viewport_x;       // 0x30
    int viewport_y;       // 0x34
    int viewport_width;   // 0x38
    int viewport_height;  // 0x3c
    unsigned char unk40[0xc];
    float aspect_ratio;   // 0x4c
};

// Application framework. GUESS: the names of the virtual slots (only the
// ones the exported wrappers call are named; overloads of the wrappers'
// names would hide them, so the virtuals carry a "Do" prefix).
class XGCORE_API IFramework {
public:
    IFramework();
    virtual ~IFramework();
    virtual void vf01() = 0;
    virtual void vf02(void* listener) = 0;  // GUESS: adds a listener (HudCockpit ctor)
    virtual void vf03(void* listener) = 0;
    virtual void vf04() = 0;
    virtual void DoUpdate() = 0;  // [5]
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual int DoGetState() = 0;  // [10]
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual int vf15() = 0;
    virtual void vf16(int) = 0;
    virtual void vf17() = 0;
    virtual Profile* DoGetProfile() = 0;  // [18]
    virtual Timer* DoGetTimer() = 0;  // [19]
    virtual Timer* vf20() = 0;
    virtual Timer* vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual const ScreenInfo* DoGetScreenInfo(int window) const = 0;  // [25]
    virtual const FrameCounter* vf26() = 0;
    virtual int vf27(int window) = 0;  // GUESS: gets the aspect mode (ContontoTV::Screen)
    virtual int vf28(int window) = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void DoChangeViewportSize(int window, int width, int height) = 0;  // [33]
    virtual void DoSetAspectMode(int window, AspectMode mode) = 0;  // [34]
    virtual void DoSetScalingMode(int window, ScalingMode mode) = 0;  // [35]
    virtual ErrorCode DoSetClearColor(int window, Color color) = 0;  // [36]
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void vf39() = 0;
    virtual void vf40() = 0;
    virtual void vf41() = 0;
    virtual void vf42() = 0;
    virtual void vf43() = 0;
    virtual void vf44() = 0;
    virtual void vf45() = 0;
    virtual void vf46(wchar_t* path) = 0;  // GUESS: the directory of the settings files
    virtual void vf47() = 0;
    virtual void vf48() = 0;
    virtual void vf49() = 0;
    virtual void vf50() = 0;
    virtual void vf51() = 0;
    virtual int vf52() = 0;  // GUESS: nonzero while the app should be audible (AE::Engine::Sync)
    virtual int IsAppActive() = 0;  // [53]
    virtual void vf54() = 0;
    virtual void vf55() = 0;
    virtual void vf56() = 0;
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
