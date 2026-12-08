#include "Drv/TapGestureAccessor.h"
#include <cstddef>

namespace XG {
namespace Drv {

int TapGestureAccessor::GetEventNum() const {
    return static_cast<int>(m_state->events.size());
}

const GestureTapEvent& TapGestureAccessor::GetEvent(int index) const {
    return m_state->events[index];
}

static_assert(sizeof(GestureTapEvent) == 0x0c, "Retail tap-event stride");
static_assert(offsetof(TapGestureState, events) == 0x18, "Retail event-vector offset");

}  // namespace Drv
}  // namespace XG
