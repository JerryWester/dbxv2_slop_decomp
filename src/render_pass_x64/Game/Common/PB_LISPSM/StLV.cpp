#include "Game/Common/PB_LISPSM/StLV.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Common {
namespace PB_LISPSM {

StLV::StLV() : x(0), y(0), z(0), w(0) {}

StLV::StLV(float x_, float y_, float z_, float w_)
    : x(x_), y(y_), z(z_), w(w_) {}

StLV::StLV(Eva::EmVector& value)
    : x(value.x), y(value.y), z(value.z), w(value.w) {}

inline void StLV::operator=(const Eva::EmVector& value) {
    x = value.x;
    y = value.y;
    z = value.z;
    w = value.w;
}

void StLV::Set(Eva::EmVector& value) { *this = value; }

void StLV::Set(float x_, float y_, float z_, float w_) {
    x = x_;
    y = y_;
    z = z_;
    w = w_;
}

int StLV::operator==(const StLV& other) {
    const float epsilon = 0.0001f;
    if (x - epsilon >= other.x || other.x >= x + epsilon) return 0;
    if (y - epsilon >= other.y || other.y >= y + epsilon) return 0;
    if (z - epsilon >= other.z || other.z >= z + epsilon) return 0;
    if (w - epsilon >= other.w || other.w >= w + epsilon) return 0;
    return 1;
}

}  // namespace PB_LISPSM
}  // namespace Common
}  // namespace Game
}  // namespace XG
