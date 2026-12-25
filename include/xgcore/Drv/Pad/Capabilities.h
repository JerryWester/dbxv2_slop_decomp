#pragma once
#include <guiddef.h>
#include <cstddef>
#include <string.h>

namespace XG {
namespace Drv {
namespace Pad {

// What a pad driver reports about a device. Only the members read by the game
// are identified. GUESS: member names.
struct Capabilities {
    Capabilities() : axes(0), buttons(0), type(0), has_vibration(0) {
        names[0] = nullptr;
        names[1] = nullptr;
        // The original leaves the last member as it is.
        memset(product_name, 0, sizeof(product_name) + sizeof(instance));
    }

    unsigned int axes;             // +0x00, 1 and 2 the left stick, 8 and 0x10 the right one
    unsigned int buttons;          // +0x04
    int type;                      // +0x08, see PadType
    int has_vibration;             // +0x0c
    const char* names[2];          // +0x10, keys of the remap tables: default, registered
    wchar_t product_name[260];     // +0x20
    // The pad module stores the product GUID of DirectInput in the first of
    // these and the instance GUID in the second: the two names are swapped.
    GUID instance;                 // +0x228
    GUID product;                  // +0x238
};
static_assert(offsetof(Capabilities, product) == 0x238, "read by InputMgr::SetPlayerPad");

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
