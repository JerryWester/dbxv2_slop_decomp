#include "Drv/DragGestureAccessor.h"
#include <cstddef>

namespace XG {
namespace Drv {

int DragGestureAccessor::GetEventNum() const {
    return static_cast<int>(m_state->events.size());
}

const GestureDragEvent& DragGestureAccessor::GetEvent(int index) const {
    return m_state->events[index];
}

static_assert(sizeof(GestureDragEvent) == 0x18, "Retail drag-event stride");
static_assert(offsetof(DragGestureState, events) == 0x18, "Retail event-vector offset");

}  // namespace Drv
}  // namespace XG
