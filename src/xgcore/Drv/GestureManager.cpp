#include "Drv/GestureManager.h"
#include "XG/HeapManager.h"
#include <algorithm>

extern template std::list<XG::Drv::Gesture*>::~list() noexcept;  // 0x1800113a0

namespace XG {
namespace Drv {

namespace {

inline unsigned __int64 GetFrequency() {
    LARGE_INTEGER value;
    QueryPerformanceFrequency(&value);
    return value.QuadPart;
}

inline unsigned __int64 GetCounter() {
    LARGE_INTEGER value;
    QueryPerformanceCounter(&value);
    return value.QuadPart;
}

template <class T>
inline typename std::list<T>::iterator FindFinger(std::list<T>& fingers, const int& id) {
    typename std::list<T>::iterator it = fingers.begin();
    for (; it != fingers.end(); ++it) {
        if (id == it->id) break;
    }
    return it;
}

}  // namespace

GestureManager::~GestureManager() {}

DragGesture::DragGesture() { m_events.reserve(8); }

void DragGesture::Update(const Touch::Motion* motions, int num) {
    m_events.clear();
    for (int i = 0; i < num; ++i) {
        const Touch::Motion& motion = motions[i];
        if (motion.phase == Touch::PHASE_BEGAN) {
            Finger finger;
            finger.id = motion.id;
            finger.position = motion.position;
            finger.start = motion.position;
            m_fingers.push_back(finger);
        }
        std::list<Finger>::iterator it = FindFinger(m_fingers, motion.id);
        if (it != m_fingers.end()) {
            GesturePoint last = it->position;
            it->position = motion.position;
            GestureDragEvent event;
            event.phase = motion.phase;
            event.id = it->id;
            event.position = it->position;
            event.movement = it->position - last;
            m_events.push_back(event);
            switch (motion.phase) {
            case Touch::PHASE_ENDED:
            case Touch::PHASE_CANCELLED: m_fingers.erase(it); break;
            }
        }
    }
}

void GestureManager::Finalize() {
    for (std::list<Gesture*>::iterator it = m_gestures.begin(); it != m_gestures.end(); ++it) {
        delete *it;
    }
    m_gestures.clear();
}

void GestureManager::Release(Gesture* gesture) {
    std::list<Gesture*>::iterator it = std::find(m_gestures.begin(), m_gestures.end(), gesture);
    if (it != m_gestures.end()) {
        delete *it;
        m_gestures.erase(it);
    }
}

PinchGesture::PinchGesture() {
    m_ids[0] = -1;
    m_ids[1] = -1;
    m_events.reserve(4);
}

void PinchGesture::Update(const Touch::Motion* motions, int num) {
    m_events.clear();
    for (int i = 0; i < num; ++i) {
        const Touch::Motion& motion = motions[i];
        if ((m_ids[0] < 0 || m_ids[1] < 0) && motion.phase == Touch::PHASE_BEGAN) {
            for (int k = 0; k < 2; ++k) {
                if (m_ids[k] < 0) {
                    m_ids[k] = motion.id;
                    m_positions[k] = motion.position;
                    m_starts[k] = motion.position;
                    break;
                }
            }
        }
        int index = -1;
        for (int k = 0; k < 2; ++k) {
            if (motion.id == m_ids[k]) {
                index = k;
                break;
            }
        }
        if (index >= 0) {
            m_last_positions[0] = m_positions[0];
            m_last_positions[1] = m_positions[1];
            m_positions[index] = motion.position;
            if (m_ids[0] >= 0 && m_ids[1] >= 0) AddEvent(motion.phase);
            switch (motion.phase) {
            case Touch::PHASE_ENDED:
            case Touch::PHASE_CANCELLED: m_ids[index] = -1; break;
            }
        }
    }
}

void PinchGesture::AddEvent(int phase) {
    GesturePinchEvent event;
    event.phase = phase;
    for (int i = 0; i < 2; ++i) {
        event.ids[i] = m_ids[i];
        event.positions[i] = m_positions[i];
        event.movements[i] = m_positions[i] - m_last_positions[i];
    }
    float size = static_cast<float>((m_positions[0] - m_positions[1]).GetSquare());
    float last_size = static_cast<float>((m_last_positions[0] - m_last_positions[1]).GetSquare());
    float scale = 1.0f / static_cast<float>((m_starts[0] - m_starts[1]).GetSquare());
    event.scale = scale * size;
    event.scale_change = (size - last_size) * scale;
    m_events.push_back(event);
}

TapGesture::TapGesture() { m_events.reserve(8); }

void TapGesture::Update(const Touch::Motion* motions, int num) {
    double frequency = static_cast<double>(GetFrequency());
    unsigned __int64 now = GetCounter();
    m_events.clear();
    for (int i = 0; i < num; ++i) {
        const Touch::Motion& motion = motions[i];
        if (motion.phase == Touch::PHASE_BEGAN) {
            Finger finger;
            finger.id = motion.id;
            finger.position = motion.position;
            finger.time = GetCounter();
            m_fingers.push_back(finger);
        } else if (motion.phase == Touch::PHASE_ENDED) {
            std::list<Finger>::iterator it = FindFinger(m_fingers, motion.id);
            if (it != m_fingers.end()) {
                unsigned __int64 time =
                    static_cast<unsigned __int64>(static_cast<double>(now - it->time) / frequency * 1000.0);
                if (time <= 500 && (motion.position - it->position).GetSquare() < 100) {
                    GestureTapEvent event;
                    event.id = it->id;
                    event.position = it->position;
                    m_events.push_back(event);
                }
                m_fingers.erase(it);
            }
        } else if (motion.phase == Touch::PHASE_CANCELLED) {
            // Not checked: the finger has to be there.
            m_fingers.erase(FindFinger(m_fingers, motion.id));
        }
    }
}

}  // namespace Drv
}  // namespace XG
