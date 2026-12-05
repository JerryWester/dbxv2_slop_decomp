#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

// Only what EmCamera/EmLight::AssignMotion read. All names are GUESSES.
struct EmMotionInfo {
    unsigned char unk00[8];
    unsigned char kind;      // 0x08  1: camera, 2: light
    unsigned char sub_type;  // 0x09  light type for kind 2
};

// One evaluated key. Which fields are valid is in flags.
struct EmMotionKey {
    unsigned int flags;      // 0x00
    unsigned char unk04[0xc];
    EmVector v0;             // 0x10  camera position / light position
    EmVector v1;             // 0x20  camera interest / light direction
    union {
        EmColor color;       // 0x30  light colour
        struct {
            float roll;      // 0x30  camera roll, degrees
            float fov_y;     // 0x34  camera FOV, degrees
        };
    };
    float f[4];              // 0x40  light attenuation range and cone angles
};

class XGCORE_API EmMotion {
public:
    unsigned char m_unk00[0x10];
    const EmMotionInfo* m_info;    // 0x10
    unsigned char m_unk18[0x40];
    const EmMotionKey* const* m_keys;  // 0x58
};

}  // namespace Eva
}  // namespace XG
