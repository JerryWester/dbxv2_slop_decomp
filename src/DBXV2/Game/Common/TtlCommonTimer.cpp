#include "Game/Common/TtlCommonTimer.h"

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

// Frame delta supplied by the game update loop.
float GetFrameDelta();  // sub_1402a70b0

extern SingletonObjList* g_singleton_objects;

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

unsigned int TtlCommonTimer::GetRemaining() const {
    if (m_duration != 0) {
        if (m_started) {
            const auto elapsed = static_cast<unsigned int>(static_cast<std::int64_t>(m_elapsed));
            if (elapsed < m_duration)
                return m_duration - elapsed;
        } else {
            return m_duration;
        }
    }
    return 0;
}

int TtlCommonTimer::IsFinished() const {
    if (!m_duration || !m_started)
        return 0;
    if (static_cast<unsigned int>(static_cast<std::int64_t>(m_elapsed)) >= m_duration)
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
