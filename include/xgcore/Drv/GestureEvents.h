#pragma once
// What the three gestures report. GUESS: all names but those of the events.

namespace XG {
namespace Drv {

struct GesturePoint {
    GesturePoint() : x(0), y(0) {}
    GesturePoint(int x_, int y_) : x(x_), y(y_) {}
    GesturePoint operator-(const GesturePoint& other) const { return GesturePoint(x - other.x, y - other.y); }
    int GetSquare() const { return x * x + y * y; }

    int x, y;
};

struct GestureTapEvent {
    int id;                 // +0x00 of the finger
    GesturePoint position;  // +0x04 where it came down
};
static_assert(sizeof(GestureTapEvent) == 0x0c, "GestureTapEvent size");

struct GestureDragEvent {
    int phase;              // +0x00 Touch::Phase
    int id;                 // +0x04
    GesturePoint position;  // +0x08
    GesturePoint movement;  // +0x10 since the last event
};
static_assert(sizeof(GestureDragEvent) == 0x18, "GestureDragEvent size");

struct GesturePinchEvent {
    int phase;                  // +0x00 of the finger that made the event
    int ids[2];                 // +0x04
    float scale;                // +0x0c square of the distance between the fingers against that at the start
    float scale_change;         // +0x10 since the last event
    GesturePoint positions[2];  // +0x14
    GesturePoint movements[2];  // +0x24
};
static_assert(sizeof(GesturePinchEvent) == 0x34, "GesturePinchEvent size");

}  // namespace Drv
}  // namespace XG
