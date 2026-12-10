#include "Game/Sound/Handle.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Sound {

extern void sub_140361620(Handle* self);

extern "C" {
int sub_14099587c(void* player);
int sub_140995900(void* player);
void sub_140995c94(void* player, int flag);
void sub_140995ff4(void* player, void* listener);
void sub_140996018(void* player, void* source);
void sub_140996af8(void* player, int ms);
void sub_1409970c0(void* player);
void sub_14099a370(void* player, int ms);
void sub_14099ab58(void* listener);
void sub_14099baa4(void* source);
}

inline bool Handle::IsPlaying() const {
    if (m_player == nullptr) return false;
    int status = sub_14099587c(m_player);
    return status != 0 && status != 3 && status != 4;
}

inline void Handle::StopWithRelease(int release_ms) {
    if (m_player != nullptr) {
        sub_140361620(this);
        if (m_release_time != release_ms) {
            sub_14099a370(m_player, release_ms);
            m_release_time = release_ms;
        }
        int time = sub_140995900(m_player);
        m_stop_time = time;
        if (time >= 0) {
            m_stop_time = time + m_release_time;
        }
        sub_140996af8(m_player, 0);
        sub_1409970c0(m_player);
    }
}

Handle::~Handle() {
    if (IsPlaying()) {
        if (m_player != nullptr) {
            sub_140361620(this);
            sub_140995c94(m_player, 0);
        }
        StopWithRelease(500);
    }
    if (m_3d_source != nullptr || m_3d_listener != nullptr) {
        StopWithRelease(500);
        while (IsPlaying()) {
        }
        if (m_3d_source != nullptr) {
            sub_140996018(m_player, nullptr);
            sub_14099baa4(m_3d_source);
        }
        if (m_3d_listener != nullptr) {
            sub_140995ff4(m_player, nullptr);
            sub_14099ab58(m_3d_listener);
        }
    }
}

}  // namespace Sound
}  // namespace Game
}  // namespace XG
