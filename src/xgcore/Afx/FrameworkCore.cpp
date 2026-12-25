#include "Afx/FrameworkCore.h"
#include "AE/EngineImpl.h"
#include "Afx/ProfileKey.h"
#include "Drv/Drv.h"
#include "GE/FrameImpl.h"
#include "GE/ReleaseImpl.h"
#include "Job/SchedulerImpl.h"
#include "XG/ProfilerImpl.h"
#include "XG/ThreadImpl.h"
#include <float.h>
#include <stdio.h>

namespace XG {
namespace Drv {
extern ModuleInterface* g_modules[MODULE_COUNT];
}

namespace Afx {

// Frames per second by RefreshRate index: 60 and 30.
extern const float g_refresh_rates[];

__forceinline void DisplayDesc::SetRefreshRate(RefreshRate rate) {
    refresh_rate = g_refresh_rates[rate.refresh_index];
    frame_rate = g_refresh_rates[rate.frame_index];
    unk0c = rate.unk08;
    unk10 = 1;
}

DisplayDesc::DisplayDesc()
    : refresh_rate(60.0f),
      frame_rate(60.0f),
      drop_frames(0),
      unk0c(1),
      unk10(1),
      window_mode(1),
      multisample_count(1),
      multisample_quality(0),
      has_size(0),
      scaling(1),
      gamma(1.0f),
      vsync_threshold(0),
      fullscreen(1),
      unk74(0) {}

int DisplayDesc::GetInterval() const {
    if (refresh_rate >= 0.0f && frame_rate >= 0.0f && refresh_rate >= frame_rate &&
        refresh_rate != 0.0f && frame_rate != 0.0f && refresh_rate != frame_rate &&
        refresh_rate - (float)(int)refresh_rate == 0.0f &&
        frame_rate - (float)(int)frame_rate == 0.0f) {
        float ratio = refresh_rate / frame_rate;
        int interval = (int)ratio;
        if (ratio - (float)interval == 0.0f) {
            return interval;
        }
    }
    return 1;
}

DWORD WINAPI FrameworkCore::RenderThread(void* framework) {
    FrameworkCore* self = static_cast<FrameworkCore*>(framework);
    while (self->DoGetState() != 5) {
        self->vf07();
    }
    return 0;
}

void FrameworkCore::flipStamps() {
    for (FrameStamps& stamps : m_stamps) {
        stamps.Flip();
    }
}

void FrameworkCore::pushStamp(int point) { m_stamps[point].Push(); }

int FrameworkCore::vf58() { return m_last_frames; }
int FrameworkCore::vf59() { return m_double_allowed; }
void FrameworkCore::vf60(int enable) { m_double_allowed = enable; }

// Adds a listener even while the list is locked.
void FrameworkCore::vf02(void* listener) {
    int locked = AppEvent::GetInstancePtr()->m_locked;
    if (locked) {
        AppEvent::GetInstancePtr()->m_locked = 0;
    }
    AppEvent::GetInstancePtr()->AddEvent(static_cast<IEvent*>(listener));
    if (locked) {
        AppEvent::GetInstancePtr()->m_locked = 1;
    }
}

void FrameworkCore::vf03(void* listener) {
    AppEvent::GetInstancePtr()->m_events.remove(static_cast<IEvent*>(listener));
}

void FrameworkCore::vf07() {
    m_stamps[4].Push();
    GE::Engine::GetInstance()->vf04();
    m_stamps[14].Push();
    m_event.OnPostRender();
    m_stamps[15].Push();
    m_stamps[5].Push();
}

void FrameworkCore::Exit(int code) {
    if (m_state < 4) {
        m_state = 4;
        m_mode_arg = code;
    }
}

void FrameworkCore::ChangeMode(int mode, int arg) {
    if ((unsigned int)mode > 1) return;
    if (m_state == 0) {
        m_mode = mode;
        m_mode_arg = arg;
        m_next_mode = mode;
    } else if (m_state <= 2) {
        m_state = 2;
        m_next_mode_arg = arg;
        m_next_mode = mode;
    }
}

int FrameworkCore::vf15() { return m_paused && !m_step; }

void FrameworkCore::vf16(int push) {
    m_pause_count += push ? 1 : -1;
    if (m_pause_count < 0) {
        m_pause_count = 0;
    }
}

void FrameworkCore::vf17() {
    if (m_paused) {
        ++m_step_requests;
    }
}

Profile* FrameworkCore::DoGetProfile() { return &m_profile; }
Timer* FrameworkCore::DoGetTimer() { return &m_timers[0]; }
Timer* FrameworkCore::vf21() { return &m_timers[2]; }
const DisplayDesc* FrameworkCore::GetDisplayDesc() { return &m_display; }
const DisplayState* FrameworkCore::GetDisplayState() { return &m_display_state; }
int FrameworkCore::GetWindowCount() { return m_window_count; }
const ScreenInfo* FrameworkCore::DoGetScreenInfo(int window) const {
    return &m_screens[(unsigned int)window];
}
const FrameCounter* FrameworkCore::vf26() { return &m_frame; }
int FrameworkCore::vf27(int window) { return m_screens[window].aspect_mode; }
int FrameworkCore::vf28(int window) { return m_screens[window].scaling_mode; }
Color FrameworkCore::GetClearColor(int window) { return m_screens[window].clear_color; }

void FrameworkCore::SetRefreshRate(const RefreshRate& rate) {
    m_display.SetRefreshRate(rate);
    m_display_changed = 1;
}

void FrameworkCore::SetDisplayDesc(const DisplayDesc& desc) {
    m_display = desc;
    m_display_changed = 1;
}

void FrameworkCore::SetDisplayState(const DisplayState& state) {
    m_display_state = state;
    updateScreens();
}

void FrameworkCore::DoChangeViewportSize(int window, int width, int height) {
    if ((unsigned int)window < 4 && width >= 0 && height >= 0) {
        ScreenInfo& screen = m_screens[(unsigned int)window];
        screen.viewport_width = width;
        screen.viewport_height = height;
        updateScreens();
    }
}

void FrameworkCore::DoSetAspectMode(int window, AspectMode mode) {
    if ((unsigned int)mode > 4) return;
    if (window < 0) {
        for (int i = 0; i < 4; ++i) m_screens[i].aspect_mode = mode;
    } else {
        m_screens[window].aspect_mode = mode;
    }
    updateScreens();
}

void FrameworkCore::DoSetScalingMode(int window, ScalingMode mode) {
    if ((unsigned int)mode > 2) return;
    if (window < 0) {
        for (int i = 0; i < 4; ++i) m_screens[i].scaling_mode = mode;
    } else {
        m_screens[window].scaling_mode = mode;
    }
    updateScreens();
}

void FrameworkCore::DoSetClearColor(int window, Color color) {
    if (window < 0) {
        for (int i = 0; i < 4; ++i) m_screens[i].clear_color = color;
    } else {
        m_screens[window].clear_color = color;
    }
}

void FrameworkCore::vf41(int value) { m_unk100 = value; }
int FrameworkCore::vf42() { return m_unk100; }
int FrameworkCore::vf37() { return m_unk824; }
void* FrameworkCore::GetDevice() { return &m_device; }
void* FrameworkCore::GetCmdUnit() { return &m_cmd_unit; }

ErrorCode FrameworkCore::vf43(IEvent* event) {
    if (!event) return kErrorCode_InvalidName;
    if (m_event.m_locked) return kErrorCode_InvalidArg;
    m_event.AddEvent(event);
    return kErrorCode_Success;
}

// Applies a changed display description, then resets a lost device.
ErrorCode FrameworkCore::ResetDevice() {
    GE::Engine* engine = GE::Engine::GetInstance();
    if (m_display_changed) {
        m_display_changed = 0;
        if (m_display.frame_rate == 0.0f) {
            m_display.frame_rate = 1000.0f;
        }
        m_display.refresh_rate = (m_doubled ? 2.0f : 1.0f) * m_display.frame_rate;
        engine->SetDisplayDesc(m_display);
        m_display = *engine->GetDisplayDesc();
        static_cast<Drv::Mouse::ModuleBase*>(Drv::g_modules[Drv::MODULE_MOUSE])
            ->SetScreenSize(m_display.windows[0].height, m_display.windows[0].width);  // GUESS: a mistake, start-up and vf08 pass the width first
        updateScreens();
        updateFrameCounter();
    }
    if (engine->NeedsReset()) {
        engine->Lock();
        m_event.OnLostDevice();
        ErrorCode error = engine->Reset();
        engine->Unlock();
        if (error) return error;
        m_display_state.y = 0;
        DisplayState& state = m_display_state;
        state.x = 0;
        m_display_state.width = m_display.windows[0].width;
        m_display_state.height = m_display.windows[0].height;
        SetDisplayState(state);
        error = m_event.OnResetDevice();
        if (error) return error;
    }
    return kErrorCode_Success;
}

__forceinline int FrameworkCore::getInt(const char* name) const {
    return (int)m_profile.GetImpl()->FindKey(name).GetInt();
}

// Gives one window the whole display.
__forceinline void FrameworkCore::resetScreen(ScreenInfo& screen) {
    screen.screen_width = m_display.windows[0].width;
    screen.screen_height = m_display.windows[0].height;
    screen.client_x = m_display_state.x;
    screen.client_y = m_display_state.y;
    screen.client_width = m_display_state.width;
    screen.client_height = m_display_state.height;
}

// Lays out the windows: splits the screen, then fits each viewport.
void FrameworkCore::updateScreens() {
    if ((unsigned int)m_display.window_mode > 1) {
        m_window_count = m_display.window_mode;
    } else {
        switch (m_display_state.split) {
        case 1:
        case 2:
            m_window_count = 2;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            m_window_count = 3;
            break;
        case 7:
            m_window_count = 4;
            break;
        default:
            m_window_count = 1;
            break;
        }
    }
    resetScreen(m_screens[0]);
    resetScreen(m_screens[1]);
    resetScreen(m_screens[2]);
    resetScreen(m_screens[3]);
    int right = (int)((m_display_state.split_x - 1.0f) * m_display_state.width * -0.5f);
    int left = m_display_state.width - right;
    int bottom = (int)((m_display_state.split_y - 1.0f) * m_display_state.height * -0.5f);
    int top = m_display_state.height - bottom;
    switch (m_display_state.split) {
    case 1:  // 2-Vertical
        m_screens[0].client_width -= right;
        m_screens[1].client_width -= right;
        m_screens[1].client_x += right;
        break;
    case 2:  // 2-Horizontal
        m_screens[0].client_height -= bottom;
        m_screens[1].client_height -= bottom;
        m_screens[1].client_y += bottom;
        break;
    case 3:  // 3-Left
        m_screens[0].client_width -= right;
        m_screens[1].client_x += left;
        m_screens[1].client_width -= left;
        m_screens[1].client_height -= bottom;
        m_screens[2].client_x += left;
        m_screens[2].client_y += top;
        m_screens[2].client_width -= left;
        m_screens[2].client_height -= top;
        break;
    case 4:  // 3-Right
        m_screens[0].client_x += left;
        m_screens[0].client_width -= right;
        m_screens[1].client_width -= left;
        m_screens[1].client_height -= bottom;
        m_screens[2].client_y += top;
        m_screens[2].client_width -= left;
        m_screens[2].client_height -= top;
        break;
    case 5:  // 3-Top
        m_screens[0].client_height -= bottom;
        m_screens[1].client_y += top;
        m_screens[1].client_width -= right;
        m_screens[1].client_height -= top;
        m_screens[2].client_x += left;
        m_screens[2].client_y += top;
        m_screens[2].client_width -= left;
        m_screens[2].client_height -= top;
        break;
    case 6:  // 3-Bottom
        m_screens[0].client_height -= bottom;
        m_screens[0].client_y += bottom;
        m_screens[1].client_width -= right;
        m_screens[1].client_height -= bottom;
        m_screens[2].client_x += left;
        m_screens[2].client_width -= left;
        m_screens[2].client_height -= bottom;
        break;
    case 7:  // 4-Tiled
        m_screens[0].client_width -= right;
        m_screens[0].client_height -= bottom;
        m_screens[1].client_x += left;
        m_screens[1].client_width -= left;
        m_screens[1].client_height -= bottom;
        m_screens[2].client_y += top;
        m_screens[2].client_width -= right;
        m_screens[2].client_height -= top;
        m_screens[3].client_x += left;
        m_screens[3].client_y += top;
        m_screens[3].client_width -= left;
        m_screens[3].client_height -= top;
        break;
    }
    for (int i = 0; i < 4; ++i) {
        ScreenInfo& screen = m_screens[i];
        if (screen.scaling_mode != SCALING_FIXED) {
            screen.viewport_x = screen.client_x;
            screen.viewport_y = screen.client_y;
            screen.viewport_width = screen.client_width;
            screen.viewport_height = screen.client_height;
        } else {
            screen.viewport_x = screen.client_x + (screen.client_width - screen.viewport_width) / 2;
            screen.viewport_y = screen.client_y + (screen.client_height - screen.viewport_height) / 2;
        }
        switch (screen.aspect_mode) {
        case ASPECT_SCREEN:
            screen.aspect_ratio = (float)screen.viewport_width / (float)screen.viewport_height;
            break;
        case ASPECT_4_3:
            screen.aspect_ratio = 4.0f / 3.0f;
            break;
        case ASPECT_16_9:
            screen.aspect_ratio = 16.0f / 9.0f;
            break;
        case ASPECT_16_10:
            screen.aspect_ratio = 16.0f / 10.0f;
            break;
        case ASPECT_21_9:
            screen.aspect_ratio = 21.0f / 9.0f;
            break;
        }
        if (screen.aspect_mode != ASPECT_SCREEN && screen.scaling_mode == SCALING_LETTER_BOX) {
            float inverse = 1.0f / screen.aspect_ratio;
            if (screen.viewport_width * inverse > screen.viewport_height) {
                screen.viewport_width = (int)(screen.viewport_height * screen.aspect_ratio);
            }
            screen.viewport_x = screen.client_x + (screen.client_width - screen.viewport_width) / 2;
            screen.viewport_height = (int)(screen.viewport_width * inverse);
            screen.viewport_y = screen.client_y + (screen.client_height - screen.viewport_height) / 2;
        }
    }
}

// Lengths of the last 24 frames.
static float s_frame_times[24];  // dat_1805f7f50
static int s_frame_time_index;   // dat_1805f7fb0

// One frame.
void FrameworkCore::DoUpdate() {
    Profiler::Sync();
    updateFrameCounter();
    if (m_frame.index == 0) {
        flipStamps();
        m_stamps[0].Push();
    }
    m_stamps[2].Push();
    vf06();
    if (m_frame.index == m_frame.count - 1) {
        GE::Engine::GetInstance()->vf06()->vf03();
    }
    m_stamps[3].Push();
    if (!vf37() && m_frame.index == m_frame.count - 1) {
        vf07();
    }
    vf08();
    if (m_frame.index == m_frame.count - 1) {
        Job::PA_SendSignal(4);
        m_stamps[1].Push();
    }
    if (m_frame.index == m_frame.count - 1) {
        s_frame_times[s_frame_time_index] = m_timers[2].GetElapsedTime();
        s_frame_time_index = (s_frame_time_index + 1) % 24;
        float sum = 0.0f;
        for (int i = 0; i < 24; ++i) sum += s_frame_times[i];
        float average = sum / 24.0f;
        int slow;
        if (m_display.frame_rate < 59.0f || m_doubled) {
            slow = average > 1.0f / 59.0f;
        } else {
            slow = average > 1.0f / 54.0f;
        }
        int doubled = m_double_allowed && slow;
        if (doubled != m_doubled) {
            m_doubled = doubled;
            m_display_changed = 1;
        }
    }
}

// Starts the commands of a frame and lets the listeners update.
void FrameworkCore::vf06() {
    GE::Engine* engine = GE::Engine::GetInstance();
    engine->vf06()->vf02(&m_cmd_unit, 0);
    for (int i = 0; i < m_window_count; ++i) {
        if ((unsigned int)m_display.window_mode > 1) {
            m_screens[i].color_surface = engine->GetBackBuffer(i);
            m_screens[i].depth_surface = engine->vf22(i);
        } else {
            m_screens[i].color_surface = engine->GetBackBuffer(0);
            m_screens[i].depth_surface = engine->vf22(0);
        }
    }
    if (getInt("System/DefaultScene")) {
        GE::DeviceWin32Dx11& device = m_device;
        if (device.Begin(0) == kErrorCode_Success) {
            for (int i = 0; i < m_window_count; ++i) {
                const ScreenInfo& screen = m_screens[i];
                device.ResetSurface((unsigned int)m_display.window_mode > 1 ? i : 0);
                if (screen.screen_width != screen.viewport_width ||
                    screen.screen_height != screen.viewport_height) {
                    device.SetViewport(0, 0, screen.screen_width, screen.screen_height, 0.0f, 1.0f);
                    Color black;
                    black.r = 0;
                    black.g = 0;
                    black.b = 0;
                    black.a = 0xff;
                    device.Clear(0x3f, black, 1.0f, 0);
                }
                device.SetViewport(screen.viewport_x, screen.viewport_y, screen.viewport_width,
                                     screen.viewport_height, 0.0f, 1.0f);
                device.Clear(0x3f, GetClearColor(0), 1.0f, 0);
            }
            device.End();
        }
    }
    m_timers[1].Update();
    m_timers[0].Update();
    if (m_frame.index == m_frame.count - 1) {
        m_timers[2].Update();
        m_last_frames = m_frames;
        m_frames = 1;
    } else {
        ++m_frames;
    }
    Job::Scheduler::GetInstancePtr()->Update();
    if (m_frame.index == 0) {
        Job::PA_SendSignal(3);
    }
    m_stamps[8].Push();
    if (m_state == 1) {
        m_event.OnUpdate((Mode)m_mode);
    }
    m_stamps[9].Push();
    m_paused = m_pause_count > 0;
    m_step = m_step_requests > 0;
    if (m_step_requests > 0) {
        --m_step_requests;
    }
    if (m_paused && !m_step) {
        m_timers[0].Stop();
    } else {
        m_timers[0].Start();
    }
}

int sub_1800db8e0();

// Ends a frame: presents it and changes the mode.
void FrameworkCore::vf08() {
    m_stamps[6].Push();
    AE::Sync();
    GE::Engine::GetInstance()->vf05(m_timers[2].GetElapsedTime());
    static_cast<Drv::Mouse::ModuleBase*>(Drv::g_modules[Drv::MODULE_MOUSE])
        ->SetScreenSize(m_display.windows[0].width, m_display.windows[0].height);
    if (int arg = sub_1800db8e0()) {
        ChangeMode(2, arg);  // does nothing: only modes 0 and 1 are accepted
    }
    m_stamps[10].Push();
    m_event.OnSync();
    m_stamps[11].Push();
    switch (m_state) {
    case 2:
        m_event.OnReset((Mode)m_mode);
        if (m_state < 4) {
            m_state = 3;
            GE::Engine::GetInstance()->vf06()->vf01();
        }
        break;
    case 3:
        m_mode = m_next_mode;
        m_mode_arg = m_next_mode_arg;
        m_state = 1;
        m_timers[0].Reset();
        m_timers[0].Start();
        m_event.OnBoot((Mode)m_mode, m_mode_arg);
        break;
    case 4:
        m_event.OnReset((Mode)m_mode);
        m_state = 5;
        break;
    }
    m_stamps[7].Push();
    if (vf37() && m_frame.index == m_frame.count - 1) {
        SetEvent(m_events[0]);
    }
}

void sub_1800db760();

// Ends the application.
void FrameworkCore::vf04() {
    Profiler::DetachProfiler();
    if (getInt("System/Profile/AutoSaveOnExit")) {
        vf40();
    }
    Job::Scheduler::GetInstancePtr()->Stop();
    m_event.OnFinalize();
    if (vf37()) {
        ThreadWait(m_thread);
        ThreadRelease(m_thread);
    }
    AE::Finalize();
    m_device.Release();
    m_cmd_unit.Release();
    GE::Finalize();
    sub_1800db760();
    Job::Scheduler::GetInstancePtr()->Finalize();
    Release();
    m_event.RemoveAllEvent();
}

static const __int64 kIntMin = _I64_MIN;
static const __int64 kIntMax = _I64_MAX;

// Creates the keys of the profile with their default values.
void FrameworkCore::vf62() {
    m_profile.GetImpl()->CreateIntKey("System/Job/StackSize", 0, kIntMax).SetInt(65536);
    m_profile.GetImpl()->CreateIntKey("System/Keybd/Enabled", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Mouse/Enabled", kIntMin, kIntMax).SetInt(0);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/Mouse/CursorMode");
        key.SetItem("None", (__int64)0);
        key.SetItem("Hidden", (__int64)1);
        key.SetItem("Locked", (__int64)2);
        key.SetString("Hidden");
    }
    m_profile.GetImpl()->CreateFloatKey("System/Mouse/CursorTimeout", -1.0, DBL_MAX).SetFloat(0.0);
    m_profile.GetImpl()->CreateIntKey("System/Pad/Enabled", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/Touch/Enabled", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/RenderingThread/Enabled", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("System/DefaultScene", kIntMin, kIntMax).SetInt(1);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/GameLoop/UpdateRate");
        key.SetItem("60FPS", (__int64)0);
        key.SetItem("30FPS", (__int64)1);
        key.SetItem("HighestPossible", (__int64)2);
        key.SetString("60FPS");
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/GameLoop/RenderRate");
        key.SetItem("60FPS", (__int64)0);
        key.SetItem("30FPS", (__int64)1);
        key.SetItem("HighestPossible", (__int64)2);
        key.SetString("60FPS");
    }
    m_profile.GetImpl()->CreateIntKey("System/GameLoop/VSync", kIntMin, kIntMax).SetInt(1);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/RenderingThread/Priority");
        key.SetItem("Highest", (__int64)0);
        key.SetItem("AboveNormal", (__int64)1);
        key.SetItem("Normal", (__int64)2);
        key.SetItem("BelowNormal", (__int64)3);
        key.SetItem("Lowest", (__int64)4);
        key.SetString("AboveNormal");
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/SplitScreenMode");
        key.SetItem("None", (__int64)0);
        key.SetItem("2-Vertical", (__int64)1);
        key.SetItem("2-Horizontal", (__int64)2);
        key.SetItem("3-Left", (__int64)3);
        key.SetItem("3-Right", (__int64)4);
        key.SetItem("3-Top", (__int64)5);
        key.SetItem("3-Bottom", (__int64)6);
        key.SetItem("4-Tiled", (__int64)7);
        key.SetString("None");
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/AspectMode");
        key.SetItem("Screen", (__int64)0);
        key.SetItem("4:3", (__int64)1);
        key.SetItem("16:9", (__int64)2);
        key.SetItem("16:10", (__int64)3);
        key.SetItem("21:9", (__int64)4);
        key.SetString("Screen");
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("System/ScalingMode");
        key.SetItem("Fxied", (__int64)0);
        key.SetItem("FullScreen", (__int64)1);
        key.SetItem("LetterBox", (__int64)2);
        key.SetString("LetterBox");
    }
    m_profile.GetImpl()->CreateKey("System/Profile/Path").SetString("");
    m_profile.GetImpl()->CreateListKey("System/Profile/RootDir");
    m_profile.GetImpl()->CreateIntKey("System/Profile/AutoSaveOnExit", kIntMin, kIntMax).SetInt(1);
    m_profile.GetImpl()->CreateIntKey("Graphics/Profiling", kIntMin, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/MultiDisplay", kIntMin, kIntMax).SetInt(0);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("XGUI/FreeMouse", kIntMin, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    m_profile.GetImpl()->CreateIntKey("Graphics/DebugMode", kIntMin, kIntMax).SetInt(0);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Display/Width", 0, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Display/Height", 0, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Display/RefreshRateNumerator", 0, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Display/RefreshRateDenominator", 0, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Eva/SuppressFileVersionWarning", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Display/FullScreen", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/FXAA", kIntMin, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/HDRish", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/MotionBlur", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/ShadowMap", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/GlareLevel", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/DofLevel", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateFloatKey("Graphics/Display/UpdateRate", -DBL_MAX, DBL_MAX);
        key.SetFloat(1.0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/Grass", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/LOD", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/AntiAliasing", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/LightShafts", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/CharactersLimit", kIntMin, kIntMax);
        key.SetInt(40);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/MassiveParticles", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/EnhancedGraphics", kIntMin, kIntMax);
        key.SetInt(0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/Quality/tmp2", kIntMin, kIntMax);
        key.SetInt(1);
        key.vf11();
    }
    m_profile.GetImpl()->CreateIntKey("Graphics/VideoLocalMemory", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/VideoLocalBlock", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/VideoMainMemory", 0, kIntMax).SetInt(8388608);
    m_profile.GetImpl()->CreateIntKey("Graphics/VideoMainBlock", 0, kIntMax).SetInt(4096);
    m_profile.GetImpl()->CreateIntKey("Graphics/CommandSizePerFrame", 0, kIntMax).SetInt(2097152);
    m_profile.GetImpl()->CreateIntKey("Graphics/DropFrameCount", 0, kIntMax).SetInt(0);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateIntKey("Graphics/VSyncInterval", 0, 4);
        key.SetInt(1);
        key.vf11();
    }
    m_profile.GetImpl()->CreateIntKey("Graphics/VSyncThreshold", 0, 100).SetInt(0);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateFloatKey("Graphics/GammaBias", 0.8f, 1.2f);
        key.SetFloat(1.0);
        key.vf11();
    }
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("Graphics/AntiAliasing");
        key.SetItem("None", (__int64)0x10000);
        key.SetItem("MSAA-2x", (__int64)0x20000);
        key.SetItem("MSAA-4x", (__int64)0x40000);
        key.SetItem("MSAA-8x", (__int64)0x80000);
        key.SetItem("MSAA-16x", (__int64)0x100000);
        key.SetItem("MSAA-C8x", (__int64)0x40008);
        key.SetItem("MSAA-C8xQ", (__int64)0x80008);
        key.SetItem("MSAA-C16x", (__int64)0x40010);
        key.SetItem("MSAA-C16xQ", (__int64)0x80010);
        key.SetString("None");
        key.vf11();
    }
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB0/Size", 0, 256).SetInt(256);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB0/BufferCount", 0, kIntMax).SetInt(4096);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB1/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB1/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB2/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB2/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB3/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB3/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB4/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB4/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB5/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB5/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB6/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB6/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB7/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/VSCB7/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB0/Size", 0, 256).SetInt(256);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB0/BufferCount", 0, kIntMax).SetInt(4096);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB1/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB1/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB2/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB2/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB3/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB3/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB4/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB4/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB5/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB5/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB6/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB6/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB7/Size", 0, 256).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/PSCB7/BufferCount", 0, kIntMax).SetInt(0);
    m_profile.GetImpl()->CreateIntKey("Graphics/CBufferLayout/BoolCBCount", 0, kIntMax).SetInt(2048);
    m_profile.GetImpl()->CreateIntKey("Audio/Enabled", kIntMin, kIntMax).SetInt(1);
    {
        IProfileKey& key = m_profile.GetImpl()->CreateListKey("Audio/Downmix");
        key.SetItem("Auto", (__int64)0);
        key.SetItem("None", (__int64)1);
        key.SetItem("Stereo", (__int64)2);
        key.SetString("Auto");
    }
}

static __forceinline int getScaling(int mode) {
    switch (mode) {
    case SCALING_FIXED:
        return 0;
    case SCALING_FULL_SCREEN:
        return 0;
    case SCALING_LETTER_BOX:
        return 1;
    }
    return 0;
}

// Reads the display settings of the profile.
void FrameworkCore::vf63() {
    __int64 samples = getInt("Graphics/AntiAliasing");
    m_display.multisample_count = (int)(samples >> 16);
    m_display.multisample_quality = (int)(samples & 0xffff);
    RefreshRate rate;
    rate.refresh_index = getInt("System/GameLoop/UpdateRate");
    rate.frame_index = getInt("System/GameLoop/RenderRate");
    rate.unk08 = getInt("System/GameLoop/VSync");
    m_display.SetRefreshRate(rate);
    switch (getInt("Graphics/Display/UpdateRate")) {
    case 0:
        m_display.refresh_rate = 30.0f;
        m_display.frame_rate = 30.0f;
        break;
    case 1:
        m_display.refresh_rate = 60.0f;
        m_display.frame_rate = 60.0f;
        break;
    case 2:
        m_display.refresh_rate = 150.0f;
        m_display.frame_rate = 150.0f;
        break;
    }
    m_display.drop_frames = getInt("Graphics/DropFrameCount");
    m_display.windows[0].width = getInt("Graphics/Display/Width");
    m_display.windows[0].height = getInt("Graphics/Display/Height");
    m_display.scaling = getScaling(getInt("System/ScalingMode"));
    m_display.gamma = (float)m_profile.GetImpl()->FindKey("Graphics/GammaBias").GetFloat();
    m_display.vsync_threshold = getInt("Graphics/VSyncThreshold");
    m_display.windows[0].refresh_numerator = getInt("Graphics/Display/RefreshRateNumerator");
    m_display.windows[0].refresh_denominator = getInt("Graphics/Display/RefreshRateDenominator");
    m_display.fullscreen = getInt("Graphics/FullScreen");
    if (m_display.windows[0].width > 0 && m_display.windows[0].height > 0) {
        m_display.has_size = 1;
    }
    if (getInt("Graphics/MultiDisplay")) {
        for (int i = 1; i < 4; ++i) {
            char name[256];
            sprintf(name, "Graphics/Display%d/Width", i);
            m_display.windows[i].width = getInt(name);
            sprintf(name, "Graphics/Display%d/Height", i);
            m_display.windows[i].height = getInt(name);
            sprintf(name, "Graphics/Display%d/RefreshRateNumerator", i);
            m_display.windows[i].refresh_numerator = getInt(name);
            sprintf(name, "Graphics/Display%d/RefreshRateDenominator", i);
            m_display.windows[i].refresh_denominator = getInt(name);
        }
    }
    m_unk824 = getInt("System/RenderingThread/Enabled");
}

// GUESS: noinline, retail calls it from both of its callers.
__declspec(noinline) void FrameworkCore::updateFrameCounter() {
    GE::Engine* engine = GE::Engine::GetInstance();
    const DisplayDesc* desc = engine->GetDisplayDesc();
    m_frame.count = engine->m_frame_count;
    m_frame.index = engine->m_frame_index;
    m_refresh_rate = desc->refresh_rate;
    m_frame_rate = desc->frame_rate;
    m_unk818 = desc->unk0c;
    m_interval = desc->GetInterval();
    m_unk820 = 1;
}

}  // namespace Afx
}  // namespace XG
