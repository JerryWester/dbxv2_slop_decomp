#pragma once
#include <vector>
#include "XG/Api.h"

namespace XG {
namespace Drv {

// Only the event stride is recovered; payload fields remain opaque.
struct GestureDragEvent {
    unsigned char payload[0x18];
};

// Partial producer layout: the accessor reads the event vector at 0x18.
struct DragGestureState {
    unsigned char unk00[0x18];
    std::vector<GestureDragEvent> events;
};

class XGCORE_API DragGestureAccessor {
public:
    int GetEventNum() const;
    const GestureDragEvent& GetEvent(int index) const;

private:
    DragGestureState* m_state;
};

}  // namespace Drv
}  // namespace XG
