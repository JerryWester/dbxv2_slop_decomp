#pragma once
// Finds taps, drags and pinches in the motions of the touch module. GUESS: all
// names.
#include <list>
#include <vector>
#include "Drv/Drv.h"
#include "Drv/GestureEvents.h"
#include "XG/Singleton.h"

namespace XG {
namespace Drv {

namespace Touch {
enum Phase {
    PHASE_BEGAN = 1,
    PHASE_MOVED = 2,
    PHASE_ENDED = 3,
    PHASE_CANCELLED = 4,
};

struct Motion {
    int id;                 // +0x00 of the finger
    int phase;              // +0x04 Phase
    GesturePoint position;  // +0x08
    unsigned char unk10[8];
};
static_assert(sizeof(Motion) == 0x18, "Motion size");
}  // namespace Touch

enum GestureType { GESTURE_NONE, GESTURE_TAP, GESTURE_DRAG, GESTURE_PINCH };

struct GestureCreationDesc {
    int type;  // GestureType
};

// Table 0x180355d68.
class Gesture {
public:
    virtual ~Gesture() {}
    virtual int GetType() { return GESTURE_NONE; }
    virtual void Update(const Touch::Motion*, int) {}
};

// A finger that is up again within half a second and 10 pixels. Table 0x180355d98.
class TapGesture : public Gesture {
public:
    struct Finger {
        int id;
        GesturePoint position;
        unsigned __int64 time;
    };

    TapGesture();
    virtual int GetType() { return GESTURE_TAP; }
    virtual void Update(const Touch::Motion* motions, int num);

private:
    std::list<Finger> m_fingers;            // +0x08
    std::vector<GestureTapEvent> m_events;  // +0x18
};
static_assert(sizeof(TapGesture) == 0x30, "TapGesture size");

// Every motion of a finger. Table 0x180355d50.
class DragGesture : public Gesture {
public:
    struct Finger {
        int id;
        GesturePoint position;
        GesturePoint start;
    };

    DragGesture();
    virtual int GetType() { return GESTURE_DRAG; }
    virtual void Update(const Touch::Motion* motions, int num);

private:
    std::list<Finger> m_fingers;             // +0x08
    std::vector<GestureDragEvent> m_events;  // +0x18
};
static_assert(sizeof(DragGesture) == 0x30, "DragGesture size");

// The first two fingers together. Table 0x180355d80.
class PinchGesture : public Gesture {
public:
    PinchGesture();
    virtual int GetType() { return GESTURE_PINCH; }
    virtual void Update(const Touch::Motion* motions, int num);

private:
    void AddEvent(int phase);

    int m_ids[2];                             // +0x08 -1: free
    GesturePoint m_positions[2];              // +0x10
    GesturePoint m_last_positions[2];         // +0x20
    GesturePoint m_starts[2];                 // +0x30
    std::vector<GesturePinchEvent> m_events;  // +0x40
};
static_assert(sizeof(PinchGesture) == 0x58, "PinchGesture size");

// Owner of the gestures, tables 0x180355cf0 and (base) 0x180355ce8.
class GestureManager : public Singleton<GestureManager> {
public:
    GestureManager() : m_gestures() {}
    virtual ~GestureManager();

    Gesture* Create(const GestureCreationDesc& desc);
    void Release(Gesture* gesture);
    void Finalize();
    void Update();

private:
    std::list<Gesture*> m_gestures;  // +0x08
};
static_assert(sizeof(GestureManager) == 0x18, "GestureManager size");

}  // namespace Drv
}  // namespace XG
