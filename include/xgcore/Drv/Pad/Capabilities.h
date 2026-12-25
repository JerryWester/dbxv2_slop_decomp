#pragma once
#include <guiddef.h>
#include <cstddef>

namespace XG {
namespace Drv {
namespace Pad {

// What a pad driver reports about a device. Only the members read by the game
// are identified. GUESS: member names.
struct Capabilities {
    unsigned int axes;             // +0x00, 1 and 2 the left stick, 8 and 0x10 the right one
    unsigned int buttons;          // +0x04
    int type;                      // +0x08
    const char* names[2];          // +0x10, keys of the remap tables: default, registered
    unsigned char unk020[0x208];
    GUID instance;                 // +0x228
    GUID product;                  // +0x238
};
static_assert(offsetof(Capabilities, product) == 0x238, "read by InputMgr::SetPlayerPad");

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
