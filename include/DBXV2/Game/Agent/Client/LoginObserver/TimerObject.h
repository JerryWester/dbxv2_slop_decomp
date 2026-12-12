#pragma once

namespace XG { namespace Game { namespace Agent { namespace Client {
// Only the isolated timer's naming scope is represented here; the surrounding
// observer API and its ownership of timer objects remain unrecovered.
namespace LoginObserver {
class TimerObject {
public:
    virtual ~TimerObject();
    // GUESS: name. Returns this while retained, or null after active expiry.
    virtual TimerObject* Update(int elapsed);

    int m_remaining;  // +0x08, signed countdown in the caller's tick units
    int m_active;     // +0x0c, nonzero enables subtraction
};
// GUESS: symbol name; observed initialized object at 0x1414c0dd8.
extern TimerObject g_timer_object;
static_assert(sizeof(TimerObject) == 0x10, "observed initialized timer extent");
}
}}}}
