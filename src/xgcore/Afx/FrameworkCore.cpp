#include "Afx/FrameworkCore.h"
#include "Drv/Drv.h"
#include "GE/Device.h"

namespace XG {
namespace Drv {
extern ModuleInterface* g_modules[MODULE_COUNT];
}

namespace Afx {

// Frames per second by RefreshRate index: 60 and 30.
extern const float g_refresh_rates[];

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

int FrameworkCore::vf58() { return m_unk1954; }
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
    RefreshRate copy = rate;
    m_display.unk0c = copy.unk08;
    m_display.unk10 = 1;
    m_display.refresh_rate = g_refresh_rates[copy.refresh_index];
    m_display.frame_rate = g_refresh_rates[copy.frame_index];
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
void* FrameworkCore::GetDevice() { return m_device; }
void* FrameworkCore::GetCmdUnit() { return m_cmd_unit; }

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
            ->SetScreenSize(m_display.height, m_display.width);  // retail swaps the two here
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
        m_display_state.width = m_display.width;
        m_display_state.height = m_display.height;
        SetDisplayState(state);
        error = m_event.OnResetDevice();
        if (error) return error;
    }
    return kErrorCode_Success;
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
