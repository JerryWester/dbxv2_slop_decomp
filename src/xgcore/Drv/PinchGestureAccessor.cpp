#include "Drv/PinchGestureAccessor.h"
#include <cstddef>

namespace XG {
namespace Drv {

int PinchGestureAccessor::GetEventNum() const {
    return static_cast<int>(m_state->events.size());
}

const GesturePinchEvent& PinchGestureAccessor::GetEvent(int index) const {
    return m_state->events[index];
}

static_assert(sizeof(GesturePinchEvent) == 0x34, "Retail pinch-event stride");
static_assert(offsetof(PinchGestureState, events) == 0x40, "Retail event-vector offset");

}  // namespace Drv
}  // namespace XG
