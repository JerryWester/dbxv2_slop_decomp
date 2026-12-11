#include "Game/Common/TtlCommonTimer.h"
#include "Game/Common/FrameTiming.h"

#include <cstddef>
#include <cstdint>

// Use the same allocation and deletion entry points as the other game singleton objects.
__declspec(dllimport) void* operator new(std::size_t size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);
namespace XG {
__declspec(dllimport) void HeapFree(void* p);
}
inline void operator delete(void* p) { XG::HeapFree(p); }
inline void operator delete(void* p, std::size_t) { XG::HeapFree(p); }

#include "render_pass_x64/XG/SingletonObj.h"

namespace XG {

template class Singleton<Game::Common::TtlCommonTimer>;
template class SingletonObj<Game::Common::TtlCommonTimer>;

namespace Game {
namespace Common {

extern SingletonObjList* g_singleton_objects;

void sub_140364060(int channel, int value);
void sub_140363840(int channel, int cue, int value);

// GUESS: name. Sits directly before the timer methods; stops sound channel 2
// and starts cue 0x19a on channel 1.
void PlayCommonTimerCue() {
    sub_140364060(2, 0);
    sub_140363840(1, 0x19a, 0);
}

__declspec(noinline) TtlCommonTimer::TtlCommonTimer()
    : m_started(0), m_duration(0), m_running(0), m_paused(0), m_elapsed(0.0f) {}

void RegisterCommonTimer() {
    auto* singletons = g_singleton_objects;
    singletons->push_back(new (nullptr, -1, nullptr) SingletonObj<TtlCommonTimer>(
        new (nullptr, -1, nullptr) TtlCommonTimer()));
}

void TtlCommonTimer::Reset() {
    m_started = 0;
    m_duration = 0;
    m_elapsed = 0.0f;
    if (m_running)
        m_running = 0;
}

static inline int timerStarted(const TtlCommonTimer* timer) {
    return timer->m_duration > 0 && timer->m_started;
}

static inline unsigned int timerRemaining(const TtlCommonTimer* timer) {
    if (timerStarted(timer)) {
        const auto elapsed = static_cast<unsigned int>(static_cast<std::int64_t>(timer->m_elapsed));
        if (elapsed < timer->m_duration)
            return timer->m_duration - elapsed;
    } else if (timer->m_duration) {
        return timer->m_duration;
    }
    return 0;
}

unsigned int TtlCommonTimer::GetRemaining() const {
    return timerRemaining(this);
}

int TtlCommonTimer::IsFinished() const {
    if (timerStarted(this) && timerRemaining(this) == 0)
        return 1;
    return 0;
}

int TtlCommonTimer::IsStarted() const {
    if (m_duration > 0 && m_started)
        return 1;
    return 0;
}

void TtlCommonTimer::Start() {
    if (m_duration <= 0)
        return;
    if (!m_started) {
        m_started = 1;
        m_elapsed = 0.0f;
    }
    if (!m_running)
        m_running = 1;
}

void TtlCommonTimer::Update() {
    if (m_duration > 0 && m_started && m_running && !m_paused) {
        m_elapsed = GetFrameDelta() + m_elapsed;
        const auto duration = static_cast<float>(m_duration);
        if (!(duration > m_elapsed)) {
            m_elapsed = duration;
            m_running = 0;
        }
    }
}

float TtlCommonTimer::GetElapsed() const {
    if (m_started)
        return m_elapsed;
    return 0.0f;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
