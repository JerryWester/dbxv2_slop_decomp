#pragma once
#include <vector>
#include "XG/Api.h"

namespace XG {
namespace Drv {

// Only the event stride is recovered; payload fields remain opaque.
struct GesturePinchEvent {
    unsigned char payload[0x34];
};

// Partial producer layout: the accessor reads the event vector at 0x40.
struct PinchGestureState {
    unsigned char unk00[0x40];
    std::vector<GesturePinchEvent> events;
};

class XGCORE_API PinchGestureAccessor {
public:
    int GetEventNum() const;
    const GesturePinchEvent& GetEvent(int index) const;

private:
    PinchGestureState* m_state;
};

}  // namespace Drv
}  // namespace XG
