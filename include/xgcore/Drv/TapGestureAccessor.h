#pragma once
#include <vector>
#include "XG/Api.h"

namespace XG {
namespace Drv {

// Only the event stride is recovered; payload fields remain opaque.
struct GestureTapEvent {
    unsigned char payload[0x0c];
};

// Partial producer layout: the accessor reads the event vector at 0x18.
struct TapGestureState {
    unsigned char unk00[0x18];
    std::vector<GestureTapEvent> events;
};

class XGCORE_API TapGestureAccessor {
public:
    int GetEventNum() const;
    const GestureTapEvent& GetEvent(int index) const;

private:
    TapGestureState* m_state;
};

}  // namespace Drv
}  // namespace XG
