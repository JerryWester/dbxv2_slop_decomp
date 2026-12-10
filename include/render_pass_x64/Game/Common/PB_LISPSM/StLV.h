#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva { struct EmVector; }
namespace Game {
namespace Common {
namespace PB_LISPSM {

// Four-float value API recovered within this scope; no outer renderer layout.
struct RENDERPASS_API StLV {
    StLV();
    StLV(float x, float y, float z, float w);
    explicit StLV(Eva::EmVector& value);
    StLV& operator=(const StLV&) = default;
    StLV& operator=(StLV&&) = default;
    void operator=(const Eva::EmVector& value);
    void Set(Eva::EmVector& value);
    void Set(float x, float y, float z, float w);
    int operator==(const StLV& other);

    float x, y, z, w;
};

}  // namespace PB_LISPSM
}  // namespace Common
}  // namespace Game
}  // namespace XG
