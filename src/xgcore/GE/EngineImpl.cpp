#define NOMINMAX
#define XG_GE_CMDUNIT_EXPORT_NAMES
#include "GE/EngineImpl.h"
#include "GE/PAImpl.h"
#include "GE/StaticCmdUnit.h"
#include "XG/ComPtr.h"
#include <windows.h>
#include <dxgi.h>
#include <algorithm>
#include <chrono>
#include <intrin.h>
#include <stdlib.h>
#include <thread>

namespace XG {

namespace Afx {

inline bool operator==(const WindowMode& a, const WindowMode& b) {
    return a.width == b.width && a.height == b.height && a.refresh_numerator == b.refresh_numerator &&
           a.refresh_denominator == b.refresh_denominator;
}

}  // namespace Afx

namespace GE {

namespace {

// The calls of Monitor that link-time code generation inlined.
inline CRITICAL_SECTION* sectionOf(Monitor& monitor) { return reinterpret_cast<CRITICAL_SECTION*>(&monitor); }

class ScopedCS {
public:
    explicit ScopedCS(Monitor& monitor) : m_cs(sectionOf(monitor)) { EnterCriticalSection(m_cs); }
    ~ScopedCS() { LeaveCriticalSection(m_cs); }

private:
    CRITICAL_SECTION* m_cs;
};

inline void releaseArg(unsigned long long value) {
    Resource* resource = reinterpret_cast<Resource*>(value);
    if (resource && _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&resource->m_ref), -1) == 1)
        ResourceManager::GetInstancePtr()->Release(resource);
}

inline unsigned __int64 performanceFrequency() {
    LARGE_INTEGER value;
    QueryPerformanceFrequency(&value);
    return value.QuadPart;
}

inline unsigned __int64 performanceCounter() {
    LARGE_INTEGER value;
    QueryPerformanceCounter(&value);
    return value.QuadPart;
}

}  // namespace

// Commands ----------------------------------------------------------------------

void EngineImpl::CallUserCommand(const unsigned long long* cmd) {
    unsigned long long id = cmd[1];
    if (id < USER_COMMAND_COUNT) {
        vf42();
        if (m_user_commands[id]) m_user_commands[id](cmd);
        vf41();
    }
}

void EngineImpl::Drop2(const unsigned long long* cmd) { releaseArg(cmd[2]); }

void EngineImpl::Drop1(const unsigned long long* cmd) { releaseArg(cmd[1]); }

void EngineImpl::Drop1And3(const unsigned long long* cmd) {
    releaseArg(cmd[1]);
    releaseArg(cmd[3]);
}

void EngineImpl::Drop3(const unsigned long long* cmd) { releaseArg(cmd[3]); }

void EngineImpl::Drop4(const unsigned long long* cmd) { releaseArg(cmd[4]); }

// Waits until seconds have passed since start and returns the counter.
unsigned __int64 waitUntil(unsigned __int64 start, unsigned __int64 now, float frequency, float seconds) {
    float period = 1.0f / frequency;
    while (static_cast<float>(now - start) * period < seconds) {
        Sleep(1);
        now = performanceCounter();
    }
    return now;
}

// Displays ----------------------------------------------------------------------

// The number of outputs of all adapters, -1 without DXGI.
int countOutputs() {
    unsigned int index = 0;
    int count = 0;
    ComPtr<IDXGIFactory1> factory;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIOutput> output;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(factory.GetAddressOf())))) return -1;
    HRESULT found;
    do {
        found = factory->EnumAdapters(index, adapter.ReleaseAndGetAddressOf());
        if (found == S_OK) {
            unsigned int outputs = 0;
            while (adapter->EnumOutputs(outputs, output.ReleaseAndGetAddressOf()) == S_OK) ++outputs;
            count += outputs;
        }
        ++index;
    } while (found == S_OK);
    return count;
}

ICommandQueue* EngineImpl::vf06() { return m_queue; }

int EngineImpl::vf09() { return m_state; }

const EngineDesc* EngineImpl::GetDesc() { return &m_desc; }

const void* EngineImpl::vf14() { return &m_mode; }

int EngineImpl::vf15() { return static_cast<int>(m_modes.size()); }

const Afx::WindowMode* EngineImpl::vf16(unsigned int index) { return &m_modes[index]; }

void EngineImpl::vf17(Afx::WindowMode& mode, unsigned int width, unsigned int height, int refresh_numerator,
                      int refresh_denominator) {
    mode.width = m_mode.width;
    mode.height = m_mode.height;
    mode.refresh_numerator = m_mode.refresh_numerator;
    mode.refresh_denominator = m_mode.refresh_denominator;
    width = width <= 0x10000 ? width : 0x10000;
    height = height <= 0x10000 ? height : 0x10000;
    for (unsigned int i = 0; i < m_modes.size(); ++i) {
        if (m_modes[i].refresh_numerator == refresh_numerator && m_modes[i].refresh_denominator == refresh_denominator) {
            mode.refresh_numerator = refresh_numerator;
            mode.refresh_denominator = refresh_denominator;
            break;
        }
    }
    int best_width = 0x10000;
    int best_height = 0x10000;
    for (unsigned int i = 0; i < m_modes.size(); ++i) {
        const Afx::WindowMode& other = m_modes[i];
        int width_error = abs(static_cast<int>(width - other.width));
        int height_error = abs(static_cast<int>(height - other.height));
        if (best_width >= width_error) {
            if (best_width > width_error) {
                best_width = width_error;
                best_height = 0x10000;
            }
            if (best_height > height_error) {
                best_height = height_error;
                mode.width = other.width;
                mode.height = other.height;
            }
        }
    }
}

Afx::WindowMode EngineImpl::vf18() {
    Afx::WindowMode mode = {};
    DEVMODEW device = {};
    EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &device);
    mode.refresh_numerator = device.dmDisplayFrequency;
    mode.width = device.dmPelsWidth;
    mode.height = device.dmPelsHeight;
    mode.refresh_denominator = 1;
    return mode;
}

void EngineImpl::vf19(const Afx::WindowMode& mode) {
    if (std::find(m_modes.begin(), m_modes.end(), mode) == m_modes.end()) m_modes.push_back(mode);
}

const Afx::DisplayDesc* EngineImpl::GetDisplayDesc() { return &m_display; }

void EngineImpl::vf11(Afx::DisplayDesc& desc) { desc = m_display; }

inline int intervalOf(const Afx::DisplayDesc& desc) {
    if (desc.refresh_rate >= 0.0f && desc.frame_rate >= 0.0f && desc.refresh_rate >= desc.frame_rate &&
        desc.refresh_rate != 0.0f && desc.frame_rate != 0.0f && desc.refresh_rate != desc.frame_rate &&
        desc.refresh_rate - (float)(int)desc.refresh_rate == 0.0f &&
        desc.frame_rate - (float)(int)desc.frame_rate == 0.0f) {
        float ratio = desc.refresh_rate / desc.frame_rate;
        int interval = (int)ratio;
        if (ratio - (float)interval == 0.0f) return interval;
    }
    return 1;
}

// Vertical blanks for one refresh, 0 without vertical sync.
inline int syncIntervalOf(const Afx::DisplayDesc& desc) {
    if (desc.unk0c && desc.refresh_rate >= 0.0f && desc.refresh_rate >= desc.frame_rate &&
        desc.refresh_rate - (float)(int)desc.refresh_rate == 0.0f && desc.refresh_rate != 0.0f) {
        const Afx::WindowMode& window = desc.windows[0];
        float blanks = static_cast<float>(static_cast<unsigned int>(window.refresh_numerator)) /
                           static_cast<float>(static_cast<unsigned int>(window.refresh_denominator)) /
                           desc.refresh_rate + 0.5f;
        return blanks < 1.0f ? 1 : static_cast<int>(blanks);
    }
    return 0;
}

int EngineImpl::SetDisplayDesc(const Afx::DisplayDesc& wanted) {
    Afx::DisplayDesc desc = wanted;
    if (desc.frame_rate > desc.refresh_rate) desc.frame_rate = desc.refresh_rate;
    unsigned int samples = desc.multisample_count;
    desc.multisample_count = samples < 1 ? 1 : std::min(samples, 16u);
    desc.multisample_quality = (desc.multisample_quality & 7) ? 0 : desc.multisample_quality;
    desc.vsync_threshold = desc.vsync_threshold < 0 ? 0 : std::min(desc.vsync_threshold, 100);
    if (desc.gamma < 0.80000001f) desc.gamma = 0.8f;
    else if (desc.gamma > 1.2f) desc.gamma = 1.2f;
    unsigned int window_mode = (m_flags & 4) ? m_desc.output_count : desc.window_mode;
    desc.window_mode = window_mode == 0 ? 1 : std::min(window_mode, 4u);
    vf39(desc);

    int sync_interval = syncIntervalOf(desc);
    int frame_count = intervalOf(desc);
    for (int i = 0; i < 4; ++i) {
        if (desc.windows[i].width == 0) desc.windows[i].width = desc.windows[0].width;
        if (desc.windows[i].height == 0) desc.windows[i].height = desc.windows[0].height;
        if (desc.windows[i].refresh_numerator == 0 || desc.windows[i].refresh_denominator == 0) {
            desc.windows[i].refresh_numerator = desc.windows[0].refresh_numerator;
            desc.windows[i].refresh_denominator = desc.windows[0].refresh_denominator;
        }
    }

    int timing = (desc.drop_frames != m_display.drop_frames) | (desc.unk10 != m_display.unk10) |
                 (m_frame_count != frame_count) | (desc.refresh_rate != m_display.refresh_rate);
    int gamma = desc.gamma != m_display.gamma;
    int sync = m_sync_interval != sync_interval;
    int windows = desc.window_mode != m_display.window_mode;
    for (int i = 0; i < 4; ++i) {
        windows |= (desc.windows[i].width != m_display.windows[i].width) |
                   (desc.windows[i].height != m_display.windows[i].height) |
                   (desc.windows[i].refresh_numerator != m_display.windows[i].refresh_numerator) |
                   (desc.windows[i].refresh_denominator != m_display.windows[i].refresh_denominator);
    }
    int reset;
    if ((desc.has_size != m_display.has_size) | (desc.fullscreen != m_display.fullscreen) |
        (desc.vsync_threshold != m_display.vsync_threshold) |
        (desc.multisample_quality != m_display.multisample_quality) |
        (desc.multisample_count != m_display.multisample_count) | desc.unk74 | windows) {
        reset = 1;
        timing = 1;
        gamma = 1;
        sync = 1;
    } else {
        reset = 0;
    }
    if (timing || gamma || sync) {
        m_sync_interval = sync_interval;
        m_frame_count = frame_count;
        m_display = desc;
        m_display.unk74 = 0;
        if (reset && m_state == 1) m_state = 2;
        if (sync) m_sync_changed = 1;
        if (gamma) m_gamma_changed = 1;
        if (timing) {
            float rate = m_display.refresh_rate;
            if (rate > 0.0f) {
                if (frame_count > 1) rate /= static_cast<float>(frame_count);
                m_frame_time = 1.0f / rate;
            } else {
                m_frame_time = 0.0f;
            }
            m_delay_limit = m_frame_time;
            m_delay = 0.0f;
            m_dropped = 0;
            m_frame_index = 0;
        }
    }
    return m_state == 2;
}

EngineContext* EngineImpl::GetContext() { return &m_base_context; }

// User commands -------------------------------------------------------------------

int EngineImpl::RegisterUserCommand(UserCommandFunc func) {
    int id = vf26(func);
    if (id != -1) return id;
    for (int i = FIRST_FREE_USER_COMMAND; i < USER_COMMAND_COUNT; ++i) {
        if (!m_user_commands[i]) {
            m_user_commands[i] = func;
            return i;
        }
    }
    return -1;
}

void EngineImpl::UnregisterUserCommand(unsigned int id) {
    if (id < USER_COMMAND_COUNT) m_user_commands[id] = nullptr;
}

int EngineImpl::vf26(UserCommandFunc func) {
    if (func) {
        for (int i = 0; i < USER_COMMAND_COUNT; ++i) {
            if (m_user_commands[i] == func) return i;
        }
    }
    return -1;
}

void EngineImpl::vf27(unsigned int id, UserCommandFunc func) {
    if (id < USER_COMMAND_COUNT) m_user_commands[id] = func;
}

void EngineImpl::vf28(Resource* resource) {
    ScopedCS lock(m_resource_monitor);
    m_resources.Append(resource);
}

void EngineImpl::Lock() { EnterCriticalSection(sectionOf(m_monitor)); }

void EngineImpl::Unlock() { LeaveCriticalSection(sectionOf(m_monitor)); }

float EngineImpl::GetGpuFrameTime() { return m_gpu_frame_time; }

// Carrying out ----------------------------------------------------------------------

void EngineImpl::ExecuteCommands(const CommandRange& range) {
    if (range.begin) {
        m_tag = range.begin;
        m_tag_end = range.end;
    } else {
        m_tag = nullptr;
        m_tag_end = nullptr;
    }
    m_cmd = nullptr;
    unk848 = nullptr;
    for (; m_tag < m_tag_end; ++m_tag) {
        m_cmd = m_tag->cmd;
        for (;;) {
            unsigned long long header = *m_cmd;
            unsigned long long id = header >> 16;
            unsigned long long qwords = header & 0xffff;
            if (id == 1) break;
            m_handlers[id]->Execute(m_cmd);
            m_cmd += qwords;
        }
    }
}

void EngineImpl::DropCommands(const CommandRange& range) {
    if (range.begin) {
        m_tag = range.begin;
        m_tag_end = range.end;
    } else {
        m_tag = nullptr;
        m_tag_end = nullptr;
    }
    m_cmd = nullptr;
    unk848 = nullptr;
    for (; m_tag < m_tag_end; ++m_tag) {
        m_cmd = m_tag->cmd;
        for (;;) {
            unsigned long long header = *m_cmd;
            unsigned long long id = header >> 16;
            unsigned long long qwords = header & 0xffff;
            if (id == 1) break;
            ICommandHandler* handler = m_drop_handlers[id];
            if (handler) handler->Execute(m_cmd);
            m_cmd += qwords;
        }
    }
}

// Frame time --------------------------------------------------------------------------

// Waits for the end of the frame, or decides that the next frame is dropped
// because the last ones were late.
void EngineImpl::SyncFrame(float elapsed) {
    LARGE_INTEGER value;
    QueryPerformanceFrequency(&value);
    float frequency = static_cast<float>(static_cast<unsigned __int64>(value.QuadPart));
    unsigned __int64 last = m_frame_time_count;
    QueryPerformanceCounter(&value);
    m_frame_time_count = value.QuadPart;
    float period = 1.0f / frequency;
    float time = static_cast<float>(m_frame_time_count - last) * period;
    if (m_frame_time > 0.0f) {
        if (m_delay <= m_delay_limit) {
            if (time < m_frame_time) {
                LARGE_INTEGER now;
                while (time < m_frame_time) {
                    std::this_thread::sleep_for(std::chrono::microseconds(m_frame_time - time > 0.0011f ? 1000 : 100));
                    QueryPerformanceCounter(&now);
                    m_frame_time_count = now.QuadPart;
                    time = static_cast<float>(m_frame_time_count - last) * period;
                }
                m_frame_time_count = last + static_cast<unsigned __int64>(frequency / m_display.frame_rate);
            }
            if (m_display.drop_frames > 0) {
                float late = time - m_frame_time;
                m_dropped = 0;
                m_drop_state = 0;
                if (late / m_frame_time > 0.01f) {
                    m_delay += late;
                    if (m_delay > m_delay_limit) m_drop_state = 1;
                }
            }
        } else {
            ++m_dropped;
            m_drop_state = 1;
            m_delay -= m_frame_time - time;
            if (m_dropped >= m_display.drop_frames) {
                m_drop_state = 2;
                m_dropped = 0;
                m_delay = 0.0f;
            }
        }
    }
    m_refresh_count = m_frame_time_count;
    PA::NotifySyncFrame(elapsed, time, m_delay, m_dropped);
}

void EngineImpl::WaitRefresh() {
    if (m_display.refresh_rate > 0.0f) {
        LARGE_INTEGER value;
        LARGE_INTEGER now;
        QueryPerformanceFrequency(&value);
        unsigned __int64 frequency = value.QuadPart;
        QueryPerformanceCounter(&now);
        m_refresh_count =
            waitUntil(m_refresh_count, now.QuadPart, static_cast<float>(frequency), 1.0f / m_display.refresh_rate);
    }
}

void EngineCommandHandler::Execute(const unsigned long long* cmd) { (m_engine->*m_func)(cmd); }

}  // namespace GE
}  // namespace XG
